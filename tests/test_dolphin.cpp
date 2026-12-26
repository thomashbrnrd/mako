// Our interpreter, or with a second argument our recompiler (with a third, the
// library that mako-cc made of its code), against Dolphin's
// interpreter, on the cases of tests/data/semantics.bin (made, and its format
// described, by tools/dolphin_semantics.py). Differences we know and keep:
// - FPSCR is not compared: our semantics do not keep it up to date;
// - the non-IEEE mode (FPSCR bit 2) makes results below the smallest normal
// single zero, ours stay; in that mode
//   Dolphin's reciprocal estimates also lose the sign of zero, infinite and out
//   of range results;
// - a NaN may differ in sign or payload; the unused top half of fctiw's result
// does not tell a negative zero;
// - fused multiply-adds to single round twice (to double, then single), which
// can differ by the last bit, or round
//   the largest single to infinity; the negated ones may give the other zero;
// - Dolphin's interpreter departs from the PowerPC manual, and from Dolphin's
// own recompiler, for ps_abs, the carry of
//   addme and subfme, and fctiw of negative numbers in non-IEEE mode.
#include <setjmp.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "dol.hpp"
#include "game.hpp"
#include "interp.hpp"
#include "ppc_decode.hpp"
#include "ppc_runtime.h"
#include "ppc_sem.h"

using namespace ppc;

namespace {

constexpr size_t kIn = 96, kOut = 56;
constexpr uint32_t kOutput = 0x80800000, kMemory = 32;

uint32_t be32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 |
         p[3];
}
uint64_t be64(const uint8_t* p) {
  return uint64_t(be32(p)) << 32 | be32(p + 4);
}

bool any_of(Op op, std::initializer_list<Op> ops) {
  return std::find(ops.begin(), ops.end(), op) != ops.end();
}

bool same_float(Op op, bool non_ieee, uint64_t ours, uint64_t dolphin) {
  if (ours == dolphin) return true;
  if (any_of(op, {Op::fctiw, Op::fctiwz})) {
    const int32_t a = int32_t(ours), b = int32_t(dolphin);
    return a == b || (op == Op::fctiw && non_ieee && b < 0 && a == b - 1);
  }
  const double a = ppc_bits_f64(ours), b = ppc_bits_f64(dolphin);
  if (a != a && b != b) return true;
  if (op == Op::ps_abs) return ours == (dolphin & ~(1ull << 63));
  if (non_ieee && b == 0 && std::fabs(a) <= 0x1p-126) return true;
  if (non_ieee && any_of(op, {Op::fres, Op::ps_res}))
    return std::fabs(a) == std::fabs(b);
  if (any_of(op, {Op::fnmadd, Op::fnmadds, Op::ps_nmadd, Op::fnmsub,
                  Op::fnmsubs, Op::ps_nmsub}) &&
      a == 0 && b == 0)
    return true;
  if (any_of(op, {Op::fmadds, Op::fmsubs, Op::fnmadds, Op::fnmsubs}))
    return std::nextafter(float(b), float(a)) == float(a);
  return false;
}

void put32(uint8_t* p, uint32_t v) {
  p[0] = v >> 24, p[1] = v >> 16, p[2] = v >> 8, p[3] = v;
}
void put64(uint8_t* p, uint64_t v) {
  put32(p, v >> 32), put32(p + 4, uint32_t(v));
}

std::unique_ptr<PPCState> new_state(uint8_t* ram, uint8_t* l2c) {
  auto s = std::make_unique<PPCState>();
  ppc_init_state(s.get());
  s->ram = ram;
  s->l2c = l2c;
  s->self = s.get();
  return s;
}

// Each case's instruction in our interpreter; its results as Dolphin's are
// written.
std::vector<uint8_t> interpreted(const std::vector<uint8_t>& file,
                                 size_t count) {
  uint8_t *l2c, *ram = ppc_alloc_ram(&l2c);
  std::vector<uint8_t> out(count * kOut);
  for (size_t i = 0; i < count; ++i) {
    const uint8_t* r = &file[i * (kIn + kOut)];
    const auto s = new_state(ram, l2c);
    s->pc = 0x80010000;
    s->gpr[4] = be32(r + 4), s->gpr[5] = be32(r + 8), s->gpr[3] = be32(r + 12);
    ppc_set_xer(s.get(), be32(r + 16));
    for (uint32_t f = 0; f < 8; ++f)
      ppc_set_cr_field(s.get(), f, be32(r + 20) >> (28 - 4 * f) & 15);
    s->spr[PPC_SPR_GQR0 + 1] = be32(r + 24);
    s->fpscr = be32(r + 28);
    s->ps[1][0] = 1.5, s->ps[1][1] = -2.5;
    for (int f = 0; f < 6; ++f)
      s->ps[2 + f / 2][f % 2] = ppc_bits_f64(be64(r + 32 + 8 * f));
    uint8_t* const memory = ram + (kOutput & 0x3FFFFFFF) + i * kOut + kMemory;
    std::memcpy(memory, r + 80, 16);

    execute(s.get(), be32(r));

    uint32_t cr = 0;
    for (uint32_t f = 0; f < 8; ++f) cr = cr << 4 | ppc_field(s.get(), f);
    uint8_t* const o = &out[i * kOut];
    put32(o, s->gpr[3]), put32(o + 4, s->gpr[4]), put32(o + 8, cr),
        put32(o + 12, ppc_xer(s.get()));
    put64(o + 16, ppc_f64_bits(s->ps[1][0])),
        put64(o + 24, ppc_f64_bits(s->ps[1][1]));
    std::memcpy(o + kMemory, memory, 16);
  }
  return out;
}

