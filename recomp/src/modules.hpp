// Relocatable modules (.rel): code that the game links where it loads it.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "disc.hpp"
#include "dol.hpp"

namespace ppc {

struct Module {
  uint32_t id = 0;
  uint32_t prolog = 0;  // the function the game starts it with, or 0
  std::vector<Section> sections;
  // By the address of an instruction: the bits that depend on where the game
  // loads this module or others. Not set for a branch to the module itself.
  std::map<uint32_t, uint32_t> moving;
};

// Links a module at `base`, with its zeroed data at `bss`. `moves`: the game
// will place it, and the modules it refers to, elsewhere.
bool link_module(std::vector<uint8_t> file, uint32_t base, uint32_t bss,
                 bool moves, Module* out);

// The modules of the disc, each linked at PPC_MODULE_BASE as if it was alone,
// but for those at a path in `linked`.
std::vector<Module> read_modules(const Disc& disc,
                                 const std::vector<std::string>& linked);

}  // namespace ppc
