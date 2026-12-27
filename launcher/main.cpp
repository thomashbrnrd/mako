// The launcher's side of the page in web/: discs, pictures, controllers, and the games' processes.
// The page sends "word argument", and gets objects through receive().
#include <SDL3/SDL.h>
#include <curl/curl.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <thread>

#include "disc.h"
#include "players.h"
#include "saves.h"
#include "shell.hpp"
#include "text.h"
#include "web.h"

namespace fs = std::filesystem;

static fs::path data, resources;
static std::string version;

// ---- Messages to the page

static void send(const std::string& fields) { shell::script("receive({" + fields + "})"); }

// ---- Settings: one "key value" per line

static std::map<std::string, std::string> settings;
static std::vector<std::string> folders;

static void load_settings() {
  std::ifstream file(data / "settings.txt");
  for (std::string key, value; file >> key && std::getline(file >> std::ws, value);)
    if (key == "folder")
      folders.push_back(value);
    else
      settings[key] = value;
  if (folders.empty()) folders.push_back(std::string(SDL_GetUserFolder(SDL_FOLDER_HOME)) + "roms");
}

static void save_settings() {
  std::ofstream file(data / "settings.txt");
  for (const auto& f : folders) file << "folder " << f << '\n';
  for (const auto& [key, value] : settings) file << key << ' ' << value << '\n';
}

static void send_settings() {
  std::string list, home = SDL_GetUserFolder(SDL_FOLDER_HOME);
  for (const auto& f : folders) list += (list.empty() ? "" : ", ") + (f.starts_with(home) ? "~/" + f.substr(home.size()) : f);
  std::string fields = "version:" + json(version) + ",folders:" + json(list);
  for (const auto& [key, value] : settings) fields += "," + json(key) + ":" + json(value);
  send("settings:{" + fields + "}");
}

// ---- Pictures, kept in Art/

static fs::path art(const std::string& name) { return data / "Art" / name; }

static bool download_png(const std::string& address, const fs::path& to) {
  const std::string body = fetch(address);
  if (body.size() <= 24 || !body.starts_with("\x89PNG")) return false;
  std::error_code error;
  fs::create_directories(to.parent_path(), error);
  return bool(std::ofstream(to, std::ios::binary) << body);
}

// A cover is the whole sleeve, unfolded: back, spine, front. The logo goes over a part of the front, so the printed title
// must stay out of it: of all heights, the one with the least writing, or near the middle. Returned as CSS counts it.
static double choose_part(const fs::path& cover, const std::vector<shell::Box>& writing) {
  const std::string png = read_file(cover);
  const auto size = [&](int at) { return double(uint8_t(png[at + 2]) << 8 | uint8_t(png[at + 3])); };
  const double part = 0.42 * size(16) / 1.6 / size(20);
  double best = 0.47, least = 1e9;
  for (double top = 0.1; top < 0.57; top += 0.02) {
    double cost = std::abs(top - 0.47) * 0.02;
    for (const auto& b : writing) cost += b.width * std::max(0.0, std::min(top + part, b.y + b.height) - std::max(top, b.y));
    if (cost < least) least = cost, best = top;
  }
  return 100 * best / (1 - part);
}

// The middle of a new cover shows at once, then its best part: the first time, the system can take minutes to read one.
static std::string part_of_cover(const std::string& id) {
  const std::string part = read_file(art(id + "-cover.txt"));
  const fs::path cover = art(id + "-cover.png");
  if (!part.empty() || !fs::exists(cover)) return part;
  static std::set<std::string> read;
  if (read.insert(id).second)
    std::thread([=] {
      const std::string best = std::to_string(choose_part(cover, shell::writing(cover, {0.555, 0, 0.42, 1})));
      std::ofstream(art(id + "-cover.txt")) << best;
      shell::on_main([=] {
        read.erase(id);
        send("framed:" + json(id) + ",part:" + best);
      });
    }).detach();
  return std::to_string(choose_part(cover, {}));
}

static void save_picture(const std::string& name, const std::string& address) {
  std::thread([=] {
    const bool done = download_png(address, art(name));
    shell::on_main([=] {
      const bool cover = done && name.ends_with("-cover.png");
      send("saved:" + json(name) + ",result:" + (cover ? part_of_cover(name.substr(0, 6)) : done ? "true" : "false"));
    });
  }).detach();
}

// ---- Games

struct Game {
  DiscInfo info;
  fs::path disc;
  bool native_readable;
};
static std::map<std::string, Game> games;

static std::map<std::string, Game> scan(const std::vector<std::string>& folders) {
  std::map<std::string, Game> found;
  std::error_code error;
  for (const auto& folder : folders)
    for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, error), end; it != end;
         it.increment(error)) {
      const fs::path path = it->path();
      if (path.filename().string().starts_with('.')) {
        it.disable_recursion_pending();
        continue;
      }
      std::string kind = path.extension().string();
      for (char& c : kind) c = char(std::tolower(c));
      if (kind != ".iso" && kind != ".gcm" && kind != ".rvz" && kind != ".wbfs") continue;
      auto info = read_disc_info(path.string());
      if (!info) continue;
      const bool readable = info->native_readable;
      if (!readable)  // the image kept for the native build, if any, tells more
        if (auto other = read_disc_info((data / "Native" / info->id / "disc").string())) info = other;
      const auto known = found.find(info->id);
      if (known == found.end() || (readable && !known->second.native_readable)) found[info->id] = {*info, path, readable};
    }
  return found;
}

