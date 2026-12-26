// Switching between native stacks. The one part of the runtime written for each
// processor.
#pragma once

// Saves what a call must preserve on the current stack, stores its top in
// *from_sp and goes on from the stack `to_sp`.
extern "C" void fiber_switch(void** from_sp, void* to_sp);

// Prepares the stack that ends at `stack_end`: the first switch to the returned
// pointer calls `run`, which must not return.
void* fiber_start(void* stack_end, void (*run)());
