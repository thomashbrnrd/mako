#include "emit_c.hpp"

#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <vector>

#include "locals.hpp"
#include "ppc_decode.hpp"

namespace ppc {
namespace {

// About 16 KiB of guest code per file, enough files to keep every core busy.
constexpr size_t kInstructionsPerFile = 4096;

void put(std::string& out, const char* fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  const int n = std::vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  out.append(buf, size_t(n));
}

// A function works on `s`, a local copy of the registers it touches, which the
// compiler can keep in host registers even in loops; `g` is the real CPU state.
// A register is loaded from `g` before its first use, and the modified ones are
// stored back wherever `g` is seen by others (locals.hpp). Not around setjmp,
// whose second return finds registers changed behind the compiler's back: `s`
// is then `g` itself.
class FunctionEmitter {
 public:
  // `fixed`: the functions always in memory, which can be called by name.
  // `module`: the one the function is in, if any, whose name starts with
  // `prefix`; it is then `moved` away from the address it has here.
  // `called`: gets the names of the functions called by name.
  FunctionEmitter(const Dol& dol, const Analysis& an, const Analysis& fixed,
                  const Function& f, EmitStats& stats, std::string& out,
                  std::set<std::string>& called, const Module* module = nullptr,
                  const std::string& prefix = {})
      : dol_(dol),
        an_(an),
        fixed_(fixed),
        f_(f),
        stats_(stats),
        out_(out),
        called_(called),
        module_(module),
        prefix_(prefix),
        moved_(module ? " + moved" : ""),
        local_(!saves_context()),
        blocks_(analyse_blocks(dol, f, an.wait_loops, local_)) {}

  void run(const std::string& name) {
    put(out_, "void %s(PPCState*%s g) {\n", name.c_str(),
        local_ ? " restrict" : "");
    // Where the function returns to. A jump out of its middle (unresolved bctr,
    // branch to unknown code) is handed to the interpreter until the function
    // returns there; LR itself may by then hold an inner call's return.
    put(out_, "  const uint32_t lr0 = g->lr;\n  (void)lr0;\n");
    if (module_)
      put(out_,
          "  const uint32_t moved = %smoved;\n  const uint8_t* const code = "
          "g->ram + ((0x%08Xu + moved) & 0x3FFFFFFFu);\n  (void)code;\n",
          prefix_.c_str(), f_.start);
    if (local_)
      put(out_,
          "  PPCState l, *const s = &l;\n  l.ram = g->ram; l.l2c = g->l2c; "
          "l.self = g->self;\n");
    else
      put(out_, "  PPCState* const s = g;\n");
    // A busy-wait loop skips time from its second pass on: the first may find
    // that there is nothing to wait for.
    for (const auto& [_, b] : blocks_)
      if (b.safepoint) {
        put(out_, "  int waiting = 0;\n");
        break;
      }
    enter(f_.start);
    for (const auto& [start, b] : blocks_) {
      valid_ = b.valid;
      dirty_ = b.dirty;
      single_ = b.singles;
      if (b.label) put(out_, "L_%08X:;\n", start);
      if (b.safepoint) {
        sync();
        put(out_,
            "  if (waiting) {\n  waiting = 0;\n  ppc_safepoint(g, 0x%08Xu%s, "
            "%d);\n  }\n",
            start, moved_, an_.wait_loops.at(start));
      }
      bool falls_through = true;
      for (uint32_t a = start; a < b.end; a += 4) {
        const uint32_t w = *dol_.read32(a);
        falls_through = emit(a, w);
        single_ = singles_after(a, w, single_);
        ++stats_.instructions;
      }
      if (!falls_through) continue;
      if (b.end < f_.end) {
        enter(b.end);
      } else {
        store(dirty_);
        transfer(f_.end, "lr0");
        put(out_, "  return;\n");
      }
    }
    put(out_, "}\n\n");
  }

 private:
  void copy(RegSet regs, const char* to, const char* from) {
    if (!local_ || !regs) return;
    out_ += " ";
    for (int r = 0; r < kRegCount; ++r)
      if (regs >> r & 1) out_ += " " + copy_register(r, to, from);
    out_ += "\n";
  }
  void load(RegSet regs) { copy(regs, "s", "g"); }
  void store(RegSet regs) { copy(regs, "g", "s"); }

