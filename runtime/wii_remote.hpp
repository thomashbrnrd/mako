#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

#include "si.hpp"

// A Wii Remote held sideways, without extension, played with a controller
// (reports after wiibrew.org/wiki/Wiimote):
//   A = 2, B and X = 1, Y = A, Start = +, right stick down = -,
//   Z = shake, L and R = tilt, control pad or left stick = control pad.
class WiiRemote {
 public:
  WiiRemote();
  void set_input(const PadInput& pad);
  // A report from the game: its number, then its data.
  void receive(const uint8_t* report, size_t size);
  // What the remote sends now: an answer that waits, or its state. Empty while
  // the game has not chosen how the state is reported.
  std::vector<uint8_t> next_report();
  bool rumbles() const { return rumble_; }

 private:
  std::array<uint8_t, 2> buttons() const;
  std::array<int, 3> acceleration();
  void acknowledge(uint8_t report, uint8_t error);
  void read_memory(bool registers, uint32_t address, uint32_t size);
  void send_status();

  PadInput pad_;
  std::array<uint8_t, 0x1700> memory_{};
  std::deque<std::vector<uint8_t>> answers_;
  uint8_t mode_ = 0, lights_ = 0;
  bool rumble_ = false, speaker_ = false, camera_ = false;
  uint32_t shake_ = 0;  // reports left in the current shake
};
