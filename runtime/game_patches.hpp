// Per game: values changed in its memory while it plays, for today's habits.
// Written again whenever the game loads the original; nothing is translated
// again.
#pragma once

#include <cstdint>
#include <cstring>

// GameCube games checked in 16:9 (edges in motion, menus, speed): they open in
// it unless the player chose otherwise. The others stay in 4:3.
inline bool plays_wide(const uint8_t* ram) {
  constexpr const char* kChecked[] = {"GM4P01", "GXXP01", "GZLP01"};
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
// Half the view angle in these games' culling becomes two thirds of it, which
// always widens it by a third or more, as 16:9 does.
inline void patch_culling(uint8_t* ram) {
  constexpr struct {
    const char* game;
    uint32_t at;  // a constant that only the culling reads
    uint8_t original[4], wider[4];
  } kAngles[] = {
      {"GZLP01", 0x403614, {0x3F, 0, 0, 0}, {0x3F, 0x2A, 0xAA, 0xAB}},
      {"GM4P01", 0x3D645C, {0x3F, 0, 0, 0}, {0x3F, 0x2A, 0xAA, 0xAB}},
      // Sunshine's is also in radians: pi / 360.
      {"GMSP01", 0x40C900, {0x3C, 0x0E, 0xFA, 0x36}, {0x3C, 0x3E, 0xA2, 0xF3}},
  };
  for (const auto& a : kAngles)
    if (!std::memcmp(ram, a.game, 6) && !std::memcmp(ram + a.at, a.original, 4))
      std::memcpy(ram + a.at, a.wider, 4);
}
