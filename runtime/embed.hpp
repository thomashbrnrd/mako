#pragma once

#include <cstdint>

// A game started by the launcher, in its own process: it runs on a thread of
// its own and draws in a layer of the launcher's window. The launcher loads the
// game as a library, a fresh copy each time, and only knows the mako_
// functions.
struct LauncherSurface {
  void* layer;
  uint32_t width, height;
  float scale;
};
const LauncherSurface*
launcher_surface();  // none: started alone, in a window of its own

// To call after each frame: waits while the HOME menu is open. False once the
// player quits.
bool launcher_goes_on();

extern void (*leave)(
    int);  // ends the game: the process, or only its thread in the launcher
void forget_game();  // frees its memory, which the launcher would keep
