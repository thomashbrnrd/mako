// Recompiled code at run time: calls the recompiler could not bind, OS threads
// as fibers, interrupts.
//
// A guest call is a native call, so each OS thread needs its own native stack:
// a fiber. Only one fiber runs at a time, which keeps runs deterministic. A
// thread is suspended where its context is saved (OSSaveContext, or an
// interrupt taken at a safe point) and resumed by OSLoadContext with a longjmp
// back to that point. The game's own setjmp and longjmp work the same way: some
// games (Mario Party) switch between stacks of their own with them.
#include <setjmp.h>

#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <vector>

#include "embed.hpp"
#include "fiber.hpp"
#include "game.hpp"
#include "interp.hpp"
#include "loaded_code.hpp"
#include "ppc_runtime.h"
#include "ppc_sem.h"
#include "runtime.hpp"

namespace {

bool saves_context(uint32_t f) {
  return f &&
         (f == game->contexts->save_context || f == game->contexts->save_jump);
}
bool loads_context(uint32_t f) {
  return f &&
         (f == game->contexts->load_context || f == game->contexts->load_jump);
}

// Where a saved OSContext continues: the fiber, the guest pc of the save point
// and a jump buffer in a frame of that fiber that stays live while the thread
// is suspended.
struct Resume {
  Fiber* fiber;
  uint32_t pc;
  jmp_buf buf;
};

PPCState* g_state;
Fiber g_main;
Fiber* g_current = &g_main;
std::vector<std::unique_ptr<Fiber>> g_fibers;
std::map<uint32_t, Resume> g_resumes;  // by address of the OSContext or jmp_buf
Resume* g_pending = nullptr;  // where the fiber being switched to continues

[[noreturn]] void fatal(const char* what, uint32_t value) {
  std::fprintf(stderr, "fatal: %s %08X\n", what, value);
  leave(1);
  std::abort();
}

Resume* bind(uint32_t ctx, uint32_t pc) {
  Resume& r = g_resumes[ctx];
  r.fiber = g_current;
  r.pc = pc;
  return &r;
}

[[noreturn]] void switch_to(Fiber* to, Resume* resume) {
  Fiber* from = g_current;
  g_pending = resume;
  g_current = to;
  Fiber::switch_to(*from, *to);
  // Switched back to `from`, by OSLoadContext of one of its saved contexts.
  Resume* r = g_pending;
  g_pending = nullptr;
  if (!r) fatal("fiber resumed without a context", 0);
  jump_to(r->buf);
}

// A new thread: its registers are loaded, it starts at its entry point. An OS
// thread returns into OSExitThread, which never returns; a process of Mario
// Party returns to its own entry point and starts again, as often as it likes.
void thread_main() {
  PPCState* s = g_state;
  ppc_call(s, s->pc, s->lr);
  for (;;) ppc_call(s, s->lr & ~3u, 0);
}

[[noreturn]] void start_thread() {
  Fiber* f = nullptr;
  for (auto& candidate :
       g_fibers) {  // reuse a fiber no saved context refers to any more
    bool bound = candidate.get() == g_current;
    for (const auto& [_, r] : g_resumes)
      bound = bound || r.fiber == candidate.get();
    if (!bound) f = candidate.get();
  }
  if (!f) {
    g_fibers.push_back(std::make_unique<Fiber>());
    f = g_fibers.back().get();
  }
  f->start(thread_main);
  Fiber* from = g_current;
  g_current = f;
  Fiber::switch_to(*from, *f);
  Resume* r = g_pending;
  g_pending = nullptr;
  if (!r) fatal("fiber resumed without a context", 0);
  jump_to(r->buf);
}

// Interrupt taken in interpreted code: the handler runs on in the interpreter
// loop of the caller.
uint32_t pending_vector(PPCState* s, Wait wait) {
  check_limits(s);
  return hardware().pending_exception(s, wait);
}

// The game went to another stack of its own, at s->pc (stack_switch in
// recomp/src/analysis.hpp).
[[noreturn]] void switch_stack(PPCState* s) {
  auto it = g_resumes.find(s->gpr[1]);
  if (it == g_resumes.end()) start_thread();
  // Each wait ends once: a fiber that none is left on can run something else.
  static Resume resumed;
  resumed = it->second;
  g_resumes.erase(it);
  if (resumed.pc != s->pc) start_thread();
  if (resumed.fiber == g_current) jump_to(resumed.buf);
  switch_to(resumed.fiber, &resumed);
}

}  // namespace

