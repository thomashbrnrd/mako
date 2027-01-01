#include "wii_remote.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>

namespace {

enum : uint16_t {  // PadInput::buttons
  kPadLeft = 0x0001,
  kPadRight = 0x0002,
  kPadDown = 0x0004,
  kPadUp = 0x0008,
  kPadZ = 0x0010,
  kPadR = 0x0020,
  kPadL = 0x0040,
  kPadA = 0x0100,
  kPadB = 0x0200,
  kPadX = 0x0400,
  kPadY = 0x0800,
  kPadStart = 0x1000
};
enum : uint8_t {  // first byte of a report's buttons
  kLeft = 0x01,
  kRight = 0x02,
  kDown = 0x04,
  kUp = 0x08,
  kPlus = 0x10
};
enum : uint8_t { kTwo = 0x01, kOne = 0x02, kA = 0x08, kMinus = 0x10 };
enum : uint8_t {  // from the game
  kLights = 0x11,
  kMode = 0x12,
  kCamera = 0x13,
  kSpeaker = 0x14,
  kStatusRequest = 0x15,
  kWrite = 0x16,
  kRead = 0x17,
  kSpeakerData = 0x18
};
enum : uint8_t { kStatus = 0x20, kReadAnswer = 0x21, kAcknowledge = 0x22 };
enum : uint8_t { kNoDevice = 7, kNoMemory = 8 };

constexpr int kStickHeld = 0x28;   // from the centre
constexpr int kStill = 0x200;      // accelerometer, 10 bits
constexpr int kGravity = 0x68;     // as the calibration below says
constexpr uint32_t kShake = 40;    // reports: 0.2 s
constexpr double kMaxTilt = 1.05;  // 60 degrees

}  // namespace

WiiRemote::WiiRemote() {
  // Factory calibration, each block twice: camera, then accelerometer at rest
  // and under gravity. The last byte is the sum of the others + 0x55.
  constexpr uint8_t camera[] = {0xA1, 0xAA, 0x8B, 0x99, 0xAE, 0x9E,
                                0x78, 0x30, 0xA7, 0x74, 0xD3};
  constexpr uint8_t accelerometer[] = {0x80, 0x80, 0x80, 0x00, 0x9A,
                                       0x9A, 0x9A, 0x00, 0x40, 0xE3};
  std::memcpy(&memory_[0x00], camera, sizeof camera);
  std::memcpy(&memory_[0x0B], camera, sizeof camera);
  std::memcpy(&memory_[0x16], accelerometer, sizeof accelerometer);
  std::memcpy(&memory_[0x20], accelerometer, sizeof accelerometer);
}

void WiiRemote::set_input(const PadInput& pad) {
  if ((pad.buttons & kPadZ) && !shake_) shake_ = kShake;
  pad_ = pad;
}

std::array<uint8_t, 2> WiiRemote::buttons() const {
  const auto held = [&](uint16_t mask) { return (pad_.buttons & mask) != 0; };
  const int x = pad_.stick_x - 0x80, y = pad_.stick_y - 0x80;
  std::array<uint8_t, 2> out{};
  // Sideways, the remote's control pad is turned a quarter.
  if (held(kPadRight) || x > kStickHeld) out[0] |= kDown;
  if (held(kPadLeft) || x < -kStickHeld) out[0] |= kUp;
  if (held(kPadUp) || y > kStickHeld) out[0] |= kRight;
  if (held(kPadDown) || y < -kStickHeld) out[0] |= kLeft;
  if (held(kPadStart)) out[0] |= kPlus;
  if (held(kPadA)) out[1] |= kTwo;
  if (held(kPadB | kPadX)) out[1] |= kOne;
  if (held(kPadY)) out[1] |= kA;
  if (pad_.c_y < 0x80 - 2 * kStickHeld) out[1] |= kMinus;
  return out;
}

std::array<int, 3> WiiRemote::acceleration() {
  const auto pull = [&](uint16_t button, uint8_t trigger) {
    return pad_.buttons & button ? 1.0 : trigger / 255.0;
  };
  const double tilt = (pull(kPadR, pad_.r) - pull(kPadL, pad_.l)) * kMaxTilt;
  double y = std::sin(tilt), z = std::cos(tilt), x = 0;
  if (shake_) {
    const double swing =
        3 * std::sin(shake_-- * (4 * std::numbers::pi / kShake));
    x += swing, y += swing, z += swing;
  }
  const auto level = [](double g) {
    return std::clamp(kStill + int(std::lround(g * kGravity)), 0, 0x3FF);
  };
  return {level(x), level(y), level(z)};
}

