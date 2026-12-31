#include "bluetooth.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

enum : uint8_t {
  kInquiryComplete = 0x01,
  kConnectionComplete = 0x03,
  kConnectionRequest = 0x04,
  kDisconnectionComplete = 0x05,
  kAuthenticationComplete = 0x06,
  kNameComplete = 0x07,
  kEncryptionChange = 0x08,
  kFeaturesComplete = 0x0B,
  kVersionComplete = 0x0C,
  kCommandComplete = 0x0E,
  kCommandStatus = 0x0F,
  kRoleChange = 0x12,
  kPacketsSent = 0x13,
  kModeChange = 0x14,
  kStoredLinkKeys = 0x15,
  kClockOffsetComplete = 0x1C,
  kPacketTypeChanged = 0x1D
};
enum : uint16_t {
  kInquiry = 0x0401,
  kDisconnect = 0x0406,
  kAcceptConnection = 0x0409,
  kRejectConnection = 0x040A,
  kLinkKeyReply = 0x040B,
  kLinkKeyRefusal = 0x040C,
  kChangePacketType = 0x040F,
  kAuthenticate = 0x0411,
  kEncrypt = 0x0413,
  kReadName = 0x0419,
  kReadFeatures = 0x041B,
  kReadVersion = 0x041D,
  kReadClockOffset = 0x041F,
  kSniffMode = 0x0803,
  kExitSniffMode = 0x0804,
  kWriteLinkPolicy = 0x080D,
  kReset = 0x0C03,
  kReadStoredLinkKey = 0x0C0D,
  kWriteScanEnable = 0x0C1A,
  kWriteFlushTimeout = 0x0C28,
  kWriteSupervisionTimeout = 0x0C37,
  kReadLocalVersion = 0x1001,
  kReadLocalFeatures = 0x1003,
  kReadBufferSize = 0x1005,
  kReadAddress = 0x1009,
};
// Logical links (L2CAP): commands on channel 1.
enum : uint8_t {
  kConnect = 0x02,
  kConnectAnswer = 0x03,
  kConfigure = 0x04,
  kConfigureAnswer = 0x05,
  kClose = 0x06,
  kCloseAnswer = 0x07,
  kEcho = 0x08,
  kEchoAnswer = 0x09
};

constexpr uint16_t kFirstHandle = 0x100, kFirstChannel = 0x40;
constexpr uint8_t kServices[2] = {0x11, 0x13};  // HID control, interrupt
constexpr uint32_t kCallAfter = 60;  // fields: time to look for GameCube
                                     // controllers first
constexpr size_t kMaxWaiting = 8;    // reports the game has not read

bool tracing() {
  static const bool on = std::getenv("PPC_TRACE_BLUETOOTH") != nullptr;
  return on;
}

void trace(const char* what, const uint8_t* data, size_t size) {
  if (!tracing()) return;
  std::fprintf(stderr, "bluetooth: %s", what);
  for (size_t i = 0; i < std::min<size_t>(size, 40); ++i)
    std::fprintf(stderr, " %02X", data[i]);
  std::fputc('\n', stderr);
}

uint16_t get16(const uint8_t* p) { return uint16_t(p[0] | p[1] << 8); }
uint8_t low(uint16_t v) { return uint8_t(v); }
uint8_t high(uint16_t v) { return uint8_t(v >> 8); }

}  // namespace

std::vector<uint8_t> Bluetooth::next(Packets& packets) {
  if (packets.empty()) return {};
  std::vector<uint8_t> packet = std::move(packets.front());
  packets.pop_front();
  return packet;
}

void Bluetooth::event(uint8_t code, std::vector<uint8_t> data) {
  data.insert(data.begin(), {code, uint8_t(data.size())});
  trace("event", data.data(), data.size());
  events_.push_back(std::move(data));
}

void Bluetooth::complete(uint16_t opcode, const std::vector<uint8_t>& result) {
  // The number of commands that may follow, the command, status 0, its results.
  std::vector<uint8_t> data{1, low(opcode), high(opcode), 0};
  data.insert(data.end(), result.begin(), result.end());
  event(kCommandComplete, std::move(data));
}