extern "C" void ppc_load_context(PPC_NOESCAPE PPCState* s, uint32_t function) {
  if (!function) switch_stack(s);
  const uint32_t ctx = s->gpr[3];
  // The game's own code restores the registers: OSLoadContext, recompiled with
  // its final rfi only setting PC and MSR, or longjmp, which returns to the LR
  // it restored.
  ppc_lookup(function)(s);
  s->pc = function == game->contexts->load_jump ? s->lr & ~3u : s->npc;
  auto it = g_resumes.find(ctx);
  static const bool trace = std::getenv("PPC_TRACE_CONTEXTS") !=
                            nullptr;  // read once: runs per thread switch
  if (trace)
    std::fprintf(stderr, "load context %08X srr0 %08X: %s\n", ctx, s->pc,
                 it == g_resumes.end()    ? "unknown"
                 : it->second.pc == s->pc ? "resume"
                                          : "stale");
  if (it != g_resumes.end() && it->second.pc == s->pc) {
    if (it->second.fiber == g_current) jump_to(it->second.buf);
    switch_to(it->second.fiber, &it->second);
  }
  // A context that was never saved here is a thread that has not run yet.
  if (it != g_resumes.end()) g_resumes.erase(it);
  start_thread();
}

extern "C" jmp_buf* ppc_save_point(PPC_NOESCAPE PPCState* s,
                                   uint32_t resume_pc) {
  if (resume_pc & 1) return &bind(s->gpr[1], resume_pc & ~3u)->buf;
  return &bind(s->gpr[3], resume_pc)->buf;
}

extern "C" void ppc_safepoint(PPC_NOESCAPE PPCState* s, uint32_t pc, int wait) {
  const uint32_t vector = pending_vector(s, Wait(wait));
  if (!vector) return;
  Resume* r = bind(current_os_context(s), pc);
  if (_setjmp(r->buf)) return;  // the handler resumed the interrupted context
  log_exception(s, vector, pc);
  ppc_exception(s, vector, pc);
  ppc_call(s, s->npc, pc);
}

// PPC_TRACE_TAIL=N: the last N interpreted instructions (pc, r1, lr), printed
// when the run stops.
namespace {
struct TailStep {
  uint32_t pc, r1, lr;
};
std::vector<TailStep> g_tail;
uint64_t g_tail_next = 0;
}  // namespace

extern "C" void native_print_tail() {
  for (size_t i = 0; i < g_tail.size(); ++i) {
    const TailStep& t = g_tail[(g_tail_next + i) % g_tail.size()];
    if (!t.pc) continue;
    const char* kind = t.pc & 1   ? "native call"
                       : t.pc & 2 ? "returned to"
                                  : "interpreted";
    std::fprintf(stderr, "  %-12s %08X  r1 %08X  %s %08X\n", kind, t.pc & ~3u,
                 t.r1, t.pc & 2 ? "ctr" : "lr", t.lr);
  }
}

// The SDK's exception vector, the same in every game but for three words: the
// exception number and the default handler's address. Run natively when RAM
// holds exactly this code. It runs each time the CPU wakes up, with cold
// caches, where the interpreter's scattered code costs several microseconds.
namespace {
// clang-format off
#define SDK_VECTOR(X)                                                                                              \
  X(0, mtspr, 0x7C9043A6) X(1, lwz, 0x808000C0) X(2, stw, 0x9064000C) X(3, mfspr, 0x7C7042A6)                       \
  X(4, stw, 0x90640010) X(5, stw, 0x90A40014) X(6, lhz, 0xA06401A2) X(7, ori, 0x60630002) X(8, sth, 0xB06401A2)     \
  X(9, mfcr, 0x7C600026) X(10, stw, 0x90640080) X(11, mfspr, 0x7C6802A6) X(12, stw, 0x90640084)                     \
  X(13, mfspr, 0x7C6902A6) X(14, stw, 0x90640088) X(15, mfspr, 0x7C6102A6) X(16, stw, 0x9064008C)                   \
  X(17, mfspr, 0x7C7A02A6) X(18, stw, 0x90640198) X(19, mfspr, 0x7C7B02A6) X(20, stw, 0x9064019C)                   \
  X(21, or, 0x7C651B78) X(22, ori, 0x60000000) X(23, mfmsr, 0x7C6000A6) X(24, ori, 0x60630030)                      \
  X(25, mtspr, 0x7C7B03A6)
// clang-format on
constexpr uint32_t kVectorTail[] = {0x808000D4, 0x54A507BD, 0x40820014,
                                    0,          0,          0x7CBA03A6,
                                    0x4C000064, 0x546515BA, 0x80A53000,
                                    0x7CBA03A6, 0x4C000064};  // from word 27

bool run_sdk_vector(PPCState* s) {
  uint32_t code[27 + std::size(kVectorTail)];
  for (uint32_t i = 0; i < std::size(code); ++i)
    code[i] = ppc_read32(s, s->pc + 4 * i);
  bool same = code[26] >> 16 == 0x3860 && code[30] >> 16 == 0x3CA0 &&
              code[31] >> 16 == 0x38A5;  // li r3; lis, addi r5
#define X(i, op, word) same &= code[i] == word;
  SDK_VECTOR(X)
#undef X
  for (uint32_t i = 0; i < std::size(kVectorTail); ++i)
    same &= code[27 + i] == kVectorTail[i] || i == 3 || i == 4;
  if (!same) return false;
#define X(i, op, word) ppc_op_##op(s, word);
#define ppc_op_or ppc_op_or_
  SDK_VECTOR(X)
#undef ppc_op_or
#undef X
  ppc_op_addi(s, code[26]);
  ppc_op_lwz(s, code[27]);
  ppc_op_rlwinm(s, code[28]);
  if (s->gpr[5]) {  // recoverable: the handler registered for this exception
    ppc_op_rlwinm(s, code[34]);
    ppc_op_lwz(s, code[35]);
  } else {
    ppc_op_addis(s, code[30]);
    ppc_op_addi(s, code[31]);
  }
  ppc_op_mtspr(s, code[32]);
  ppc_op_rfi(s, code[33]);
  s->pc = s->npc;
  return true;
}
}  // namespace