jmp_buf g_finished;

// The program Dolphin ran, translated by our recompiler: it writes the same
// results in memory, then loops for ever.
std::vector<uint8_t> translated(const char* path, size_t count) {
  std::string error;
  const auto dol = Dol::load(path, &error);
  if (!dol || dol->entry != game->entry) {
    std::printf("cannot run %s %s\n", path, error.c_str());
    return {};
  }
  uint8_t *l2c, *ram = ppc_alloc_ram(&l2c);
  for (const auto& section : dol->sections)
    std::memcpy(ram + (section.address & 0x3FFFFFFF), section.bytes.data(),
                section.bytes.size());
  ppc_register_functions(game->functions, game->function_count, nullptr, 0);
  const auto s = new_state(ram, l2c);
  if (!setjmp(g_finished)) ppc_lookup(dol->entry)(s.get());
  const uint8_t* out = ram + (kOutput & 0x3FFFFFFF);
  return {out, out + count * kOut};
}

}  // namespace

// What translated code asks of the runtime (runtime/native.cpp).
extern "C" void ppc_safepoint(PPC_NOESCAPE PPCState*, uint32_t, int wait) {
  if (wait) longjmp(g_finished, 1);
}
extern "C" void ppc_call(PPC_NOESCAPE PPCState*, uint32_t target, uint32_t) {
  std::printf("unexpected call to %08X\n", target);
  std::exit(2);
}
extern "C" jmp_buf* ppc_save_point(PPC_NOESCAPE PPCState*, uint32_t) {
  std::exit(2);
}
extern "C" void ppc_load_context(PPC_NOESCAPE PPCState*, uint32_t) {
  std::exit(2);
}

int main(int argc, char** argv) {
  if (argc < 2) return 2;
  std::ifstream in(argv[1], std::ios::binary);
  const std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), {});
  if (file.empty() || file.size() % (kIn + kOut)) {
    std::printf("cannot read %s\n", argv[1]);
    return 2;
  }
  std::map<std::string, std::pair<int, int>> kinds;  // failures, cases
  const size_t count = file.size() / (kIn + kOut);
  if (argc > 3 && !load_game(argv[3])) {
    std::printf("cannot load %s\n", argv[3]);
    return 2;
  }
  const std::vector<uint8_t> results =
      argc > 2 ? translated(argv[2], count) : interpreted(file, count);
  if (results.empty()) return 2;
  for (size_t i = 0; i < count; ++i) {
    const uint8_t *r = &file[i * (kIn + kOut)], *want = r + kIn,
                  *got = &results[i * kOut];
    const uint32_t w = be32(r), fpscr = be32(r + 28);
    const Op op = decode(w);
    const bool carry_differs = op == Op::addme || op == Op::subfme;
    std::string bad;
    static const char* const names[4] = {"rD", "rA", "CR", "XER"};
    char text[200];
    for (int k = 0; k < 4; ++k)
      if ((be32(got + 4 * k) ^ be32(want + 4 * k)) &
          ~(k == 3 && carry_differs ? 1u << 29 : 0)) {
        std::snprintf(text, sizeof text, " %s %08X, Dolphin %08X", names[k],
                      be32(got + 4 * k), be32(want + 4 * k));
        bad += text;
      }
    for (int k = 0; k < 2; ++k)
      if (const uint64_t a = be64(got + 16 + 8 * k),
          b = be64(want + 16 + 8 * k);
          !same_float(op, fpscr & 4, a, b)) {
        std::snprintf(text, sizeof text, " ps%d %016llX, Dolphin %016llX", k,
                      (unsigned long long)a, (unsigned long long)b);
        bad += text;
      }
    if (std::memcmp(got + kMemory, want + kMemory, 16)) bad += " memory";
    auto& kind = kinds[op_name(op)];
    ++kind.second;
    if (bad.empty()) continue;
    if (++kind.first > 3) continue;
    std::printf(
        "FAIL %s %08X rA %08X rB %08X fA %016llX fB %016llX fC %016llX FPSCR "
        "%X:%s\n",
        op_name(op), w, be32(r + 4), be32(r + 8),
        (unsigned long long)be64(r + 32), (unsigned long long)be64(r + 48),
        (unsigned long long)be64(r + 64), fpscr, bad.c_str());
  }
  int failures = 0;
  for (const auto& [name, n] : kinds)
    if (n.first)
      failures += n.first, std::printf("%s: %d of %d cases differ\n",
                                       name.c_str(), n.first, n.second);
  std::printf("%zu cases, %zu instructions, %d failures\n", count, kinds.size(),
              failures);
  return failures != 0;
}
