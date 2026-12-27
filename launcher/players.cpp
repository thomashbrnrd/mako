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

void set_native_players(const fs::path& file, const std::vector<Player>& players) {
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
  std::error_code error;
  fs::create_directories(file.parent_path(), error);
  std::ofstream(file, std::ios::binary) << text;
}
