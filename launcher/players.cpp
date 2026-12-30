#include "players.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

#include "text.h"

namespace fs = std::filesystem;

constexpr size_t kPorts = 4;

// Replaces the list `key` of a JSON text, or adds it.
static void set_list(std::string& text, const std::string& key, const std::string& list) {
  const size_t name = text.find("\"" + key + "\": [");
  if (name == std::string::npos) {
    text.insert(text.find('{') + 1, "\n  \"" + key + "\": " + list + ",");
    return;
  }
  const size_t start = text.find('[', name);
  size_t end = start;
  for (int depth = 0; end < text.size(); ++end) {
    if (text[end] == '[') ++depth;
    if (text[end] == ']' && --depth == 0) break;
  }
  text.replace(start, end + 1 - start, list);
}

// Keys at the same place on QWERTY and AZERTY keyboards; the page tells them to the player (kKeys in app.js), and a Mac's window gives
// them to the game (shell_mac.mm). `scale`: the direction of a stick.
struct Key {
  const char *control, *key;
  int scale = 1;
};
static const Key kKeys[] = {
    {"a", "space"},
    {"b", "s"},
    {"x", "d"},
    {"y", "f"},
    {"z", "t"},
    {"start", "return"},
    {"l", "e"},
    {"trigger_l", "e"},
    {"r", "r"},
    {"trigger_r", "r"},
    {"left_y", "up"},
    {"left_y", "down", -1},
    {"left_x", "left", -1},
    {"left_x", "right"},
    {"right_y", "i"},
    {"right_y", "k", -1},
    {"right_x", "j", -1},
    {"right_x", "l"},
    {"up", "1"},
    {"down", "2"},
    {"left", "3"},
    {"right", "4"},
};

static std::string key_bindings() {
  std::map<std::string, std::string> controls;
  for (const Key& k : kKeys) {
    std::string& keys = controls[k.control];
    keys += (keys.empty() ? "" : ", ") + ("{\"type\": \"key\", \"key\": " + json(k.key)) + ", \"scale\": " + std::to_string(k.scale) + "}";
  }
  std::string all;
  for (const auto& [control, keys] : controls) all += (all.empty() ? "" : ", ") + json("aurora.pad." + control) + ": [" + keys + "]";
  return all;
}

void set_native_players(const fs::path& file, const std::vector<Player>& players, bool keyboard) {
  std::string ports = "[", letters;
  for (size_t i = 0; i < kPorts; ++i) {
    ports += i ? ",\n    " : "\n    ";
    if (i < players.size()) {
      const Player& p = players[i];
      const std::string identity = "\"guid\": " + json(p.guid) + ", \"serial\": " + json(p.serial) + ", \"name\": " + json(p.name) +
                                   ", \"vid\": " + std::to_string(p.vendor) + ", \"pid\": " + std::to_string(p.product);
      ports += "{\"state\": \"controller\", " + identity + "}";
      if (!p.letters) continue;
      letters += (letters.empty() ? "\n    " : ",\n    ") + ("{\"identity\": {" + identity) + "}, \"bindings\": {";
      for (const auto& [button, place] : {std::pair{"a", "east"}, {"b", "south"}, {"x", "north"}, {"y", "west"}})
        letters += std::string(*button == 'a' ? "" : ", ") + "\"aurora.pad." + button +
                   "\": {\"type\": \"gamepad_button\", \"button\": \"" + place + "\"}";
      letters += "}}";
    } else {
      ports += "{\"state\": \"auto\"}";
    }
  }
  ports += "\n  ]";
  std::string text = read_file(file);
  if (text.empty()) text = "{\n  \"$version\": 1\n}\n";
  set_list(text, "ports", ports);
  if (!players.empty()) set_list(text, "controllers", letters.empty() ? "[]" : "[" + letters + "\n  ]");
  set_list(text, "keyboard", "[{\"bindings\": {" + (keyboard ? key_bindings() : "") + "}}]");
  std::error_code error;
  fs::create_directories(file.parent_path(), error);
  std::ofstream(file, std::ios::binary) << text;
}