extern "C" void ppc_call(PPC_NOESCAPE PPCState* s, uint32_t target,
                         uint32_t return_pc) {
  static const bool tail_init = [] {
    if (const char* n = std::getenv("PPC_TRACE_TAIL"))
      g_tail.resize(std::strtoul(n, nullptr, 0));
    return true;
  }();
  (void)tail_init;
  g_state = s;
  if (loads_context(target)) ppc_load_context(s, target);
  if (saves_context(target))
    fatal("context saved through a pointer, from", return_pc);
  if (PPCFunc fn = ppc_lookup(target)) {
    fn(s);
    return;
  }
  // Interpret until the code returns. The stack pointer check keeps a recursive
  // call through the same return address from stopping early.
  const uint32_t sp = s->gpr[1];
  s->pc = target;
  volatile uint32_t from = 0;  // the instruction before
  volatile bool after_rfi =
      false;  // also set when a saved context resumes here, as after its rfi
  for (;;) {
    if (s->pc == return_pc && s->gpr[1] >= sp) return;
    if (loads_context(s->pc)) ppc_load_context(s, s->pc);
    if (saves_context(s->pc) && _setjmp(bind(s->gpr[3], s->lr)->buf)) {
      after_rfi = true;
      continue;
    }
    if (const Wait wait = wait_loop(from, s->pc);
        wait != Wait::kNo && !after_rfi) {
      if (const uint32_t vector = pending_vector(s, wait)) {
        if (_setjmp(bind(current_os_context(s), s->pc)->buf)) {
          after_rfi = true;
          continue;
        }
        log_exception(s, vector, s->pc);
        ppc_exception(s, vector, s->pc);
        s->pc = s->npc;
      }
    }
    // Interpreted code (exception vectors, handlers) calling recompiled code
    // runs it natively; its blr returns here, with LR holding where execution
    // continues.
    if (PPCFunc fn = ppc_lookup(s->pc)) {
      if (!g_tail.empty())
        g_tail[g_tail_next++ % g_tail.size()] = {s->pc | 1, s->gpr[1],
                                                 s->lr};  // native call
      fn(s);
      if (!g_tail.empty())
        g_tail[g_tail_next++ % g_tail.size()] = {s->lr | 2, s->gpr[1],
                                                 s->ctr};  // its return
      s->pc = s->lr & ~3u;
      from = 0;
      after_rfi = false;
      continue;
    }
    if ((s->pc & ~0xF00u) == 0 && g_tail.empty() && run_sdk_vector(s)) {
      after_rfi = true;
      continue;
    }
    code_interpreted(s, s->pc);
    const uint32_t w = ppc_read32(s, s->pc);
    from = s->pc;
    if (!g_tail.empty())
      g_tail[g_tail_next++ % g_tail.size()] = {s->pc, s->gpr[1], s->lr};
    ppc::execute(s, w);
    after_rfi = is_rfi(w);
    if (is_mtmsr(w)) {
      if (const uint32_t vector = pending_vector(s, Wait::kNo)) {
        if (_setjmp(bind(current_os_context(s), s->pc)->buf)) {
          after_rfi = true;
          continue;
        }
        log_exception(s, vector, s->pc);
        ppc_exception(s, vector, s->pc);
        s->pc = s->npc;
      }
    }
  }
}