void Bluetooth::status(uint16_t opcode) {
  event(kCommandStatus, {0, 1, low(opcode), high(opcode)});
}

Bluetooth::Remote* Bluetooth::find(const uint8_t* to, size_t* index) {
  for (*index = 0; *index < kRemotes; ++*index)
    if (std::equal(to, to + 6, address(*index).begin()))
      return &remotes_[*index];
  return nullptr;
}

void Bluetooth::hang_up(size_t remote, uint8_t reason) {
  const uint16_t handle = uint16_t(kFirstHandle + remote);
  remotes_[remote] = {};
  remotes_[remote].refused = true;
  event(kDisconnectionComplete, {0, low(handle), high(handle), reason});
}

void Bluetooth::command(const uint8_t* data, size_t size) {
  if (size < 3) return;
  trace("command", data, size);
  const uint16_t opcode = get16(data);
  const uint8_t* args = data + 3;
  const size_t count = size - 3;
  // Many commands start with a link's handle, or with a remote's address.
  const uint16_t handle = count >= 2 ? get16(args) & 0xFFF : 0;
  const uint8_t to[2] = {low(handle), high(handle)};
  size_t index = 0;
  switch (opcode) {
    case kInquiry:
      status(opcode);
      event(kInquiryComplete, {0});
      break;
    case kReset:
      for (Remote& remote : remotes_) remote = {};
      data_.clear();
      listening_ = false;
      complete(opcode, {});
      break;
    case kWriteScanEnable:
      listening_ = count && args[0] & 2;
      complete(opcode, {});
      break;
    case kAcceptConnection: {
      status(opcode);
      Remote* remote = count >= 7 ? find(args, &index) : nullptr;
      if (!remote || remote->link != Link::kCalling) break;
      remote->link = Link::kOpen;
      std::vector<uint8_t> who(args, args + 6);
      if (args[6] == 0) {  // the console takes the lead
        std::vector<uint8_t> role{0};
        role.insert(role.end(), who.begin(), who.end());
        role.push_back(0);
        event(kRoleChange, role);
      }
      const uint16_t link = uint16_t(kFirstHandle + index);
      std::vector<uint8_t> done{0, low(link), high(link)};
      done.insert(done.end(), who.begin(), who.end());
      done.insert(done.end(), {1, 0});  // data link, not encrypted
      event(kConnectionComplete, done);
      open_channel(index, 0);
      break;
    }
    case kRejectConnection:
      status(opcode);
      if (Remote* remote = count >= 6 ? find(args, &index) : nullptr) {
        *remote = {};
        remote->refused = true;
      }
      break;
    case kDisconnect:
      status(opcode);
      if (handle >= kFirstHandle && handle < kFirstHandle + kRemotes)
        hang_up(handle - kFirstHandle, 0x16);
      break;
    case kLinkKeyReply:
    case kLinkKeyRefusal:
      complete(opcode, {args, args + std::min<size_t>(count, 6)});
      break;
    case kChangePacketType:
      status(opcode);
      if (count >= 4)
        event(kPacketTypeChanged, {0, to[0], to[1], args[2], args[3]});
      break;
    case kAuthenticate:
      status(opcode);
      event(kAuthenticationComplete, {0, to[0], to[1]});
      break;
    case kEncrypt:
      status(opcode);
      if (count >= 3) event(kEncryptionChange, {0, to[0], to[1], args[2]});
      break;
    case kReadName: {
      status(opcode);
      if (count < 6) break;
      std::vector<uint8_t> name{0};
      name.insert(name.end(), args, args + 6);
      constexpr char kName[] = "Nintendo RVL-CNT-01";
      name.insert(name.end(), kName, kName + sizeof kName);
      name.resize(7 + 248);
      event(kNameComplete, name);
      break;
    }
    case kReadFeatures:
      status(opcode);
      event(kFeaturesComplete,
            {0, to[0], to[1], 0xBC, 0x02, 0x04, 0x38, 0x08, 0, 0, 0});
      break;
    case kReadVersion:
      status(opcode);
      event(kVersionComplete, {0, to[0], to[1], 2, 0x0F, 0, 0x29, 0x02});
      break;
    case kReadClockOffset:
      status(opcode);
      event(kClockOffsetComplete, {0, to[0], to[1], 0x18, 0x38});
      break;
    case kSniffMode:
      status(opcode);
      if (count >= 4)
        event(kModeChange, {0, to[0], to[1], 2, args[2], args[3]});
      break;
    case kExitSniffMode:
      status(opcode);
      event(kModeChange, {0, to[0], to[1], 0, 0, 0});
      break;
    case kWriteLinkPolicy:
    case kWriteFlushTimeout:
    case kWriteSupervisionTimeout:
      complete(opcode, {to[0], to[1]});
      break;
    case kReadStoredLinkKey: {
      std::vector<uint8_t> keys{kRemotes};
      for (size_t i = 0; i < kRemotes; ++i) {
        const Address who = address(i);
        keys.insert(keys.end(), who.begin(), who.end());
        keys.insert(keys.end(), 16, uint8_t(i + 1));
      }
      event(kStoredLinkKeys, keys);
      complete(opcode, {0xFF, 0, kRemotes, 0});
      break;  // room for 255
    }
    case kReadLocalVersion:
      complete(opcode, {3, 0xA7, 0x40, 3, 0x0F, 0, 0x0E, 0x43});
      break;  // Broadcom, Bluetooth 2.0
    case kReadLocalFeatures:
      complete(opcode, {0xFF, 0xFF, 0x8D, 0xFE, 0x9B, 0xF9, 0x00, 0x80});
      break;
    case kReadBufferSize:
      complete(opcode, {0x53, 0x01, 0x40, 10, 0, 0, 0});
      break;  // 10 packets of 339 bytes
    case kReadAddress:
      complete(opcode, {0x01, 0x02, 0x03, 0x04, 0x05, 0x06});
      break;
    default:
      complete(opcode, {});
  }
}