static std::string base64(const std::vector<uint32_t>& pixels) {
  static const char* digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  const auto* p = reinterpret_cast<const uint8_t*>(pixels.data());
  std::string out;
  for (size_t i = 0; i + 2 < pixels.size() * 4; i += 3) {  // 96 x 32 pixels: a multiple of 3 bytes
    const uint32_t v = p[i] << 16 | p[i + 1] << 8 | p[i + 2];
    for (int shift = 18; shift >= 0; shift -= 6) out += digits[v >> shift & 63];
  }
  return out;
}

// Builds are found in Native/<ID>: "game.dylib", for the launcher to load, or "game", a program; and possibly "disc", an image it can
// read (register_native.py).
static fs::path native_game(const std::string& id) {
  const fs::path native = data / "Native" / id;
  return native / (fs::exists(native / "game.dylib") ? "game.dylib" : "game");
}

// What installs games, and the engine that plays them all: made by installer.sh, downloaded for the first game installed.
static fs::path installer(const char* file) { return data / "Installer" / file; }

// Downloaded by this version of Mako. Made by hand, to try them, they are kept.
static bool installer_is_current() {
  const std::string by = read_file(installer("mako"));
  return fs::exists(installer("version")) && (by.empty() || by == version);
}

// The code of a game that Mako installed, for this very engine.
static fs::path installed_game(const std::string& id) {
  std::string version = read_file(installer("version"));
  while (!version.empty() && std::isspace(uint8_t(version.back()))) version.pop_back();
  return data / "Installed" / (id + "-" + version + ".dylib");
}

static bool is_installed(const std::string& id, const Game& game) { return game.native_readable && fs::exists(installed_game(id)); }

static bool is_built(const std::string& id, const Game& game) {
  return fs::exists(native_game(id)) && (fs::exists(data / "Native" / id / "disc") || game.native_readable);
}

static bool is_native(const std::string& id, const Game& game) { return is_built(id, game) || is_installed(id, game); }

static std::vector<std::string> not_installed;  // it failed: Dolphin runs them, until Mako is opened again

static bool can_install(const std::string& id, const Game& game) {
  return !is_native(id, game) && std::ranges::find(not_installed, id) == not_installed.end() && game.native_readable &&
         std::string_view(INSTALLABLE).find(id) != std::string_view::npos;
}

// The one the player showed, or the one the system finds.
static std::string dolphin() {
  const auto chosen = settings.find("dolphin");
  return chosen != settings.end() && fs::exists(chosen->second) ? chosen->second : shell::dolphin();
}

static Saves saves() {
  return {shell::dolphin_data(dolphin()), data.parent_path().parent_path() / "ppcrecomp", data / "Old Saves", data / "Same Saves"};
}

static void send_games() {
  std::string list;
  for (const auto& [id, game] : games) {
    const std::string part = part_of_cover(id);
    list += "{id:" + json(id) + ",title:" + json(game.info.title) + ",header:" + json(game.info.header) +
            ",file:" + json(game.disc.stem().string()) + ",wii:" + (game.info.wii ? "true" : "false") +
            ",native:" + (is_native(id, game) ? "true" : "false") + ",installable:" + (can_install(id, game) ? "true" : "false") +
            ",banner:" + json(base64(game.info.banner)) + ",cover:" + (part.empty() ? "null" : part) +
            ",logo:" + (fs::exists(art(id + "-logo.png")) ? "true" : "false") + "},";
  }
  send("games:[" + list + "]");
}

static bool share_save(const std::string& id, Saves::Side keep = Saves::Side::None);
// When this launcher takes over from another: after an update, or a game that crashed or no longer answered.
static bool took_over, crashed;
static std::string last_game;

static void renew_installed();

static void reload(bool folder_added = false) {
  std::thread([folders = folders, folder_added] {
    auto found = scan(folders);
    shell::on_main([found = std::move(found), folder_added] {
      games = found;
      send_games();
      renew_installed();
      if (!last_game.empty()) share_save(last_game);
      if (crashed) send("stopped:" + json(last_game));
      last_game.clear(), crashed = false;
      if (folder_added && games.empty()) send("problem:'No games found there. Mako reads .iso, .gcm, .rvz and .wbfs files.'");
    });
  }).detach();
}

static void add_folder() {
  SDL_ShowOpenFolderDialog(
      [](void*, const char* const* chosen, int) {
        if (!chosen || !*chosen) return;
        shell::on_main([folder = std::string(*chosen)] {
          if (std::find(folders.begin(), folders.end(), folder) == folders.end()) folders.push_back(folder);
          save_settings();
          send_settings();
          reload(true);
        });
      },
      nullptr, nullptr, nullptr, false);
}

static std::shared_ptr<std::atomic<bool>> wanted;  // false once the player cancels

