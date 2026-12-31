#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <vector>

#include "si.hpp"
#include "wii_remote.hpp"

// The Wii's Bluetooth adapter as its host controller interface shows it, and
// the four Wii Remotes the console knows, each played with a controller. A
// remote calls the console when its controller is there and the game listens,
// unless the game reads GameCube controllers: those then play.
class Bluetooth {
 public:
  using Address = std::array<uint8_t, 6>;  // lowest byte first, as sent
  static constexpr size_t kRemotes = 4;
  static Address address(size_t remote) {
    return {uint8_t(remote + 1), 0x00, 0x79, 0x19, 0x02, 0x11};
  }

  explicit Bluetooth(uint64_t ticks_per_second)
      : ticks_per_second_(ticks_per_second) {}
  void set_source(Si::Source source, std::function<bool(uint32_t)> presence) {
    source_ = std::move(source);
    presence_ = std::move(presence);
  }
  // Told when a remote starts or stops shaking.
  void set_rumble(std::function<void(uint32_t port, bool on)> rumble) {
    rumble_ = std::move(rumble);
  }

  void command(const uint8_t* data, size_t size);
  // Data for a remote.
  void receive(const uint8_t* data, size_t size);
  // The oldest event, or data from a remote, not read yet; empty when there is
  // none.
  std::vector<uint8_t> next_event() { return next(events_); }
  std::vector<uint8_t> next_data() { return next(data_); }

  // Once per video field.
  void poll(bool gamecube_controllers);
  // When the remotes send again.
  uint64_t event() const { return report_at_; }
  void run(uint64_t now);

 private:
  using Packets = std::deque<std::vector<uint8_t>>;
  enum class Link { kNone, kCalling, kOpen };
  // One of the two connections a remote opens: control, then interrupt.
  struct Channel {
    uint16_t game = 0;  // its number on the game's side
    bool accepted = false, game_ready = false, remote_ready = false;
    bool open() const { return accepted && game_ready && remote_ready; }
  };
  struct Remote {
    Link link = Link::kNone;
    bool refused = false;  // the game hung up: waits for a button
    Channel channels[2];
    WiiRemote device;
  };

  static std::vector<uint8_t> next(Packets& packets);
  void complete(uint16_t opcode, const std::vector<uint8_t>& result);
  void status(uint16_t opcode);
  void event(uint8_t code, std::vector<uint8_t> data);
  void hang_up(size_t remote, uint8_t reason);
  Remote* find(const uint8_t* address, size_t* index);
  void send(size_t remote, uint16_t channel, const std::vector<uint8_t>& data);
  void signal(size_t remote, uint8_t code, uint8_t id,
              const std::vector<uint8_t>& data);
  void open_channel(size_t remote, size_t channel);
  void receive_signal(size_t remote, const uint8_t* data, size_t size);

  const uint64_t ticks_per_second_;
  Si::Source source_;
  std::function<bool(uint32_t)> presence_;
  std::function<void(uint32_t, bool)> rumble_;
  Packets events_, data_;
  Remote remotes_[kRemotes];
  bool rumbling_[kRemotes] = {};  // what the controllers were told
  bool listening_ = false;
  uint32_t listening_fields_ = 0;
  uint64_t report_at_ = UINT64_MAX;
};
