#include "settings.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>

std::string Settings::directory() {
#if defined(_WIN32)
  const char *base = std::getenv("APPDATA"), *below = "";
#elif defined(__APPLE__)
  const char *base = std::getenv("HOME"),
             *below = "/Library/Application Support";
#else
  const char *base = std::getenv("XDG_DATA_HOME"), *below = "";
  if (!base) base = std::getenv("HOME"), below = "/.local/share";
#endif
  return std::string(base ? base : ".") + below + "/ppcrecomp";
}

std::string Settings::default_path() { return directory() + "/settings.ini"; }

void Settings::load(const std::string& path) {
  std::ifstream in(path);
  for (std::string line; std::getline(in, line);) {
    const size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
    if (key == "scale") scale = std::strtof(value.c_str(), nullptr);
    if (key == "fullscreen") fullscreen = value == "1";
    if (key == "keep_aspect") keep_aspect = value == "1";
    if (key == "widescreen" && value != "auto") widescreen = value == "1";
    if (key == "modern_camera") modern_camera = value == "1";
    if (key == "disc") disc = value;
    if (key == "glyphs")
      glyphs = value == "playstation" ? Glyphs::kPlayStation
               : value == "original"  ? Glyphs::kOriginal
                                      : Glyphs::kAuto;
  }
}

void Settings::save(const std::string& path) const {
  std::filesystem::create_directories(
      std::filesystem::path(path).parent_path());
  std::ofstream out(path);
  out << "scale=" << scale << "\n"
      << "fullscreen=" << (fullscreen ? 1 : 0) << "\n"
      << "keep_aspect=" << (keep_aspect ? 1 : 0) << "\n"
      << "widescreen="
      << (!widescreen   ? "auto"
          : *widescreen ? "1"
                        : "0")
      << "\n"
      << "modern_camera=" << (modern_camera ? 1 : 0) << "\n"
      << "glyphs="
      << (glyphs == Glyphs::kPlayStation ? "playstation"
          : glyphs == Glyphs::kOriginal  ? "original"
                                         : "auto")
      << "\n";
  if (!disc.empty()) out << "disc=" << disc << "\n";
}