static bool download(const std::string& address, const fs::path& file, const std::atomic<bool>& wanted, void (*tell)(int percent)) {
  int told = -1;
  const std::string body = fetch(address, [&](double done) {
    if (const int percent = int(100 * done); percent != told) shell::on_main([percent, tell] { tell(percent); }), told = percent;
    return wanted.load();
  });
  return !body.empty() && bool(std::ofstream(file, std::ios::binary) << body);
}

// Downloads a file, and hands it over.
static bool install(const std::string& address, const fs::path& file, const std::atomic<bool>& wanted, bool (*place)(const fs::path&)) {
  const bool placed = download(address, file, wanted, [](int percent) { send("installing:" + std::to_string(percent)); }) && place(file);
  std::error_code error;
  fs::remove(file, error);
  return placed;
}

// The official Dolphin, from its own site: the address its own updater reads names the latest version.
static void install_dolphin(const std::atomic<bool>& wanted) {
  static const std::string site = "https://dl.dolphin-emu.org/", kind = shell::dolphin_archive();
  const std::string latest = fetch("https://dolphin-emu.org/update/latest/beta/");
  const size_t end = latest.find(kind + '"'), start = latest.rfind('"', end);
  if (end == std::string::npos || start == std::string::npos) return;
  const std::string address = latest.substr(start + 1, end - start - 1) + kind;
  if (address.starts_with(site)) install(address, data / ("Dolphin" + kind), wanted, shell::place_dolphin);
}

static void start_install() {
  wanted = std::make_shared<std::atomic<bool>>(true);
  std::thread([wanted = wanted] {
    install_dolphin(*wanted);
    shell::on_main([wanted] {
      if (*wanted) send(dolphin().empty() ? "installed:false" : "installed:true");
    });
  }).detach();
}

// ---- Mako's own updates, when the player asks for them

static const std::string kReleases = "https://github.com/thomashbrnrd/mako/releases";

// 0.7.0 comes after 0.6.1, and after 0.7.0-dev.
static bool is_after(const std::string& one, const std::string& other) {
  const auto parts = [](const std::string& s) {
    std::array<int, 4> n = {0, 0, 0, s.find('-') == std::string::npos};
    std::sscanf(s.c_str(), "%d.%d.%d", &n[0], &n[1], &n[2]);
    return n;
  };
  return parts(one) > parts(other);
}

static void look_for_update() {
  std::thread([] {
    const std::string list = fetch(kReleases + ".atom"), before = "/releases/tag/v";  // the latest comes first
    const size_t at = list.find(before);
    if (at == std::string::npos) return;
    const size_t start = at + before.size();
    const std::string latest = list.substr(start, list.find('"', start) - start);
    if (is_after(latest, version)) shell::on_main([latest] { send("update:" + json(latest)); });
  }).detach();
}

static void drop_install();

static void start_update() {
  wanted = std::make_shared<std::atomic<bool>>(true);
  std::thread([wanted = wanted] {
    const std::string file = shell::update_archive();
    const bool done = install(kReleases + "/latest/download/" + file, data / file, *wanted, shell::place_update);
    shell::on_main([wanted, done] {
      if (done && *wanted) drop_install(), shell::start_again({"--after"});
      if (*wanted) send("updated:false");
    });
  }).detach();
}

#ifdef _WIN32  // where Dolphin is a folder that can be anywhere
static void find_dolphin() {
  static const SDL_DialogFileFilter kind = {"Dolphin", "exe"};
  SDL_ShowOpenFileDialog(
      [](void*, const char* const* chosen, int) {
        if (!chosen || !*chosen) return;
        shell::on_main([file = std::string(*chosen)] {
          settings["dolphin"] = file;
          save_settings();
          send("problem:'Dolphin is ready. Have fun!'");
        });
      },
      nullptr, nullptr, &kind, 1, nullptr, false);
}
#endif

// ---- Controllers, in the order of the players. The page reads them in the menu; behind a game it no longer can, so the way back
// is watched here.

static std::vector<SDL_Gamepad*> pads;
static int joined = -1;  // while the players choose their order: how many have pressed a button

static bool has_nintendo_letters(SDL_Gamepad* pad) {
  return SDL_GetGamepadButtonLabel(pad, SDL_GAMEPAD_BUTTON_SOUTH) == SDL_GAMEPAD_BUTTON_LABEL_B;
}

