// What differs from one system to another: the window with the web page in it, and a few services. shell_mac.mm for macOS,
// shell_win.cpp for Windows.
#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace shell {

struct Page {
  std::function<std::filesystem::path(const std::string&)> file;  // of an address of the page; empty: none
  std::function<void(const std::string&)> message;                // sent by the page
  std::function<double()> tick;                                   // returns the seconds until the next one
};

struct Box {
  double x, y, width, height;
};  // from 0 to 1, y down

struct Screen {
  int index;                // among the system's
  int x, y, width, height;  // among all screens; y down, from the top of the first one
};

struct Surface {
  void* layer;  // of the system: on a Mac, a CAMetalLayer
  uint32_t width, height;
  float scale;
};  // for a game to draw in

enum class Layer {
  Normal,   // a window as any other
  Curtain,  // hides a game that opens or closes, and leaves it the keyboard
  Over,     // the HOME menu: fades in, with the game seen through the page
  Behind,   // fades out, and leaves the screen to the game
};

void run(const Page& page, bool fullscreen);  // until the player quits
void quit();
void script(const std::string& code);      // runs it in the page
void on_main(std::function<void()> work);  // the only one to call from another thread
void set_fullscreen(bool on);
Screen screen();                       // the one the launcher is on
void bring_to_front(int64_t process);  // 0: the launcher
void stand(Layer layer);
Surface show_surface();  // black, under the page, which then stands as a window would
void drop_surface();
// A game loaded in the launcher takes it along when it crashes: another launcher takes over at once, with these words on its
// command line.
void on_crash(const std::vector<std::string>& words, const std::filesystem::path& log);  // no words: a crash is a crash
[[noreturn]] void start_again(const std::vector<std::string>& words);  // likewise, now: for a game that hangs, or an update
bool fills_screen(int64_t process);                                    // has a window as large as the launcher's screen
void freeze(int64_t process, bool frozen);
void ask_to_quit(int64_t process);                               // as closing its window does
std::string dolphin();                                           // its executable; empty if it is not installed
std::string dolphin_archive();                                   // how the name of its download for this system ends
bool place_dolphin(const std::filesystem::path& archive);        // among the player's apps; not from the main thread
std::string update_archive();                                    // the name of Mako's own download for this system
bool place_update(const std::filesystem::path& archive);         // where this Mako is, which goes on until it starts again
std::filesystem::path dolphin_data(const std::string& dolphin);  // the folder with its saves and settings
void link_folder(const std::filesystem::path& target, const std::filesystem::path& link);
std::vector<Box> writing(const std::filesystem::path& cover, Box part);  // where letters are; none if the system cannot tell

}  // namespace shell
