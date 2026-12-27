/* A game's code compiled apart from the engine, by mako-cc: a library that
 * shares no name with it. The engine finds `mako_game` there, and fills its
 * table of functions. */
#pragma once

#include "ppc_runtime.h"

/* What the game's code calls, by place in the table; its stubs, in
 * compiler/files/game.c, jump there. */
#define PPC_ENGINE_FUNCTIONS(X) \
  X(0, ppc_call)                \
  X(1, ppc_safepoint)           \
  X(2, ppc_save_point)          \
  X(3, ppc_load_context)        \
  X(4, ppc_read_slow)           \
  X(5, ppc_write_slow8)         \
  X(6, ppc_write_slow16)        \
  X(7, ppc_write_slow32)        \
  X(8, ppc_psq_load_slow)       \
  X(9, ppc_psq_store_slow)      \
  X(10, ppc_single_to_double)   \
  X(11, ppc_double_to_single)   \
  X(12, _setjmp)                \
  X(13, memcpy)                 \
  X(14, memmove)                \
  X(15, memset)                 \
  PPC_ENGINE_STACK(X)
/* Windows: called on entering a function with more than a page of locals. */
#ifdef _WIN32
#define PPC_ENGINE_STACK(X) X(16, __chkstk)
#else
#define PPC_ENGINE_STACK(X)
#endif
#define PPC_ENGINE_FUNCTION_COUNT 17

typedef struct PPCGame {
  const PPCFuncEntry* functions;
  size_t function_count;
  const PPCWaitLoop* wait_loops;
  size_t wait_loop_count;
  const PPCLoadedFunction* loaded;
  size_t loaded_count;
  const PPCModuleCode* modules;
  size_t module_count;
  const PPCContextFunctions* contexts;
  uint32_t entry;
  void** engine;            /* null when linked with the engine */
  PPCCallTable* call_table; /* the same */
} PPCGame;

#ifdef __cplusplus
extern "C" {
#endif
extern const PPCFuncEntry ppc_gen_functions[];
extern const size_t ppc_gen_function_count;
extern const PPCWaitLoop ppc_gen_wait_loops[];
extern const size_t ppc_gen_wait_loop_count;
extern const uint32_t ppc_gen_entry;
#ifdef __cplusplus
}
#endif
