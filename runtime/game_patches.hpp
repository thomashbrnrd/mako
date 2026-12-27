// Per game: values changed in its memory while it plays, for today's habits.
// Written again whenever the game loads the original; nothing is translated
// again.
#pragma once

#include <cstdint>
#include <cstring>

// GameCube games checked in 16:9 (edges in motion, menus, speed): they open in
// it unless the player chose otherwise. The others stay in 4:3.
inline bool plays_wide(const uint8_t* ram) {
  constexpr const char* kChecked[] = {"GZLP01"};
  for (const char* id : kChecked)
    if (!std::memcmp(ram, id, 6)) return true;
  return false;
}

// The right stick turns the view the way it points.
inline void patch_camera(uint8_t* ram) {
  // The Wind Waker (Europe): degrees per picture of its free cameras ("MM.."),
  // sideways only. Its baton reads the same stick elsewhere.
  constexpr uint32_t kSpeeds[] = {0x35CB8C, 0x35CC10, 0x35CC94, 0x35CD18,
                                  0x35D0B4, 0x35D138, 0x35D1BC, 0x35D240,
                                  0x35D2C4, 0x35D660};
  if (std::memcmp(ram, "GZLP01", 6)) return;
  for (const uint32_t at : kSpeeds) {
    const uint8_t* style = ram + at - 0x68;  // its name, then its kind
    if (!std::memcmp(style, "MM", 2) && style[7] == 0xA) ram[at] |= 0x80;
  }
}

// Widescreen: what the added sides show is no longer skipped as out of view.
inline void patch_culling(uint8_t* ram) {
  // The Wind Waker (Europe): the share of the view angle its culling keeps on
  // each side, 1/2; 2/3 always widens it by a third or more, as 16:9 does.
  constexpr uint32_t kHalf = 0x403614;
  constexpr uint8_t kOriginal[] = {0x3F, 0, 0, 0};
  constexpr uint8_t kWider[] = {0x3F, 0x2A, 0xAA, 0xAB};
  if (std::memcmp(ram, "GZLP01", 6)) return;
  if (!std::memcmp(ram + kHalf, kOriginal, 4))
    std::memcpy(ram + kHalf, kWider, 4);
}
