/* Calls between recompiled functions that the recompiler could not bind
 * statically. */
#pragma once

#include <setjmp.h>
#include <stddef.h>
#include <string.h>

#include "ppc_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*PPCFunc)(PPC_NOESCAPE PPCState* s);

typedef struct PPCFuncEntry {
  uint32_t addr;
  PPCFunc fn;
} PPCFuncEntry;

/* A function of code that the game loads while it runs: valid while memory
 * holds the same instructions. */
typedef struct PPCLoadedFunction {
  uint32_t addr, size;
  uint64_t hash; /* ppc_code_hash of its instructions */
  PPCFunc fn;
} PPCLoadedFunction;
extern const PPCLoadedFunction ppc_gen_loaded[];
extern const size_t ppc_gen_loaded_count;

/* The code of a relocatable module, translated once for wherever the game loads
 * it. Addresses are those it has at PPC_MODULE_BASE; `*moved` is what to add,
 * which its functions read. */
#define PPC_MODULE_BASE 0x81800000u
typedef struct PPCModuleCode {
  uint32_t id; /* the module's */
  uint32_t addr, size;
  uint64_t hash;          /* of its instructions, without the bits below */
  const uint32_t* moving; /* by address: PPCMoving + distance from `addr` */
  uint32_t moving_count;
  const PPCFuncEntry* functions;
  uint32_t function_count;
  uint32_t* moved;
} PPCModuleCode;
/* The bits of an instruction that depend on where modules are: all, an
 * immediate or a branch's distance. */
enum PPCMoving { PPC_MOVING_ALL, PPC_MOVING_HALF, PPC_MOVING_BRANCH };
static inline uint32_t ppc_moving_mask(uint32_t moving) {
  return (moving & 3) == PPC_MOVING_ALL    ? 0xFFFFFFFFu
         : (moving & 3) == PPC_MOVING_HALF ? 0xFFFFu
                                           : 0x03FFFFFCu;
}
extern const PPCModuleCode ppc_gen_modules[];
extern const size_t ppc_gen_module_count;

/* The immediate that the game's linker gave to the instruction at `code`. */
static inline uint32_t ppc_linked_half(const uint8_t* code) {
  uint16_t v;
  memcpy(&v, code + 2, 2);
  return __builtin_bswap16(v);
}
/* Where it made the branch at `code` go, from the branch. */
static inline uint32_t ppc_linked_distance(const uint8_t* code) {
  uint32_t v;
  memcpy(&v, code, 4);
  return (uint32_t)((int32_t)((__builtin_bswap32(v) & 0x03FFFFFCu) << 6) >> 6);
}

static inline uint64_t ppc_code_hash(const uint8_t* code, size_t size) {
  uint64_t h = 0xCBF29CE484222325u; /* FNV-1a, by words */
  for (size_t i = 0; i + 4 <= size; i += 4) {
    uint32_t w;
    memcpy(&w, code + i, 4);
    h = (h ^ w) * 0x100000001B3u;
  }
  return h;
}

/* `end`: where the memory ends to which the game may load more functions, that
 * ppc_set_function adds and removes; or 0. */
void ppc_register_functions(const PPCFuncEntry* list, size_t count,
                            uint32_t end);
void ppc_set_function(uint32_t addr, PPCFunc fn);
PPCFunc ppc_lookup(uint32_t addr);
/* The functions that save where a thread is and continue one from there: the
 * OS's, and setjmp and longjmp, on which some games build threads of their own.
 * 0 when absent. */
typedef struct PPCContextFunctions {
  uint32_t save_context, load_context, save_jump, load_jump;
} PPCContextFunctions;
extern const PPCContextFunctions ppc_gen_contexts;
/* Fills ppc_call_table from the registered functions, without those of
 * `contexts`. */
void ppc_enable_direct_calls(const PPCContextFunctions* contexts);

/* Provided by the runtime. */

/* Runs the guest code at `target` until it returns to `return_pc`: natively
 * when `target` is a recompiled function, otherwise in the interpreter (e.g.
 * exception vectors the OS copies to low memory at run time). */
void ppc_call(PPC_NOESCAPE PPCState* s, uint32_t target, uint32_t return_pc);

/* The same for bctrl and blrl: most reach a recompiled function (all but the
 * two context switches are in the table). */
typedef struct PPCCallTable {
  const PPCFunc* functions; /* by (address - base) / 4 */
  uint32_t base, count;
} PPCCallTable;
extern PPCCallTable ppc_call_table;

static inline void ppc_call_indirect(PPCState* s, uint32_t target,
                                     uint32_t return_pc) {
  const uint32_t i = (target - ppc_call_table.base) >> 2;
  const PPCFunc fn = i < ppc_call_table.count ? ppc_call_table.functions[i] : 0;
  if (__builtin_expect(fn != 0, 1))
    fn(s);
  else
    ppc_call(s, target, return_pc);
}

// A loop that waits for an interrupt; idle when it does nothing else.
typedef struct {
  uint32_t head;
  int wait;
} PPCWaitLoop;

/* Whether the instruction is the head of a loop that waits for an interrupt:
   one that works until a variable changes, one without end (an idle thread) or
   a busy wait. */
enum { PPC_WAIT_NO, PPC_WAIT_WORKING, PPC_WAIT_ENDLESS, PPC_WAIT_IDLE };

/* Takes a pending interrupt before the instruction at `pc`. */
void ppc_safepoint(PPC_NOESCAPE PPCState* s, uint32_t pc, int wait);

/* Call to OSSaveContext or setjmp: the thread resumes here, at `resume_pc`,
 * when that context is loaded. */
jmp_buf* ppc_save_point(PPC_NOESCAPE PPCState* s, uint32_t resume_pc);

/* Call to `function`, OSLoadContext or longjmp: continues the thread whose
 * context r3 points to. */
void ppc_load_context(PPC_NOESCAPE PPCState* s, uint32_t function)
    __attribute__((noreturn));

#ifdef __cplusplus
}
#endif