  // Before `g` is handed over: it gets the modified registers, and any of them
  // may change.
  void sync() {
    store(dirty_);
    dirty_ = valid_ = single_ = 0;
  }

  // Before continuing at block `t`: loads what it expects to find in `s`.
  void enter(uint32_t t) { load(blocks_.at(t).valid & ~valid_); }

  bool inside(uint32_t t) const { return t >= f_.start && t < f_.end; }

  bool saves_context() const {
    if (f_.stack_switch) return true;
    for (uint32_t a = f_.start; a < f_.end; a += 4) {
      const uint32_t w = *dol_.read32(a);
      if (decode(w) == Op::b && ppc_lk(w) &&
          an_.os.saves(ppc_branch_target(w, a)))
        return true;
    }
    return false;
  }

  // The most frequent instructions, without a function for the compiler to
  // inline: 7 % less work for it. Not loads and stores: their code grows.
  bool plain(Op op, uint32_t w) {
    const uint32_t d = ppc_rD(w), a = ppc_rA(w), b = ppc_rB(w);
    const char* special = ppc_spr(w) == PPC_SPR_LR    ? "lr"
                          : ppc_spr(w) == PPC_SPR_CTR ? "ctr"
                                                      : nullptr;
    if (op == Op::addi || op == Op::addis) {
      const uint32_t n =
          op == Op::addi ? uint32_t(ppc_simm(w)) : ppc_uimm(w) << 16;
      if (a)
        put(out_, "  s->gpr[%u] = s->gpr[%u] + 0x%Xu;\n", d, a, n);
      else
        put(out_, "  s->gpr[%u] = 0x%Xu;\n", d, n);
    } else if (op == Op::or_ && !ppc_rc(w)) {
      if (d == b)
        put(out_, "  s->gpr[%u] = s->gpr[%u];\n", a, d);
      else
        put(out_, "  s->gpr[%u] = s->gpr[%u] | s->gpr[%u];\n", a, d, b);
    } else if (op == Op::mtspr && special) {
      put(out_, "  s->%s = s->gpr[%u];\n", special, d);
    } else if (op == Op::mfspr && special) {
      put(out_, "  s->gpr[%u] = s->%s;\n", d, special);
    } else {
      return false;
    }
    return true;
  }

  void call(const std::string& prefix, uint32_t target) {
    char name[32];
    std::snprintf(name, sizeof name, "%s%08X", prefix.c_str(), target);
    called_.insert(name);
    put(out_, "  %s(g);\n", name);
  }

  // Calls `target` as a function that returns to `ret` (a C expression).
  void transfer(uint32_t target, const char* ret, uint32_t from = 0) {
    if (an_.os.loads(target)) {
      put(out_, "  ppc_load_context(g, 0x%08Xu);\n", target);
    } else if (fixed_.functions.count(target)) {
      call("f_", target);
    } else if (module_ && an_.functions.count(target)) {
      call(prefix_, target);
    } else if (from && moving(from)) {  // to another module
      ++stats_.dynamic_transfers;
      put(out_,
          "  ppc_call_indirect(g, 0x%08Xu + moved + ppc_linked_distance(code + "
          "%u), %s);\n",
          from, from - f_.start, ret);
    } else {
      ++stats_.dynamic_transfers;
      put(out_, "  ppc_call_indirect(g, 0x%08Xu%s, %s);\n", target,
          dol_.section_at(target) ? moved_ : "", ret);
    }
  }

  // Jump to `target` from inside the function: a goto, or a tail call.
  void jump(uint32_t from, uint32_t target) {
    if (inside(target)) {
      if (blocks_.at(target).safepoint && loops_back(from, target))
        put(out_, "  waiting = 1;\n");
      enter(target);
      put(out_, "  goto L_%08X;\n", target);
    } else {
      store(dirty_);
      transfer(target, "lr0", from);
      put(out_, "  return;\n");
    }
  }

  // Whether the game's linker completes the instruction.
  bool moving(uint32_t a) const { return module_ && module_->moving.count(a); }