void Bluetooth::send(size_t remote, uint16_t channel,
                     const std::vector<uint8_t>& data) {
  const uint16_t handle = uint16_t(kFirstHandle + remote) | 0x2000,
                 size = uint16_t(data.size()), all = uint16_t(size + 4);
  std::vector<uint8_t> packet{low(handle),  high(handle), low(all),
                              high(all),    low(size),    high(size),
                              low(channel), high(channel)};
  packet.insert(packet.end(), data.begin(), data.end());
  data_.push_back(std::move(packet));
}

void Bluetooth::signal(size_t remote, uint8_t code, uint8_t id,
                       const std::vector<uint8_t>& data) {
  const uint16_t size = uint16_t(data.size());
  std::vector<uint8_t> packet{code, id, low(size), high(size)};
  packet.insert(packet.end(), data.begin(), data.end());
  trace("signal to game", packet.data(), packet.size());
  send(remote, 1, packet);
}

void Bluetooth::open_channel(size_t remote, size_t channel) {
  signal(remote, kConnect, uint8_t(1 + channel),
         {kServices[channel], 0, uint8_t(kFirstChannel + channel), 0});
}

void Bluetooth::receive_signal(size_t remote, const uint8_t* data,
                               size_t size) {
  trace("signal from game", data, size);
  if (size < 4) return;
  const uint8_t code = data[0], id = data[1];
  const uint8_t* args = data + 4;
  const size_t count = std::min<size_t>(size - 4, get16(data + 2));
  Channel* channels = remotes_[remote].channels;
  const auto ours = [&](uint16_t number) -> Channel* {
    return number == kFirstChannel || number == kFirstChannel + 1
               ? &channels[number - kFirstChannel]
               : nullptr;
  };
  const bool was_open = channels[0].open();
  if (code == kConnectAnswer && count >= 8) {
    Channel* channel = ours(get16(args + 2));
    if (!channel || get16(args + 4) != 0) return;  // 1: not decided yet
    channel->game = get16(args);
    channel->accepted = true;
    // Packets of 185 bytes at most.
    signal(remote, kConfigure, uint8_t(0x10 + (channel - channels)),
           {low(channel->game), high(channel->game), 0, 0, 1, 2, 0xB9, 0});
  } else if (code == kConfigure && count >= 4) {
    Channel* channel = ours(get16(args));
    if (!channel) return;
    std::vector<uint8_t> answer{
        low(channel->game), high(channel->game), 0, 0, 0, 0};
    answer.insert(answer.end(), args + 4, args + count);
    signal(remote, kConfigureAnswer, id, answer);
    channel->game_ready = true;
  } else if (code == kConfigureAnswer && count >= 6) {
    if (Channel* channel = ours(get16(args))) channel->remote_ready = true;
  } else if (code == kClose && count >= 4) {
    if (Channel* channel = ours(get16(args))) *channel = {};
    signal(remote, kCloseAnswer, id, {args, args + 4});
  } else if (code == kEcho) {
    signal(remote, kEchoAnswer, id, {});
  }
  if (!was_open && channels[0].open()) open_channel(remote, 1);
}

