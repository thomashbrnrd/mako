#include "control.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

#include "ppc_state.h"

namespace {

// SDK PAD button bits.
uint16_t button_bits(const std::string& names) {
  static const struct {
    const char* name;
    uint16_t bit;
  } kButtons[] = {{"left", 0x0001}, {"right", 0x0002}, {"down", 0x0004},
                  {"up", 0x0008},   {"z", 0x0010},     {"r", 0x0020},
                  {"l", 0x0040},    {"a", 0x0100},     {"b", 0x0200},
                  {"x", 0x0400},    {"y", 0x0800},     {"start", 0x1000}};
  uint16_t bits = 0;
  std::stringstream in(names);
  for (std::string name; std::getline(in, name, '+');) {
    bool known = false;
    for (const auto& b : kButtons)
      if (name == b.name) bits |= b.bit, known = true;
    if (!known)
      std::fprintf(stderr, "control: unknown button '%s'\n", name.c_str());
  }
  return bits;
}

}  // namespace

bool Control::open(const std::string& path, const uint8_t* ram, Setting speed,
                   Setting scale) {
  ram_ = ram;
  speed_ = std::move(speed);
  scale_ = std::move(scale);
#ifdef _WIN32  // its path starts with \\\\.\\pipe\\ there
  pipe_ = reinterpret_cast<intptr_t>(CreateNamedPipeA(
      path.c_str(), PIPE_ACCESS_INBOUND, PIPE_NOWAIT, 1, 0, 4096, 0, nullptr));
#else
  if (mkfifo(path.c_str(), 0600) != 0 && errno != EEXIST) return false;
  // Read-write so the pipe never reports end of file when a writer closes.
  pipe_ = ::open(path.c_str(), O_RDWR | O_NONBLOCK);
#endif
  return pipe_ != -1;
}

size_t Control::receive(char* out, size_t size) {
#ifdef _WIN32
  const HANDLE pipe = reinterpret_cast<HANDLE>(pipe_);
  DWORD count = 0;
  ConnectNamedPipe(pipe, nullptr);
  if (ReadFile(pipe, out, DWORD(size), &count, nullptr)) return count;
  if (GetLastError() == ERROR_BROKEN_PIPE)
    DisconnectNamedPipe(pipe);  // its writer closed: ready for another
  return 0;
#else
  const ssize_t count = read(int(pipe_), out, size);
  return count > 0 ? size_t(count) : 0;
#endif
}

void Control::read_commands() {
  char buf[512];
  for (size_t n; (n = receive(buf, sizeof buf)) > 0;) partial_.append(buf, n);
  for (size_t eol; (eol = partial_.find('\n')) != std::string::npos;) {
    parse(partial_.substr(0, eol));
    partial_.erase(0, eol + 1);
  }
}

void Control::parse(const std::string& line) {
  std::stringstream in(line);
  std::string cmd;
  in >> cmd;
  uint32_t port = 0;
  if (cmd.size() == 2 && cmd[0] == 'p' && cmd[1] >= '1' && cmd[1] <= '4') {
    port = uint32_t(cmd[1] - '1');
    in >> cmd;
  }
  std::deque<Step>& steps_ = this->steps_[port];
  if (cmd == "press" || cmd == "stick" || cmd == "cstick" || cmd == "wait")
    driven_ |= 1u << port;
  if (cmd == "press") {
    std::string names;
    uint32_t fields = 6;
    in >> names >> fields;
    Step press;
    press.pad.buttons = button_bits(names);
    press.fields = fields;
    steps_.push_back(press);
    steps_.push_back(Step{PadInput{}, false,
                          2});  // release, so repeated presses are distinct
  } else if (cmd == "stick" || cmd == "cstick") {
    int x = 0, y = 0;
    uint32_t fields = 6;
    std::string names;
    in >> x >> y >> fields >> names;
    Step move;
    move.pad.buttons = button_bits(names);
    const bool right = cmd == "cstick";
    (right ? move.pad.c_x : move.pad.stick_x) = uint8_t(x + 0x80);
    (right ? move.pad.c_y : move.pad.stick_y) = uint8_t(y + 0x80);
    move.has_stick = !right;
    move.has_c_stick = right;
    move.fields = fields;
    steps_.push_back(move);
  } else if (cmd == "wait") {
    uint32_t fields = 0;
    in >> fields;
    steps_.push_back(Step{PadInput{}, false, fields});
  } else if (cmd == "mark") {
    std::string text;
    std::getline(in >> std::ws, text);
    Step mark;
    mark.mark = text;
    steps_.push_back(mark);
  } else if (cmd == "peek") {
    Step peek;
    for (uint32_t offset; in >> std::hex >> offset;)
      peek.peek.push_back(offset);
    if (!peek.peek.empty()) steps_.push_back(peek);
  } else if (cmd == "dump") {
    Step dump;
    std::getline(in >> std::ws, dump.dump);
    steps_.push_back(dump);
  } else if (cmd == "speed") {
    double factor = 1;
    in >> factor;
    if (speed_ && factor > 0) speed_(factor);
  } else if (cmd == "scale") {
    double factor = 0;
    in >> factor;
    if (scale_ && factor >= 0) scale_(factor);
  } else if (!cmd.empty()) {
    std::fprintf(stderr, "control: unknown command '%s'\n", line.c_str());
  }
}

void Control::peek(const std::vector<uint32_t>& path) const {
  auto word = [&](uint32_t ea) {
    const uint32_t p = ppc_physical(ea);
    uint32_t v = 0;
    if (ppc_is_ram(p, 4)) std::memcpy(&v, ram_ + p, 4);
    return __builtin_bswap32(v);
  };
  uint32_t at = path[0];
  for (size_t i = 1; i < path.size(); ++i) at = word(at) + path[i];
  std::fprintf(stderr, "control: peek %08X %08X %08X %08X %08X\n", at, word(at),
               word(at + 4), word(at + 8), word(at + 12));
}

void Control::apply(uint32_t port, PadInput& pad) {
  if (pipe_ == -1 || port >= 4) return;
  read_commands();
  std::deque<Step>& steps_ = this->steps_[port];
  while (!steps_.empty() && steps_.front().fields == 0) {
    if (!steps_.front().mark.empty())
      std::fprintf(stderr, "control: mark %s\n", steps_.front().mark.c_str());
    if (!steps_.front().peek.empty()) peek(steps_.front().peek);
    if (!steps_.front().dump.empty())
      if (std::FILE* f = std::fopen(steps_.front().dump.c_str(), "wb")) {
        std::fwrite(ram_, 1, PPC_RAM_SIZE, f);
        std::fclose(f);
      }
    steps_.pop_front();
  }
  if (steps_.empty()) return;
  Step& step = steps_.front();
  pad.buttons |= step.pad.buttons;
  if (step.has_stick) {
    pad.stick_x = step.pad.stick_x;
    pad.stick_y = step.pad.stick_y;
  }
  if (step.has_c_stick) {
    pad.c_x = step.pad.c_x;
    pad.c_y = step.pad.c_y;
  }
  // A trigger clicks at the end of its travel; many games only read the travel.
  if (step.pad.buttons & button_bits("l")) pad.l = 0xFF;
  if (step.pad.buttons & button_bits("r")) pad.r = 0xFF;
  --step.fields;
}
