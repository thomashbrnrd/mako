// Switching between native stacks. The one part of the runtime written for each
// processor, or left to the system (Windows, which must know of every stack).
#pragma once

#include <setjmp.h>

#include <cstdint>
#include <memory>

class Fiber {
 public:
  // Gives it a stack, on which the first switch to it calls `run`, which must
  // not return. A fiber that will not be resumed can be started again.
  void start(void (*run)());
  // Suspends the running code as `from`, and goes on with `to`.
  static void switch_to(Fiber& from, Fiber& to);

 private:
  void* context_ = nullptr;  // the top of its stack, or the system's fiber
  std::unique_ptr<uint8_t[]>
      stack_;  // none for the thread's own, or the system's
};

// longjmp to a point saved with _setjmp on the same stack.
[[noreturn]] void jump_to(jmp_buf saved);