void Bluetooth::receive(const uint8_t* data, size_t size) {
  if (size < 8) return;
  const uint16_t handle = get16(data) & 0xFFF, channel = get16(data + 6);
  event(kPacketsSent, {1, low(handle), high(handle), 1, 0});
  if (handle < kFirstHandle || handle >= kFirstHandle + kRemotes) return;
  const size_t index = handle - kFirstHandle;
  Remote& remote = remotes_[index];
  if (remote.link != Link::kOpen) return;
  const uint8_t* body = data + 8;
  const size_t count = std::min<size_t>(size - 8, get16(data + 4));
  if (channel == 1) return receive_signal(index, body, count);
  trace("report from game", body, count);
  // "Set report" on the control channel, or data on the other.
  if (count < 2 || (body[0] != 0x52 && body[0] != 0xA2)) return;
  remote.device.receive(body + 1, count - 1);
  if (channel == kFirstChannel) send(index, remote.channels[0].game, {0});
}

void Bluetooth::poll(bool gamecube_controllers) {
  if (gamecube_controllers)
    listening_fields_ = 0;
  else if (listening_)
    ++listening_fields_;
  bool connected = false;
  for (size_t i = 0; i < kRemotes; ++i) {
    Remote& remote = remotes_[i];
    const uint32_t port = uint32_t(i);
    PadInput pad;
    const bool present =
        listening_fields_ && (i == 0 || (presence_ && presence_(port)));
    if (present && source_) source_(port, pad);
    connected |= remote.link == Link::kOpen;
    if (remote.link == Link::kOpen) remote.device.set_input(pad);
    if (const bool on = remote.device.rumbles(); on != rumbling_[i]) {
      rumbling_[i] = on;
      if (rumble_) rumble_(port, on);
    }
    if (remote.link != Link::kNone || !present || !listening_ ||
        listening_fields_ < kCallAfter || (remote.refused && !pad.buttons))
      continue;
    remote.link = Link::kCalling;
    const Address who = address(i);
    std::vector<uint8_t> call(who.begin(), who.end());
    call.insert(call.end(), {0x04, 0x25, 0x00, 1});  // a game controller
    event(kConnectionRequest, call);
  }
  if (!connected)
    report_at_ = UINT64_MAX;
  else if (report_at_ == UINT64_MAX)
    report_at_ = 0;
}

void Bluetooth::run(uint64_t now) {
  if (report_at_ > now) return;
  report_at_ = now + ticks_per_second_ / 200;
  for (size_t i = 0; i < kRemotes; ++i) {
    Remote& remote = remotes_[i];
    if (!remote.channels[1].open() || data_.size() >= kMaxWaiting) continue;
    std::vector<uint8_t> report = remote.device.next_report();
    if (report.empty()) continue;
    report.insert(report.begin(), 0xA1);
    if (report[1] < 0x30) trace("answer to game", report.data(), report.size());
    send(i, remote.channels[1].game, report);
  }
}