// What a controller asks of the menu. Read here and not in the page, so that buttons are the same as in the games.
static std::string held_on(SDL_Gamepad* pad) {
  const auto down = [&](SDL_GamepadButton button) { return SDL_GetGamepadButton(pad, button); };
  const bool letters = has_nintendo_letters(pad);
  if (down(letters ? SDL_GAMEPAD_BUTTON_EAST : SDL_GAMEPAD_BUTTON_SOUTH) || down(SDL_GAMEPAD_BUTTON_START)) return "confirm";
  if (down(letters ? SDL_GAMEPAD_BUTTON_SOUTH : SDL_GAMEPAD_BUTTON_EAST)) return "back";
  const float x =
      SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f + down(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - down(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
  const float y =
      SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f + down(SDL_GAMEPAD_BUTTON_DPAD_DOWN) - down(SDL_GAMEPAD_BUTTON_DPAD_UP);
  if (std::max(std::abs(x), std::abs(y)) < 0.55f) return "";
  if (std::abs(x) > std::abs(y)) return x > 0 ? "right" : "left";
  return y > 0 ? "down" : "up";
}

static void send_held() {
  static std::string sent;
  std::string held;
  for (SDL_Gamepad* pad : pads)
    if (held = held_on(pad); !held.empty()) break;
  if (held != sent) send("held:" + json(sent = held));
}

static void send_controllers() {
  std::string list;
  for (SDL_Gamepad* pad : pads) {
    int battery = -1;
    if (SDL_GetGamepadPowerInfo(pad, &battery) <= SDL_POWERSTATE_UNKNOWN) battery = -1;
    list += "{name:" + json(SDL_GetGamepadName(pad) ?: "Controller") + ",battery:" + std::to_string(battery) + "},";
  }
  send("controllers:[" + list + "],joined:" + std::to_string(joined));
}

// Each player presses a button in turn; the first one presses again to leave the others as they are.
static void join(int by) {
  if (by >= joined) {
    std::rotate(pads.begin() + joined, pads.begin() + by, pads.begin() + by + 1);
    ++joined;
  } else if (by == 0) {
    joined = -1;
  }
}

static void number_players() {
  if (joined >= std::min(4, int(pads.size()))) joined = -1;
  for (size_t i = 0; i < pads.size(); ++i) SDL_SetGamepadPlayerIndex(pads[i], int(i));  // the lights on the controller
  send_controllers();
}

static std::vector<Player> players() {
  std::vector<Player> list;
  for (SDL_Gamepad* pad : pads) {
    char guid[33];
    SDL_GUIDToString(SDL_GetGamepadGUIDForID(SDL_GetGamepadID(pad)), guid, sizeof guid);
    const std::string name = SDL_GetGamepadName(pad) ?: "";
    const auto before = std::count_if(pads.begin(), pads.end(), [&](SDL_Gamepad* other) {
      return SDL_GetGamepadID(other) < SDL_GetGamepadID(pad) && name == (SDL_GetGamepadName(other) ?: "");
    });
    list.push_back({name, guid, SDL_GetGamepadSerial(pad) ?: "", SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad), int(before),
                    has_nintendo_letters(pad)});
  }
  return list;
}

// ---- The game that runs: its native build when there is one, Dolphin otherwise.

static SDL_Process* process;
static uint64_t stop_asked, freeze_at;  // 0: not asked
static bool windowed;                   // whatever the settings say
static bool paused, resuming;
static bool curtain;
static std::string playing;      // the game's ID
static uint64_t started, shown;  // the game's process, then its window or its picture (0: not yet)

// One of our games, loaded in the launcher itself: runtime/embed.hpp.
static struct {
  int (*state)() = nullptr;  // nullptr: none
  void (*pause)(bool);
  void (*quit)();
} inside;
enum { kLoading, kDrawn, kEnded, kFailed };

static bool playing_now() { return process || inside.state; }

// 0, the launcher, for a game loaded in it
static int64_t game_process() { return SDL_GetNumberProperty(SDL_GetProcessProperties(process), SDL_PROP_PROCESS_PID_NUMBER, 0); }

static fs::path native_data() { return data.parent_path().parent_path() / "ppcrecomp"; }
static fs::path native_ports() { return native_data() / "input.json"; }

// What the player chooses for the games, as the native ones and Dolphin say it. The first of each key is the usual one.
struct Choice {
  std::string key, name, native, dolphin;
};
static const std::vector<Choice> choices = {
    {"resolution", "Same as Screen", "scale=0", "InternalResolution=0"},
    {"resolution", "4K", "scale=4.5", "InternalResolution=6"},
    {"resolution", "Full HD", "scale=2.25", "InternalResolution=3"},
    {"resolution", "HD", "scale=1.5", "InternalResolution=2"},
    {"resolution", "Original", "scale=1", "InternalResolution=1"},
    {"aspect", "Original", "keep_aspect=1", "AspectRatio=0"},
    {"aspect", "Fill the Screen", "keep_aspect=0", "AspectRatio=3"},
    {"icons", "Match Controller", "glyphs=auto", ""},
    {"icons", "PlayStation", "glyphs=playstation", ""},
    {"icons", "Original", "glyphs=original", ""},
};

static std::vector<Choice> chosen() {
  std::map<std::string, Choice> found;
  for (const Choice& choice : choices) {
    const auto set = settings.find(choice.key);
    if (!found.contains(choice.key) || (set != settings.end() && set->second == choice.name)) found[choice.key] = choice;
  }
  std::vector<Choice> list;
  for (const auto& [key, choice] : found) list.push_back(choice);
  return list;
}

// Our games read them in a file of their own, where they keep other things too.
static void set_native_choices(const fs::path& file) {
  const auto key = [](const std::string& line) { return line.substr(0, line.find('=')); };
  std::string text;
  std::ifstream old(file);
  for (std::string line; std::getline(old, line);)
    if (std::ranges::none_of(choices, [&](const Choice& choice) { return key(choice.native) == key(line); })) text += line + '\n';
  old.close();
  for (const Choice& choice : chosen()) text += choice.native + '\n';
  fs::create_directories(file.parent_path());
  std::ofstream(file) << text;
}

static std::vector<std::string> command(const std::string& id, const Game& game) {
  if (is_native(id, game)) {
    set_native_players(native_ports(), players());
    set_native_choices(native_data() / "settings.ini");
    const fs::path kept = data / "Native" / id / "disc", disc = fs::exists(kept) ? fs::canonical(kept) : game.disc;
    std::vector<std::string> words = {"", "--disc", disc.string(), "--render", "--fullscreen"};
    if (is_built(id, game))
      words[0] = fs::canonical(native_game(id)).string();
    else
      words[0] = installer("game.dylib").string(), words.insert(words.end(), {"--code", installed_game(id).string()});
    return words;
  }
  const std::string emulator = dolphin();
  if (emulator.empty()) return {};
  // The player's own Dolphin, with its saves and settings, but for these, the controllers and the screen.
  std::vector<std::string> words = {emulator, "-b"};
  for (const auto& word : prepare_dolphin(data / "Dolphin", shell::dolphin_data(emulator), players(), shell::screen()))
    words.push_back(word);
  for (const char* setting : {"Dolphin.Display.Fullscreen=True", "Dolphin.Interface.ConfirmStop=False",
                              "Dolphin.Interface.SkipNKitWarning=True", "Graphics.Settings.ShowFPS=False",
                              "Graphics.Settings.BorderlessFullscreen=True",  // on Windows: the HOME menu can come in front
                              "Dolphin.Analytics.PermissionAsked=True"})      // no question before a first game, and nothing sent
    words.insert(words.end(), {"-C", setting});
  for (const Choice& choice : chosen())
    if (!choice.dolphin.empty()) words.insert(words.end(), {"-C", "Graphics.Settings." + choice.dolphin});
  words.insert(words.end(), {"-e", game.disc.string()});
  return words;
}

// Before and after each game, so that a save made outside Mako is there too.
static bool share_save(const std::string& id, Saves::Side keep) {
  const auto game = games.find(id);
  return game == games.end() || !is_native(id, game->second) || saves().share(id, game->second.info.wii, keep);
}

static bool start_process(const std::vector<std::string>& words) {
  std::vector<const char*> arguments;
  for (const auto& word : words) arguments.push_back(word.c_str());
  arguments.push_back(nullptr);
  const SDL_PropertiesID how = SDL_CreateProperties();
  SDL_SetPointerProperty(how, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, arguments.data());
  SDL_SetNumberProperty(how, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_NULL);
  SDL_SetNumberProperty(how, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
  const shell::Screen screen = shell::screen();
  const std::string middle = std::to_string(screen.x + screen.width / 2) + "," + std::to_string(screen.y + screen.height / 2);
  SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "PPC_SCREEN", middle.c_str(), true);  // read by our games
  process = SDL_CreateProcessWithProperties(how);
  SDL_DestroyProperties(how);
  return process;
}

// The game starts from the variables of a library that was never used: so a copy each time, which nothing else has loaded.
static bool start_inside(const std::vector<std::string>& words) {
  static int copies;
  const fs::path copy = data / ("playing" + std::to_string(++copies) + ".dylib");
  std::error_code failed;
  fs::copy_file(words[0], copy, fs::copy_options::overwrite_existing, failed);
  SDL_SharedObject* game = SDL_LoadObject(copy.string().c_str());
  fs::remove(copy, failed);
  if (!game) return false;
  const auto start = (void (*)(int, const char* const*, void*, uint32_t, uint32_t, float))SDL_LoadFunction(game, "mako_start");
  inside = {(int (*)())SDL_LoadFunction(game, "mako_state"), (void (*)(bool))SDL_LoadFunction(game, "mako_pause"),
            (void (*)())SDL_LoadFunction(game, "mako_quit")};
  std::vector<const char*> arguments;
  for (const auto& word : words) arguments.push_back(word.c_str());
  std::istringstream more(SDL_getenv("MAKO_GAME_OPTIONS") ?: "");  // for tests
  const std::vector<std::string> added{std::istream_iterator<std::string>(more), {}};
  for (const auto& word : added) arguments.push_back(word.c_str());
  shell::on_crash({"--after", playing, "crashed"}, data / "crash.txt");
  const shell::Surface surface = shell::show_surface();
  start(int(arguments.size()), arguments.data(), surface.layer, surface.width, surface.height, surface.scale);
  return true;
}

static void play(const std::string& id, Saves::Side keep) {
  const auto game = games.find(id);
  if (playing_now() || game == games.end()) return;
  const bool wii = game->second.info.wii;
  if (!share_save(id, keep))
    return send("twoSaves:{id:" + json(id) + ",dolphin:" + std::to_string(saves().date(id, wii, Saves::Side::Dolphin)) +
                ",mako:" + std::to_string(saves().date(id, wii, Saves::Side::Ours)) + "}");
  const auto words = command(id, game->second);
  if (words.empty()) return send("needsDolphin:" + json(id));
  shell::set_fullscreen(true);
  playing = id;
  if (!(words[0].ends_with(".dylib") ? start_inside(words) : start_process(words)))
    return send("problem:" + json(std::string("The game could not start: ") + SDL_GetError()));
  stop_asked = 0;
  paused = false;
  curtain = true;
  started = SDL_GetTicks();
  shown = 0;
  send("playing:" + json(id) + ",stage:'loading'");
  if (inside.state) return;  // the page hides it
  shell::stand(shell::Layer::Curtain);
  shell::bring_to_front(game_process());
}

// The game leaves the front before it is frozen: a full-screen window that no longer answers could keep the screen.
static void pause() {
  curtain = false;
  paused = true;
  resuming = false;
  freeze_at = SDL_GetTicks() + 400;
  send_held();  // first, so that a button still down does not choose anything
  send("stage:'paused'");
  shell::stand(shell::Layer::Over);
  shell::bring_to_front(0);
}

static void freeze(bool on) {
  if (inside.state)
    inside.pause(on);
  else if (process)
    shell::freeze(game_process(), on);
}

static void unfreeze() {
  if (paused && !freeze_at) freeze(false);
  paused = false;
}

static void resume() {
  unfreeze();
  send("stage:'playing'");
  shell::bring_to_front(game_process());
  shell::stand(shell::Layer::Behind);
}

// Asks the game to quit, as closing its window does, so that it finishes writing its save.
static void stop() {
  if (!playing_now() || stop_asked) return;
  stop_asked = SDL_GetTicks();
  send("stage:'closing'");
  shell::stand(shell::Layer::Curtain);
  unfreeze();
  inside.state ? inside.quit() : shell::ask_to_quit(game_process());
}

static void lift_curtain() {
#ifdef __APPLE__
  constexpr uint64_t settling = 0;  // macOS shows the window that grows, whatever is above it
#else
  constexpr uint64_t settling = 1000;
#endif
  const uint64_t now = SDL_GetTicks();
  if (!shown && (inside.state ? inside.state() == kDrawn : shell::fills_screen(game_process()))) shown = now;
  if (!(shown && now - shown >= settling) && now - started < 15'000) return;
  curtain = false;
  shell::stand(shell::Layer::Behind);
  send("stage:'playing'");
}

static void watch_game() {
  int code = 0;
  const bool hung = stop_asked && SDL_GetTicks() - stop_asked > 10'000;
  if (inside.state) {
    if (inside.state() < kEnded) {
      if (!hung) return;
      shell::start_again({"--after", playing});
    }
    code = inside.state() == kFailed;
    inside = {};
    shell::on_crash({}, {});
    shell::drop_surface();
  } else {
    if (hung) SDL_KillProcess(process, true);
    if (!SDL_WaitProcess(process, false, &code)) return;
    SDL_DestroyProcess(process);
    process = nullptr;
  }
  paused = curtain = false;
  share_save(playing);
  set_native_players(native_ports(), {});  // a game started without the launcher takes any controller
  send(code && !stop_asked ? "playing:null,stopped:" + json(playing) : "playing:null");
  shell::stand(shell::Layer::Normal);
  shell::set_fullscreen(!windowed && settings["fullscreen"] != "Off");
  shell::bring_to_front(0);
}

// ---- Installing a game: its code is translated, then compiled for this computer. One at a time, and none during a game: the
// compiler takes the whole processor, so it starts again afterwards.

static struct {
  std::vector<std::string> games;  // the first one is under way
  enum { Nothing, Downloading, Unpacking, Translating, Compiling } step;
  SDL_Process* process;                         // at any step but the download
  std::shared_ptr<std::atomic<bool>> download;  // false once nobody wants it
  uint64_t size;                                // of the code to compile
  int start, percent;                           // where the compilation starts, and how far all of it is
} installs;

static fs::path workshop() { return data / "Installing"; }

static bool plays_already(const std::string& id) { return games.contains(id) && is_installed(id, games[id]); }

// Not those that still play while the engine is renewed.
static void send_installs() {
  std::string list;
  for (const auto& id : installs.games)
    if (!plays_already(id)) list += id + ":" + std::to_string(id == installs.games[0] ? installs.percent : 0) + ",";
  send("installs:{" + list + "}");
}

static void tell_install(int percent) {
  if (percent != installs.percent) installs.percent = percent, send_installs();
}

static bool run_step(decltype(installs.step) step, const std::vector<std::string>& words) {
  installs.step = step;
  std::vector<const char*> arguments;
  for (const auto& word : words) arguments.push_back(word.c_str());
  arguments.push_back(nullptr);
  return installs.process = SDL_CreateProcess(arguments.data(), false);
}

static void drop_install() {
  if (installs.download) *installs.download = false;
  if (installs.process) {
    SDL_KillProcess(installs.process, true);
    SDL_WaitProcess(installs.process, true, nullptr);
    SDL_DestroyProcess(installs.process);
  }
  installs.download = nullptr;
  installs.process = nullptr;
  installs.step = installs.Nothing;
  installs.start = installs.percent = 0;
  std::error_code error;
  fs::remove_all(workshop(), error);
}

static void cancel_install(const std::string& id) {
  const auto at = std::ranges::find(installs.games, id);
  if (at == installs.games.end()) return;
  if (at == installs.games.begin()) drop_install();
  installs.games.erase(at);
  send_installs();
}

static void end_install(bool done) {
  const std::string id = installs.games[0];
  std::error_code error;
  if (done) {
    fs::create_directories(data / "Installed", error);
    for (const auto& entry : fs::directory_iterator(data / "Installed", error))  // for an older engine
      if (entry.path().filename().string().starts_with(id + "-")) fs::remove(entry, error);
    fs::rename(workshop() / "game.dylib", installed_game(id), error);
    done = !error;
  }
  if (!done && plays_already(id)) return cancel_install(id);  // with the engine it has: another time
  if (!done) not_installed.push_back(id);
  cancel_install(id);
  send_games();
  if (!done) send("notInstalled:" + json(id));
}

// The compiler starts with the longest files, and a file is there once compiled.
static int compiled() {
  uint64_t done = 0;
  std::error_code error;
  for (const auto& entry : fs::directory_iterator(workshop() / "code", error))
    if (fs::exists(workshop() / "game.dylib.objects" / (entry.path().filename().string() + ".o"))) done += entry.file_size(error);
  return installs.size ? int(std::min<uint64_t>(99, installs.start + (100 - installs.start) * done / installs.size)) : installs.start;
}

static fs::path installer_archive() { return workshop() / "Mako-Installer-Mac.tar.xz"; }

static void download_installer() {
  installs.step = installs.Downloading;
  installs.start = 40;
  installs.download = std::make_shared<std::atomic<bool>>(true);
  std::thread([wanted = installs.download, file = installer_archive()] {
    const std::string address = kReleases + "/download/v" + version + "/" + file.filename().string();
    const bool done = download(address, file, *wanted, [](int percent) {
      if (installs.step == installs.Downloading) tell_install(installs.start * percent / 100);
    });
    shell::on_main([wanted, done, file] {
      if (!*wanted) return;
      const fs::path to = workshop() / "installer";
      fs::create_directory(to);
      if (!done || !run_step(installs.Unpacking, {"tar", "-xf", file.string(), "-C", to.string()})) end_install(false);
    });
  }).detach();
}

static void next_install_step() {
  const std::string code = (workshop() / "code").string();
  std::error_code error;
  if (installs.step == installs.Unpacking) {
    if (!fs::exists(workshop() / "installer" / "version")) return end_install(false);
    std::ofstream(workshop() / "installer" / "mako") << version;
    fs::remove_all(data / "Installer", error);
    fs::rename(workshop() / "installer", data / "Installer", error);
    if (error) return end_install(false);
    send_games();  // another engine: what was installed is to install again
    send_installs();
  }
  if (installs.step == installs.Translating) {
    installs.size = 0;
    for (const auto& entry : fs::directory_iterator(code)) installs.size += entry.file_size();
    if (!run_step(installs.Compiling,
                  {installer("mako-cc").string(), installer("mako-cc-files").string(), code, (workshop() / "game.dylib").string()}))
      end_install(false);
  } else if (installs.step == installs.Compiling) {
    end_install(true);
  } else {
    const auto game = games.find(installs.games[0]);
    if (game == games.end()) return;  // the folders are being read
    fs::create_directories(code);
    if (!installer_is_current())
      download_installer();
    else if (plays_already(installs.games[0]))
      cancel_install(installs.games[0]);  // the same engine after all
    else if (!run_step(installs.Translating, {installer("ppcrecomp").string(), "emit", game->second.disc.string(), code}))
      end_install(false);
  }
}

// After an update of Mako: its engine comes too, and the games installed for another one are installed again.
static void renew_installed() {
  std::error_code error;
  for (const auto& entry : fs::directory_iterator(data / "Installed", error)) {
    const std::string id = entry.path().filename().string().substr(0, 6);
    if (!games.contains(id) || std::ranges::find(installs.games, id) != installs.games.end()) continue;
    if (can_install(id, games[id]) || (plays_already(id) && !installer_is_current())) installs.games.push_back(id);
  }
  send_installs();
}

static void tend_installs() {
  if (installs.games.empty() || (installs.step == installs.Downloading && !playing_now())) return;
  if (playing_now()) return drop_install();
  int failed = 0;
  if (installs.process) {
    if (!SDL_WaitProcess(installs.process, false, &failed)) {
      if (installs.step == installs.Compiling) tell_install(compiled());
      return;
    }
    SDL_DestroyProcess(installs.process);
    installs.process = nullptr;
  }
  failed ? end_install(false) : next_install_step();
}

static bool asks_for_menu(SDL_Gamepad* pad) {
  const auto down = [&](SDL_GamepadButton button) { return SDL_GetGamepadButton(pad, button); };
  return down(SDL_GAMEPAD_BUTTON_GUIDE) ||  // PS, Xbox or HOME, when the system leaves it to us
         (down(SDL_GAMEPAD_BUTTON_START) &&
          (down(SDL_GAMEPAD_BUTTON_BACK) || (down(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) && down(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER))));
}

static double tick() {
  for (SDL_Event event; SDL_PollEvent(&event);) {
    if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
      if (SDL_Gamepad* pad = SDL_OpenGamepad(event.gdevice.which)) pads.push_back(pad);
    } else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
      std::erase_if(pads, [&](SDL_Gamepad* pad) {
        const bool gone = SDL_GetGamepadID(pad) == event.gdevice.which;
        if (gone) SDL_CloseGamepad(pad);
        return gone;
      });
      if (joined > 0) joined = 0;  // whoever left may have been counted
    } else {
      if (event.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN || playing_now()) continue;
      int by = int(std::find_if(pads.begin(), pads.end(), [&](SDL_Gamepad* pad) { return SDL_GetGamepadID(pad) == event.gbutton.which; }) -
                   pads.begin());
      if (by == int(pads.size())) continue;
      if (joined < 0) {
        send("pressed:" + std::to_string(by));
        continue;
      }
      join(by);
    }
    number_players();
  }
  static uint64_t asked_since, tended;
  const uint64_t now = SDL_GetTicks();
  if (now - tended >= 200) tended = now, tend_installs();
  const bool asked = std::any_of(pads.begin(), pads.end(), asks_for_menu);
  if (!playing_now() || paused || !asked) asked_since = now;
  if (!playing_now()) {
    send_held();
    return 1 / 60.;
  }
  if (now - asked_since >= 1000) pause();
  if (paused) {
    if (freeze_at && now >= freeze_at) freeze(true), freeze_at = 0;
    send_held();
    // once the button that chose it is up: the game would take it for its own
    if (resuming && !asked && std::all_of(pads.begin(), pads.end(), [](SDL_Gamepad* pad) { return held_on(pad).empty(); })) resume();
  }
  if (curtain) lift_curtain();
  watch_game();
  return paused ? 1 / 60. : 0.1;
}

