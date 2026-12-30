// Tells the games which controller is player 1, 2, 3 and 4.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct Player {
  std::string name, guid, serial;  // as SDL gives them, in the games too
  uint16_t vendor, product;
  int twin;      // how many controllers of the same name were plugged in before
  bool letters;  // A on the right and B at the bottom, as Nintendo has them
};

// In the file our games read their ports from. Without players, each controller takes the next free port. `keyboard`: it plays too, as
// player 1.
void set_native_players(const std::filesystem::path& file, const std::vector<Player>& players, bool keyboard = false);
