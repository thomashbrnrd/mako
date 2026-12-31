// A Wii Remote played with a controller, from the console's side: it calls,
// opens its two channels, then reports what the player does.
#include <cstdio>

#include "bluetooth.hpp"

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  if (ok) return;
  std::printf("FAILED: %s\n", what);
  ++failures;
}

using Bytes = std::vector<uint8_t>;

constexpr uint64_t kSecond = 60750000;

struct Console {
  PadInput pad;
  Bluetooth bluetooth{kSecond};
  uint64_t now = 0;

  Console() {
    bluetooth.set_source([this](uint32_t, PadInput& p) { p = pad; },
                         [](uint32_t) { return false; });
    command({0x1A, 0x0C, 1, 2});  // remotes may call
  }
  void command(const Bytes& data) {
    bluetooth.command(data.data(), data.size());
  }
  // To the first remote, on one of its channels.
  void send(uint8_t channel, const Bytes& data) {
    const uint8_t size = uint8_t(data.size());
    Bytes packet{0x00, 0x21, uint8_t(size + 4), 0, size, 0, channel, 0};
    packet.insert(packet.end(), data.begin(), data.end());
    bluetooth.receive(packet.data(), packet.size());
  }
  bool called(bool gamecube_controllers) {
    for (int field = 0; field < 120; ++field)
      bluetooth.poll(gamecube_controllers);
    for (Bytes e; !(e = bluetooth.next_event()).empty();)
      if (e[0] == 0x04) return true;
    return false;
  }
  void connect() {
    Bytes accept{0x09, 0x04, 7};
    for (uint8_t b : Bluetooth::address(0)) accept.push_back(b);
    accept.push_back(0);
    command(accept);
    for (uint8_t i = 0; i < 2; ++i) {
      const uint8_t ours = 0x50 + i, its = 0x40 + i;
      send(1, {3, uint8_t(1 + i), 8, 0, ours, 0, its, 0, 0, 0, 0, 0});
      send(1, {4, 9, 4, 0, its, 0, 0, 0});
      send(1, {5, uint8_t(0x10 + i), 6, 0, its, 0, 0, 0, 0, 0});
    }
    while (!bluetooth.next_data().empty()) {
    }
  }
  // What the remote sends next, without the headers.
  Bytes report() {
    bluetooth.poll(false);
    bluetooth.run(now += kSecond / 100);
    const Bytes packet = bluetooth.next_data();
    return packet.size() > 8 ? Bytes(packet.begin() + 8, packet.end())
                             : Bytes{};
  }
};

}  // namespace

int main() {
  check(!Console().called(true), "no remote beside GameCube controllers");

  Console console;
  check(console.called(false), "the remote calls");
  console.connect();
  console.send(0x41, {0xA2, 0x12, 0x06, 0x31});
  check(console.report() == Bytes{0xA1, 0x22, 0, 0, 0x12, 0},
        "the kind of report is acknowledged");
  const Bytes still{0xA1, 0x31, 0, 0, 0x80, 0x80, 0x9A};
  check(console.report() == still, "at rest, flat");

  console.pad.buttons = 0x0102;  // A, right
  check(console.report() == Bytes{0xA1, 0x31, 0x04, 0x01, 0x80, 0x80, 0x9A},
        "2, and the control pad turned a quarter");
  console.pad = {};
  console.pad.r = 0xFF;
  check(console.report()[5] > 0x90, "tilted");
  console.pad = {};
  console.pad.buttons = 0x0010;  // Z
  bool shaken = false;
  for (int i = 0; i < 10; ++i) shaken |= console.report()[4] < 0x40;
  check(shaken, "shaken");

  console.send(0x41, {0xA2, 0x17, 0x04, 0xA4, 0, 0xFA, 0, 6});
  check((console.report()[4] & 0x0F) == 7, "no extension");
  if (!failures) std::printf("ok\n");
  return failures != 0;
}