  // Whether the instruction has a cheaper variant (ppc_op_<name>_sc) because of
  // a register known to hold singles: frC, which the Gekko rounds, or the one
  // stored.
  bool known_single(Op op, uint32_t w) const {
    auto single = [&](int slot, uint32_t r) {
      return bool(single_ >> (slot + int(r)) & 1);
    };
    const bool c0 = single(kPs0, ppc_rC(w)), c1 = single(kPs1, ppc_rC(w));
    const bool s0 = single(kPs0, ppc_rS(w)), s1 = single(kPs1, ppc_rS(w));
    switch (op) {
      case Op::fmuls:
      case Op::fmadds:
      case Op::fmsubs:
      case Op::fnmadds:
      case Op::fnmsubs:
      case Op::ps_muls0:
      case Op::ps_madds0:
        return c0;
      case Op::ps_muls1:
      case Op::ps_madds1:
        return c1;
      case Op::ps_mul:
      case Op::ps_madd:
      case Op::ps_msub:
      case Op::ps_nmadd:
      case Op::ps_nmsub:
        return c0 && c1;
      case Op::stfs:
        return s0;
      case Op::psq_st:
        return s0 && s1;
      default:
        return false;
    }
  }

  // Emits one instruction; returns whether execution can continue at the next
  // address.
  bool emit(uint32_t a, uint32_t w) {
    const Op op = decode(w);
    const Step st = register_step(a, w);
    load(st.reads & ~valid_);
    valid_ |= st.reads | st.writes;
    dirty_ |= st.writes;
    if (f_.stack_switch && a == f_.stack_save) {
      // Whoever switches back to this stack continues where the function
      // returns, or after its bctr. The runtime reads bit 0 of the address as
      // "found again by r1", and no function to load as "the stack in r1".
      const bool returns = decode(*dol_.read32(f_.stack_switch)) == Op::bclr;
      put(out_, "  ppc_op_stw(s, 0x%08Xu);\n", w);
      if (returns) {
        put(out_, "  if (_setjmp(*ppc_save_point(g, lr0 | 1))) return;\n");
      } else {
        put(out_, "  if (_setjmp(*ppc_save_point(g, (0x%08Xu%s) | 1))) {\n",
            f_.stack_switch + 4, moved_);
        transfer(f_.stack_switch + 4, "lr0");
        put(out_, "  return;\n  }\n");
      }
      return true;
    }
    if (f_.stack_switch && a == f_.stack_switch) {
      put(out_, "  g->pc = g->%s & ~3u;\n  ppc_load_context(g, 0);\n",
          op == Op::bclr ? "lr" : "ctr");
      return false;
    }
    switch (op) {
      case Op::b: {
        const uint32_t t = ppc_branch_target(w, a);
        if (ppc_lk(w)) {
          put(out_, "  s->lr = 0x%08Xu%s;\n", a + 4, moved_);
          sync();
          if (an_.os.saves(t)) {
            put(out_, "  if (!_setjmp(*ppc_save_point(g, 0x%08Xu%s)))\n", a + 4,
                moved_);
            call("f_", t);
            return true;
          }
          transfer(t, "g->lr", a);
          return !an_.os.loads(t);
        }
        jump(a, t);
        return false;
      }
      case Op::bc: {
        const uint32_t t = ppc_branch_target(w, a);
        if (ppc_lk(w)) {
          // bcl to the next instruction only reads the pc into LR.
          put(out_,
              "  { int taken = ppc_bc_taken(s, 0x%08Xu); s->lr = 0x%08Xu%s; "
              "(void)taken;\n",
              w, a + 4, moved_);
          if (t != a + 4) {
            sync();
            put(out_, "  if (taken) {\n");
            transfer(t, "g->lr");
            put(out_, "  }\n");
          }
          put(out_, "  }\n");
          return true;
        }
        if (always_taken(w)) {
          jump(a, t);
          return false;
        }
        put(out_, "  if (ppc_bc_taken(s, 0x%08Xu)) {\n", w);
        jump(a, t);
        put(out_, "  }\n");
        return true;
      }
      case Op::bclr:
        if (ppc_lk(w)) {
          put(out_,
              "  { uint32_t t = s->lr & ~3u; int taken = ppc_bc_taken(s, "
              "0x%08Xu); s->lr = 0x%08Xu%s;\n",
              w, a + 4, moved_);
          sync();
          put(out_, "  if (taken) ppc_call_indirect(g, t, 0x%08Xu%s); }\n",
              a + 4, moved_);
          return true;
        }
        if (always_taken(w)) {
          store(dirty_);
          put(out_, "  return;\n");
          return false;
        }
        put(out_, "  if (ppc_bc_taken(s, 0x%08Xu)) {\n", w);
        store(dirty_);
        put(out_, "  return;\n  }\n");
        return true;
      case Op::bcctr: {
        const bool always = ppc_bo(w) & 16;
        if (ppc_lk(w)) {
          put(out_,
              "  { uint32_t t = s->ctr & ~3u; int taken = ppc_bcctr_taken(s, "
              "0x%08Xu); s->lr = 0x%08Xu%s;\n",
              w, a + 4, moved_);
          sync();
          put(out_, "  if (taken) ppc_call_indirect(g, t, 0x%08Xu%s); }\n",
              a + 4, moved_);
          return true;
        }
        if (!always) put(out_, "  if (ppc_bcctr_taken(s, 0x%08Xu)) {\n", w);
        for (const JumpTable& jt : f_.jump_tables) {
          if (jt.bctr != a) continue;
          put(out_, "  switch (s->ctr%s) {\n", module_ ? " - moved" : "");
          std::set<uint32_t> seen;
          for (uint32_t t : jt.targets) {
            if (!seen.insert(t).second) continue;
            put(out_, "  case 0x%08Xu:\n", t);
            jump(a, t);
          }
          put(out_, "  }\n");
        }
        ++stats_.dynamic_transfers;
        store(dirty_);
        put(out_, "  ppc_call_indirect(g, s->ctr & ~3u, lr0);\n  return;\n");
        if (!always) put(out_, "  }\n");
        return !always;
      }
      case Op::sc:
        sync();
        put(out_,
            "  g->pc = 0x%08Xu%s;\n  ppc_op_sc(g, 0x%08Xu);\n  ppc_call(g, "
            "g->npc, 0x%08Xu%s);\n",
            a, moved_, w, a + 4, moved_);
        return true;
      case Op::rfi:
        sync();
        // OSLoadContext only restores the context: the runtime resumes the
        // thread it belongs to.
        if (f_.start == an_.os.load_context) {
          put(out_, "  ppc_op_rfi(g, 0x%08Xu);\n  return;\n", w);
          return false;
        }
        // A jump to SRR0: the OS uses it to enter real mode and to switch
        // thread contexts.
        ++stats_.dynamic_transfers;
        put(out_,
            "  ppc_op_rfi(g, 0x%08Xu);\n  ppc_call(g, g->npc, g->lr);\n  "
            "return;\n",
            w);
        return false;
      case Op::mtmsr:
        sync();
        put(out_,
            "  ppc_op_mtmsr(g, 0x%08Xu);\n  ppc_safepoint(g, 0x%08Xu%s, "
            "PPC_WAIT_NO);\n",
            w, a + 4, moved_);
        return true;
      case Op::tw:
      case Op::twi:
        sync();
        put(out_, "  g->pc = 0x%08Xu%s;\n  ppc_op_%s(g, 0x%08Xu);\n", a, moved_,
            op_name(op), w);
        return true;
      case Op::invalid:  // the interpreter reads what RAM holds there: a module
                         // may have been linked
        sync();
        put(out_, "  ppc_call(g, 0x%08Xu%s, lr0);\n  return;\n", a, moved_);
        return false;
      default:
        if (st.sync) sync();
        if (!st.sync && !moving(a) && plain(op, w)) return true;
        put(out_, "  ppc_op_%s%s(%s, ", op_name(op),
            known_single(op, w) ? "_sc" : "", st.sync ? "g" : "s");
        if (moving(a))
          put(out_, "0x%08Xu | ppc_linked_half(code + %u));\n", w & 0xFFFF0000,
              a - f_.start);
        else
          put(out_, "0x%08Xu);\n", w);
        return true;
    }
  }