// ----

static void on_message(const std::string& message) {
  const size_t space = message.find(' ');
  const std::string word = message.substr(0, space), rest = space == std::string::npos ? "" : message.substr(space + 1);
  const size_t second = rest.find(' ');
  const std::string first = rest.substr(0, second), last = second == std::string::npos ? "" : rest.substr(second + 1);
  if (word == "ready") {
    if (took_over) shell::bring_to_front(0);  // the system gave the front to another app
    took_over = false;
    look_for_update();
    send_settings();
    number_players();
    reload();
  } else if (word == "controllers")
    send_controllers();
  else if (word == "order") {
    SDL_PumpEvents();
    SDL_FlushEvent(SDL_EVENT_GAMEPAD_BUTTON_DOWN);  // the press that asked for it is not player 1's
    joined = rest == "start" ? 0 : -1;
    number_players();
  } else if (word == "reload")
    reload();
  else if (word == "add-folder")
    add_folder();
  else if (word == "forget-pictures") {
    std::error_code error;
    fs::remove_all(data / "Art", error);
    reload();
  } else if (word == "save-picture" && first.find('/') == std::string::npos)
    save_picture(first, last);
  else if (word == "set") {
    settings[first] = last;
    save_settings();
    if (first == "fullscreen") shell::set_fullscreen(last == "On");
  } else if (word == "play")
    play(first, last == "dolphin" ? Saves::Side::Dolphin : last == "mako" ? Saves::Side::Ours : Saves::Side::None);
  else if (word == "install-dolphin")
    start_install();
  else if (word == "install-game" && games.contains(first)) {
    if (std::ranges::find(installs.games, first) == installs.games.end()) installs.games.push_back(first);
    send_installs();
  } else if (word == "cancel-game")
    cancel_install(first);
  else if (word == "update")
    start_update();
  else if (word == "open-releases")
    SDL_OpenURL((kReleases + "/latest").c_str());
  else if (word == "cancel-install" && wanted)
    *wanted = false;
  else if (word == "get-dolphin")
    SDL_OpenURL("https://dolphin-emu.org/download/");
#ifdef _WIN32
  else if (word == "find-dolphin")
    find_dolphin();
#endif
  else if (word == "resume" && playing_now())
    paused ? void(resuming = true) : resume();
  else if (word == "pause" && playing_now() && !paused)
    pause();
  else if (word == "stop")
    stop();
  else if (word == "quit")
    shell::quit();
}

