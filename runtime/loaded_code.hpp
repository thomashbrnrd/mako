// Code a game loads while it runs (overlays, modules placed anywhere): the
// console must be told of it, by invalidating the instruction cache where it
// was written. Functions translated from an earlier session are used when
// memory holds exactly the instructions they were translated from. Unknown code
// is interpreted, unless it is one of the disc's relocatable modules,
// translated for any address (PPCModuleCode), and kept in a directory from
// which the recompiler translates it next time (ppcrecomp emit … --loaded DIR).
#pragma once

#include <cstdint>
#include <string>

#include "ppc_state.h"

// `directory`: where unknown code is kept; empty: nowhere.
void start_loaded_code(const std::string& directory);

// Where the memory ends that may hold such code; 0 for a game without any.
uint32_t loaded_code_end();

// PPCHost::icache_invalidate: the 32 bytes at `line` hold new code.
void code_invalidated(PPCState* s, uint32_t line);

// The interpreter runs the code at `pc`.
void code_interpreted(PPCState* s, uint32_t pc);
