#include "embed.hpp"

#include <SDL3/SDL_events.h>
#include <aurora/aurora.h>
#include <pthread.h>
#include <pthread/qos.h>
#include <setjmp.h>
#include <signal.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <vector>

extern "C" int game_main(int argc, char** argv) __asm(
    "_main");  // that of the game started alone

namespace {
enum State { kLoading, kDrawn, kEnded, kFailed };
std::atomic<int> state = kLoading;
std::mutex mutex;
std::condition_variable changed;
bool paused, quitting, drawing;
LauncherSurface surface;
std::vector<std::string> words;
jmp_buf out;

void* run(void*) {
  pthread_setname_np("Game");
  pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
  // Where the launcher sees to a crash, when it is the stack that is full.
  static char spare[64 << 10];
  const stack_t rescue = {spare, sizeof spare, 0};
  sigaltstack(&rescue, nullptr);
  // Out of whichever stack the game is on: each of its threads has one.
  leave = [](int code) { _longjmp(out, code + 1); };
  int code = _setjmp(out);
  if (!code) {
    std::vector<char*> list;
    for (std::string& word : words) list.push_back(word.data());
    list.push_back(nullptr);
    code = game_main(int(words.size()), list.data()) + 1;
  }
  if (drawing) aurora_shutdown();
  forget_game();
  state = code == 1 ? kEnded : kFailed;
  return nullptr;
}
}  // namespace

#define MAKO extern "C" __attribute__((visibility("default")))

MAKO void mako_start(int count, const char* const* list, void* layer,
                     uint32_t width, uint32_t height, float scale) {
  words.assign(list, list + count);
  surface = {layer, width, height, scale};
  pthread_attr_t how;
  pthread_attr_init(&how);
  pthread_attr_setstacksize(&how, 8 << 20);  // as a program's own thread
  pthread_attr_setdetachstate(&how, PTHREAD_CREATE_DETACHED);
  pthread_t thread;
  if (pthread_create(&thread, &how, run, nullptr)) state = kFailed;
}

MAKO int mako_state() { return state; }

MAKO void mako_pause(bool on) {
  std::lock_guard lock(mutex);
  paused = on;
  changed.notify_all();
}

// A key of the launcher's window, by SDL's number; from its main thread.
MAKO void mako_key(int key, bool down) {
  if (state != kDrawn) return;
  SDL_Event event = {};
  event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
  event.key.scancode = SDL_Scancode(key);
  event.key.down = down;
  SDL_PushEvent(&event);
}

MAKO void mako_quit() {
  std::lock_guard lock(mutex);
  quitting = true;
  changed.notify_all();
}

const LauncherSurface* launcher_surface() {
  return surface.layer ? &surface : nullptr;
}

bool launcher_goes_on() {
  if (!surface.layer) return true;
  drawing = true;
  if (state == kLoading) state = kDrawn;
  std::unique_lock lock(mutex);
  changed.wait(lock, [] { return !paused || quitting; });
  return !quitting;
}
