// Two native stacks taking turns, as the game's threads do: by a switch, then a
// longjmp back to a saved point.
#include <setjmp.h>

#include <cstdio>
#include <vector>

#include "fiber.hpp"

namespace {

void *g_main, *g_other;
jmp_buf g_saved;
int g_turns = 0;
double g_sum = 0;

void other() {
  volatile double kept = 0.5;  // printf needs an aligned stack for it
  for (;;) {
    if (!_setjmp(g_saved)) {
      ++g_turns;
      g_sum += kept;
      fiber_switch(&g_other, g_main);
      _longjmp(g_saved, 1);
    }
    std::printf("turn %d, %.1f\n", g_turns, double(kept));
  }
}

}  // namespace

int main() {
  std::vector<unsigned char> stack(1 << 18);
  g_other = fiber_start(stack.data() + stack.size(), other);
  unsigned a = 1, b = 2, c = 3, d = 4,
           e = 5;  // kept in registers a switch must preserve
  double x = 1.5;
  for (int i = 0; i < 1000; ++i) {
    fiber_switch(&g_main, g_other);
    a += b, b += c, c += d, d += e, e ^= a & 7, x += 0.25;
  }
  unsigned a2 = 1, b2 = 2, c2 = 3, d2 = 4, e2 = 5;
  for (int i = 0; i < 1000; ++i)
    a2 += b2, b2 += c2, c2 += d2, d2 += e2, e2 ^= a2 & 7;
  const bool ok = g_turns == 1000 && g_sum == 500 && x == 251.5 && a == a2 &&
                  b == b2 && c == c2 && d == d2 && e == e2;
  std::puts(ok ? "fibers passed" : "fibers FAILED");
  return !ok;
}
