// Per game: values changed in its memory while it plays, for today's habits.
// Written again whenever the game loads the original; nothing is translated
// again.
#pragma once

#include <cstdint>
#include <cstring>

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