static fs::path file_of(const std::string& address) {
  if (address.find("..") != std::string::npos) return {};
  return address.starts_with("/art/") ? art(address.substr(5)) : resources / "web" / address.substr(std::min<size_t>(1, address.size()));
}

int main(int count, char** arguments) {
  SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // the way back works with the game in front
  SDL_Init(SDL_INIT_GAMEPAD);
  curl_global_init(CURL_GLOBAL_DEFAULT);
  char* folder = SDL_GetPrefPath(nullptr, "Mako");
  data = folder;
  SDL_free(folder);
  resources = SDL_GetBasePath();
  version = SDL_getenv("MAKO_PRETEND") ?: MAKO_VERSION;  // an older one, to try an update
  load_settings();
  set_native_players(native_ports(), {});                            // in case the launcher was closed during a game
  windowed = count > 1 && !std::strcmp(arguments[1], "--windowed");  // to work on it
  settings.try_emplace("fullscreen", "On");
  took_over = count > 1 && !std::strcmp(arguments[1], "--after");
  if (took_over && count > 2) last_game = arguments[2], crashed = count > 3;
  std::atexit(unfreeze);  // never leave a frozen game behind
  std::atexit(drop_install);
  shell::run({file_of, on_message, tick}, !windowed && settings["fullscreen"] != "Off");
}
