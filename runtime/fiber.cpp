#include "fiber.hpp"

#include <algorithm>
#include <cstdint>

#if defined(__APPLE__)
#define FIBER_SYM(name) "_" #name
#else
#define FIBER_SYM(name) #name
#endif

namespace {
constexpr size_t kStack =
    8 << 20;  // the renderer runs on the game thread that draws
}

#ifdef _WIN32

#include <windows.h>

void Fiber::start(void (*run)()) {
  if (context_) DeleteFiber(context_);
  context_ = CreateFiberEx(
      1 << 16, kStack, FIBER_FLAG_FLOAT_SWITCH,
      [](void* f) { reinterpret_cast<void (*)()>(f)(); },
      reinterpret_cast<void*>(run));
}

void Fiber::switch_to(Fiber& from, Fiber& to) {
  if (!IsThreadAFiber())
    ConvertThreadToFiberEx(nullptr, FIBER_FLAG_FLOAT_SWITCH);
  from.context_ = GetCurrentFiber();
  SwitchToFiber(to.context_);
}

void jump_to(jmp_buf saved) {
  // Without a frame, longjmp restores the registers and does not unwind.
  reinterpret_cast<_JUMP_BUFFER*>(saved)->Frame = 0;
  longjmp(saved, 1);
}

#else

// Saves what a call must preserve on the current stack, stores its top in
// *from_sp and goes on from the stack `to_sp`.
extern "C" void fiber_switch(void** from_sp, void* to_sp);
extern "C" void fiber_entry();

#if defined(__aarch64__)
asm(".text\n.p2align 2\n.globl " FIBER_SYM(fiber_switch) "\n" FIBER_SYM(fiber_switch) ":\n"
    "  sub sp, sp, #160\n"
    "  stp x19, x20, [sp, #0]\n  stp x21, x22, [sp, #16]\n  stp x23, x24, [sp, #32]\n"
    "  stp x25, x26, [sp, #48]\n  stp x27, x28, [sp, #64]\n  stp x29, x30, [sp, #80]\n"
    "  stp d8, d9, [sp, #96]\n  stp d10, d11, [sp, #112]\n  stp d12, d13, [sp, #128]\n  stp d14, d15, [sp, #144]\n"
    "  mov x9, sp\n  str x9, [x0]\n  mov sp, x1\n"
    "  ldp x19, x20, [sp, #0]\n  ldp x21, x22, [sp, #16]\n  ldp x23, x24, [sp, #32]\n"
    "  ldp x25, x26, [sp, #48]\n  ldp x27, x28, [sp, #64]\n  ldp x29, x30, [sp, #80]\n"
    "  ldp d8, d9, [sp, #96]\n  ldp d10, d11, [sp, #112]\n  ldp d12, d13, [sp, #128]\n  ldp d14, d15, [sp, #144]\n"
    "  add sp, sp, #160\n  ret\n"
    // The first switch to a new stack lands here: x19 = function.
    ".globl " FIBER_SYM(fiber_entry) "\n" FIBER_SYM(fiber_entry) ":\n"
    "  blr x19\n  brk #0\n");
constexpr int kSaved = 20, kFunction = 0,
              kReturn = 11;  // the words above, the places of x19 and x30
#elif defined(__x86_64__)
asm(".text\n.p2align 4\n.globl " FIBER_SYM(fiber_switch) "\n" FIBER_SYM(fiber_switch) ":\n"
    "  pushq %rbp\n  pushq %rbx\n  pushq %r12\n  pushq %r13\n  pushq %r14\n  pushq %r15\n"
    "  movq %rsp, (%rdi)\n  movq %rsi, %rsp\n"
    "  popq %r15\n  popq %r14\n  popq %r13\n  popq %r12\n  popq %rbx\n  popq %rbp\n  retq\n"
    // The first switch to a new stack lands here: rbx = function.
    ".globl " FIBER_SYM(fiber_entry) "\n" FIBER_SYM(fiber_entry) ":\n"
    "  callq *%rbx\n  ud2\n");
constexpr int
    kSaved = 7,
    kFunction = 4,
    kReturn = 6;  // the words above, the places of rbx and the return address
#else
#error "fiber_switch is not written for this system"
#endif

void Fiber::start(void (*run)()) {
  if (!stack_) stack_.reset(new uint8_t[kStack]);
  auto* end = reinterpret_cast<uint64_t*>(
      reinterpret_cast<uintptr_t>(stack_.get() + kStack) & ~uintptr_t(15));
  uint64_t* saved = end - kSaved;
  std::fill(saved, end, 0);
  saved[kFunction] = reinterpret_cast<uint64_t>(run);
  saved[kReturn] = reinterpret_cast<uint64_t>(&fiber_entry);
  context_ = saved;
}

void Fiber::switch_to(Fiber& from, Fiber& to) {
  fiber_switch(&from.context_, to.context_);
}

void jump_to(jmp_buf saved) { _longjmp(saved, 1); }

#endif