void WiiRemote::acknowledge(uint8_t report, uint8_t error) {
  const auto b = buttons();
  answers_.push_back({kAcknowledge, b[0], b[1], report, error});
}

void WiiRemote::send_status() {
  const auto b = buttons();
  answers_.push_back({kStatus, b[0], b[1],
                      uint8_t(lights_ | (speaker_ ? 4 : 0) | (camera_ ? 8 : 0)),
                      0, 0, 0xC0});
}

void WiiRemote::read_memory(bool registers, uint32_t address, uint32_t size) {
  const uint8_t device = uint8_t(address >> 16) & 0xFE;
  uint8_t error = 0;
  if (registers && (device == 0xA4 || device == 0xA6)) error = kNoDevice;
  if (!registers && address + size > memory_.size()) error = kNoMemory;
  for (uint32_t at = 0; at < size; at += 16) {
    const uint32_t part = std::min(size - at, 16u), from = address + at;
    const auto b = buttons();
    std::vector<uint8_t> out{kReadAnswer,
                             b[0],
                             b[1],
                             uint8_t((part - 1) << 4 | error),
                             uint8_t(from >> 8),
                             uint8_t(from)};
    out.resize(6 + 16);
    if (!registers && !error)
      std::copy_n(&memory_[from], part, out.begin() + 6);
    answers_.push_back(std::move(out));
    if (error) return;
  }
}

void WiiRemote::receive(const uint8_t* report, size_t size) {
  if (size < 2) return;
  const uint8_t number = report[0], flags = report[1];
  rumble_ = flags & 1;
  switch (number) {
    case kLights:
      lights_ = flags & 0xF0;
      break;
    case kMode:
      if (size >= 3) mode_ = report[2];
      break;
    case kCamera:
      camera_ = flags & 4;
      break;
    case kSpeaker:
      speaker_ = flags & 4;
      break;
    case kStatusRequest:
      return send_status();
    case kSpeakerData:
      return;
    case kWrite:
    case kRead: {
      if (size < 7) return;
      const bool registers = flags & 4;
      const uint32_t address =
          uint32_t(report[2]) << 16 | uint32_t(report[3]) << 8 | report[4];
      if (number == kRead)
        return read_memory(registers, address,
                           uint32_t(report[5]) << 8 | report[6]);
      const uint32_t count = std::min<uint32_t>(report[5], 16);
      const uint8_t device = uint8_t(address >> 16) & 0xFE;
      uint8_t error = 0;
      if (registers)
        error = device == 0xA4 || device == 0xA6 ? kNoDevice : 0;
      else if (address + count > memory_.size() || size < 6 + count)
        error = kNoMemory;
      else
        std::copy_n(report + 6, count, &memory_[address]);
      return acknowledge(number, error);
    }
  }
  if (flags & 2) acknowledge(number, 0);
}

std::vector<uint8_t> WiiRemote::next_report() {
  if (!answers_.empty()) {
    std::vector<uint8_t> out = std::move(answers_.front());
    answers_.pop_front();
    return out;
  }
  // What each kind of report holds after the buttons.
  struct Layout {
    uint8_t mode;
    bool acceleration;
    uint8_t camera, extension;
  };
  static constexpr Layout kLayouts[] = {
      {0x30, false, 0, 0},  {0x31, true, 0, 0},   {0x32, false, 0, 8},
      {0x33, true, 12, 0},  {0x34, false, 0, 19}, {0x35, true, 0, 16},
      {0x36, false, 10, 9}, {0x37, true, 10, 6}};
  const auto* layout =
      std::find_if(std::begin(kLayouts), std::end(kLayouts),
                   [&](const Layout& l) { return l.mode == mode_; });
  if (layout == std::end(kLayouts)) return {};
  auto b = buttons();
  const auto a = acceleration();
  if (layout->acceleration) {  // the low bits hide among the buttons
    b[0] |= uint8_t((a[0] & 3) << 5);
    b[1] |= uint8_t((a[1] & 2) << 4 | (a[2] & 2) << 5);
  }
  std::vector<uint8_t> out{mode_, b[0], b[1]};
  if (layout->acceleration)
    for (int axis : a) out.push_back(uint8_t(axis >> 2));
  out.insert(out.end(), layout->camera, 0xFF);  // no light seen
  out.insert(out.end(), layout->extension, 0);
  return out;
}
