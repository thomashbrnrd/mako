#pragma once

#include <optional>
#include <string>

// Player settings kept between sessions (key=value file next to the memory
// card). Speed is not kept: a game that starts sped up would be a surprise.
struct Settings {
  enum class Glyphs { kAuto, kPlayStation, kOriginal };

  float scale = 0;  // times the original resolution; 0 = the window's pixels
  bool fullscreen = false;
  bool keep_aspect = true;  // 4:3 (Wii: 16:9) with black bars, rather than
                            // stretched to the window
  // GameCube games in 16:9 (render.cpp, widen()); not set: those checked in it
  // (game_patches.hpp, plays_wide()).
  std::optional<bool> widescreen;
  bool modern_camera = true;  // see game_patches.hpp
  Glyphs glyphs = Glyphs::kAuto;
  std::string disc;  // the disc image chosen when launched without arguments

  // What is kept for the player: ~/Library/Application Support/ppcrecomp on a
  // Mac, %APPDATA%\ppcrecomp on Windows, ~/.local/share/ppcrecomp elsewhere.
  static std::string directory();
  static std::string default_path();
  void load(const std::string& path);
  void save(const std::string& path) const;
};