  const Dol& dol_;
  const Analysis& an_;
  const Analysis& fixed_;
  const Function& f_;
  EmitStats& stats_;
  std::string& out_;
  std::set<std::string>& called_;
  const Module* const module_;
  const std::string prefix_;
  const char* const moved_;  // makes an address of this code the actual one
  const bool local_;         // registers in local variables
  const std::map<uint32_t, Block> blocks_;  // by start address
  // At the point being emitted: registers held in `s`, those modified there,
  // FPR slots known to hold a single.
  RegSet valid_ = 0, dirty_ = 0, single_ = 0;
};

// An unchanged file keeps its date, and is not compiled again.
bool write_file(const std::filesystem::path& path, const std::string& text,
                std::string* error) {
  std::ifstream old(path, std::ios::binary);
  if (old && std::string(std::istreambuf_iterator<char>(old), {}) == text)
    return true;
  std::ofstream out(path, std::ios::binary);
  out << text;
  if (!out) {
    *error = "cannot write " + path.string();
    return false;
  }
  return true;
}

}  // namespace

bool emit_c(const Dol& dol, const Analysis& an,
            const std::vector<Section>& loaded,
            const std::vector<Module>& modules, const std::string& dir,
            EmitStats* stats, std::string* error) {
  namespace fs = std::filesystem;
  std::error_code ec;
  fs::create_directories(dir, ec);
  std::set<std::string> old;  // left by the previous translation
  for (const auto& entry : fs::directory_iterator(dir, ec))
    if (entry.path().extension() == ".c")
      old.insert(entry.path().filename().string());

  const char* header =
      "#include \"ppc_sem.h\"\n#include \"ppc_runtime.h\"\n#include "
      "\"funcs.h\"\n\n";
  std::string funcs = "#pragma once\n#include \"ppc_state.h\"\n\n";
  std::string table_prototypes =
      "#include \"ppc_runtime.h\"\n#include \"funcs.h\"\n\n";
  std::string table = "\nconst PPCFuncEntry ppc_gen_functions[] = {\n";
  std::string chunk;
  std::set<std::string> called;  // in the chunk: all of them would be a header
                                 // of 4 MB in Brawl, read 900 times
  size_t in_chunk = 0;           // guest instructions
  const char* prototype = "void %s(PPC_NOESCAPE PPCState* s);\n";
  auto flush = [&]() {
    if (!in_chunk) return true;
    char name[32];
    std::snprintf(name, sizeof name, "gen_%04zu.c", stats->files++);
    in_chunk = 0;
    old.erase(name);
    std::string prototypes;
    for (const std::string& f : called) put(prototypes, prototype, f.c_str());
    called.clear();
    const bool ok = write_file(fs::path(dir) / name,
                               header + prototypes + "\n" + chunk, error);
    chunk.clear();
    return ok;
  };

  auto emit = [&](const Dol& code, const Analysis& a, const Function& f,
                  const std::string& name, const Module* module = nullptr,
                  const std::string& prefix = {}) {
    put(table_prototypes, prototype, name.c_str());
    FunctionEmitter(code, a, an, f, *stats, chunk, called, module, prefix)
        .run(name);
    in_chunk += (f.end - f.start) / 4;
    return in_chunk < kInstructionsPerFile || flush();
  };

  for (const auto& [start, f] : an.functions) {
    char name[32];
    std::snprintf(name, sizeof name, "f_%08X", start);
    put(table, "  {0x%08Xu, %s},\n", start, name);
    ++stats->functions;
    if (!emit(dol, an, f, name)) return false;
  }
  if (!flush()) return false;

  // The same function often comes back in several of them, unchanged.
  std::string loaded_table;
  std::set<std::pair<uint32_t, uint64_t>> done;
  for (const Section& section : loaded) {
    Dol with = dol;
    with.sections.push_back(section);
    Analysis a = analyze(with);
    a.os = an.os;
    for (auto it = a.functions.lower_bound(section.address);
         it != a.functions.end() && section.contains(it->first); ++it) {
      const Function& f = it->second;
      const uint32_t size = f.end - f.start;
      const uint64_t hash = ppc_code_hash(
          section.bytes.data() + (f.start - section.address), size);
      if (f.hit_invalid || !done.emplace(f.start, hash).second) continue;
      char name[48];
      std::snprintf(name, sizeof name, "f_%08X_%016llX", f.start,
                    (unsigned long long)hash);
      put(loaded_table, "  {0x%08Xu, %u, 0x%016llXu, %s},\n", f.start, size,
          (unsigned long long)hash, name);
      ++stats->loaded_functions;
      if (!emit(with, a, f, name)) return false;
    }
  }

  // Some are on the disc twice.
  std::string module_table, module_parts;
  std::set<std::pair<uint32_t, uint64_t>> known;
  for (const Module& m : modules) {
    Dol alone;
    alone.sections = m.sections;
    alone.entry = m.prolog;
    char prefix[16];
    std::snprintf(prefix, sizeof prefix, "m%zu_", stats->modules);
    Analysis a = analyze(alone);
    a.os = an.os;
    std::erase_if(a.functions,
                  [](const auto& f) { return f.second.hit_invalid; });
    bool used = false;
    for (const Section& s : m.sections) {
      if (!s.is_text) continue;
      std::vector<uint8_t> code = s.bytes;
      std::string moving, functions;
      size_t moving_count = 0, function_count = 0;
      for (auto it = m.moving.lower_bound(s.address);
           it != m.moving.end() && s.contains(it->first); ++it) {
        const uint32_t at = it->first - s.address,
                       kind = it->second == 0xFFFF       ? PPC_MOVING_HALF
                              : it->second == 0xFFFFFFFF ? PPC_MOVING_ALL
                                                         : PPC_MOVING_BRANCH;
        for (uint32_t b = 0; b < 4 && at + b < s.size; ++b)
          code[at + b] &= uint8_t(~it->second >> (24 - 8 * b));
        put(moving, "%u,", at | kind);
        ++moving_count;
      }
      const uint64_t hash = ppc_code_hash(code.data(), code.size());
      if (!known.emplace(m.id, hash).second) continue;
      used = true;
      for (auto it = a.functions.lower_bound(s.address);
           it != a.functions.end() && s.contains(it->first); ++it) {
        char name[32];
        std::snprintf(name, sizeof name, "%s%08X", prefix, it->first);
        put(functions, "{0x%08Xu,%s},\n", it->first, name);
        ++function_count;
      }
      if (!function_count) continue;
      put(module_parts, "static const uint32_t %smoving_%d[] = {", prefix,
          s.index);
      module_parts += moving + "0};\n";
      put(module_parts, "static const PPCFuncEntry %sfunctions_%d[] = {\n",
          prefix, s.index);
      module_parts += functions + "};\n";
      put(module_table,
          "  {%u, 0x%08Xu, %u, 0x%016llXu, %smoving_%d, %zu, %sfunctions_%d, "
          "%zu, &%smoved},\n",
          m.id, s.address, s.size, (unsigned long long)hash, prefix, s.index,
          moving_count, prefix, s.index, function_count, prefix);
      ++stats->module_sections;
    }
    if (!used) continue;
    put(funcs, "extern uint32_t %smoved;\n", prefix);
    put(module_parts, "uint32_t %smoved;\n", prefix);
    ++stats->modules;
    for (const auto& [start, f] : a.functions) {
      char name[32];
      std::snprintf(name, sizeof name, "%s%08X", prefix, start);
      ++stats->loaded_functions;
      if (!emit(alone, a, f, name, &m, prefix)) return false;
    }
  }
  if (!flush()) return false;
  put(table,
      "};\nconst size_t ppc_gen_function_count = %zu;\n\nconst PPCWaitLoop "
      "ppc_gen_wait_loops[] = {\n",
      an.functions.size());
  for (const auto& [head, wait] : an.wait_loops)
    put(table, "  {0x%08Xu, %d},\n", head, wait);
  put(table, "};\nconst size_t ppc_gen_wait_loop_count = %zu;\n",
      an.wait_loops.size());
  put(table,
      "const PPCContextFunctions ppc_gen_contexts = {0x%08Xu, 0x%08Xu, "
      "0x%08Xu, 0x%08Xu};\n",
      an.os.save_context, an.os.load_context, an.os.save_jump, an.os.load_jump);
  put(table, "const uint32_t ppc_gen_entry = 0x%08Xu;\n", dol.entry);
  table += "const PPCLoadedFunction ppc_gen_loaded[] = {\n" + loaded_table;
  put(table, "};\nconst size_t ppc_gen_loaded_count = %zu;\n", done.size());
  table += module_parts + "const PPCModuleCode ppc_gen_modules[] = {\n" +
           module_table;
  put(table, "};\nconst size_t ppc_gen_module_count = %zu;\n",
      stats->module_sections);
  old.erase("table.c");
  for (const auto& name : old) fs::remove(fs::path(dir) / name, ec);
  return write_file(fs::path(dir) / "funcs.h", funcs, error) &&
         write_file(fs::path(dir) / "table.c", table_prototypes + table,
                    error) &&
         write_file(fs::path(dir) / "recompiler.txt", RECOMPILER_VERSION "\n",
                    error);
}

}  // namespace ppc
