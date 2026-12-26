// The translated game that the engine plays: linked with it, or loaded from a
// library that mako-cc wrote.
#pragma once

#include <string>

#include "ppc_game.h"

extern const PPCGame* game;

// Whether `path` holds a game's code, which `game` then is.
bool load_game(const std::string& path);
