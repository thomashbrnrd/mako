/* Compiled with each game's code: what its library shows the engine, and the
 * way to the engine's functions. */
#include "ppc_game.h"

#ifdef __APPLE__
#define NAME(name) "_" #name
#define HIDDEN(name) ".private_extern " NAME(name) "\n"
#define PAGE(name) "_" #name "@PAGE"
#define OFFSET(name) "_" #name "@PAGEOFF"
#elif defined(__ELF__)
#define NAME(name) #name
#define HIDDEN(name) ".globl " #name "\n.hidden " #name "\n"
#define PAGE(name) #name
#define OFFSET(name) ":lo12:" #name
#else
#define NAME(name) #name
#define HIDDEN(name) ".globl " #name "\n"
#endif

__attribute__((
    used, visibility("hidden"))) void* mako_engine[PPC_ENGINE_FUNCTION_COUNT];

#ifdef __aarch64__
#define STUB(n, name) \
  __asm__(".text\n.p2align 2\n" HIDDEN(name) NAME(name) ":\n" \
          "adrp x16, " PAGE(mako_engine) "\n"             \
          "add x16, x16, " OFFSET(mako_engine) "\n"       \
          "ldr x16, [x16, #8*" #n "]\nbr x16\n");
#else
#define STUB(n, name)                  \
  __asm__(".text\n" HIDDEN(name) NAME( \
      name) ":\n"                      \
            "jmpq *" NAME(mako_engine) "+8*" #n "(%rip)\n");
#endif
PPC_ENGINE_FUNCTIONS(STUB)

PPCCallTable ppc_call_table;

#ifdef _WIN32
int _fltused; /* the linker wants it where there are floating-point numbers */
#define SHOWN __declspec(dllexport)
#else
#define SHOWN __attribute__((visibility("default")))
#endif

SHOWN const PPCGame* mako_game(void) {
  static PPCGame game;
  game.functions = ppc_gen_functions;
  game.function_count = ppc_gen_function_count;
  game.wait_loops = ppc_gen_wait_loops;
  game.wait_loop_count = ppc_gen_wait_loop_count;
  game.loaded = ppc_gen_loaded;
  game.loaded_count = ppc_gen_loaded_count;
  game.modules = ppc_gen_modules;
  game.module_count = ppc_gen_module_count;
  game.contexts = &ppc_gen_contexts;
  game.entry = ppc_gen_entry;
  game.engine = mako_engine;
  game.call_table = &ppc_call_table;
  return &game;
}
