#include "game.hpp"

#include <setjmp.h>

#include <cstring>

#include "ppc_sem.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#ifdef PPC_LINKED_GAME
static const PPCGame linked = {ppc_gen_functions,
                               ppc_gen_function_count,
                               ppc_gen_wait_loops,
                               ppc_gen_wait_loop_count,
                               ppc_gen_loaded,
                               ppc_gen_loaded_count,
                               ppc_gen_modules,
                               ppc_gen_module_count,
                               &ppc_gen_contexts,
                               ppc_gen_entry,
                               nullptr,
                               nullptr};
const PPCGame* game = &linked;
#else
const PPCGame* game = nullptr;
#endif

// By their names in the object files: some are macros or built in.
#ifdef __APPLE__
#define ENGINE_FUNCTION(n, name) extern "C" void engine_##n() __asm("_" #name);
#else
#define ENGINE_FUNCTION(n, name) extern "C" void engine_##n() __asm(#name);
#endif
PPC_ENGINE_FUNCTIONS(ENGINE_FUNCTION)

bool load_game(const std::string& path) {
#ifdef _WIN32
  const HMODULE library = LoadLibraryA(path.c_str());
  void* const found =
      library ? (void*)GetProcAddress(library, "mako_game") : nullptr;
#else
  void* const library = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  void* const found = library ? dlsym(library, "mako_game") : nullptr;
#endif
  if (!found) return false;
  game = reinterpret_cast<const PPCGame* (*)()>(found)();
#define FILL(n, name) game->engine[n] = (void*)engine_##n;
  PPC_ENGINE_FUNCTIONS(FILL)
  return true;
}
