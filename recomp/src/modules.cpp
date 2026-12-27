#include "modules.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>

#include "ppc_runtime.h"

namespace ppc {
namespace {

using Bytes = std::vector<uint8_t>;

// 0 past the end.
uint32_t be(const Bytes& d, uint64_t at, int size) {
  uint32_t v = 0;
  for (int i = 0; i < size; ++i) v = v << 8 | (at + i < d.size() ? d[at + i] : 0);
  return v;
}
uint32_t be32(const Bytes& d, uint64_t at) { return be(d, at, 4); }

// Nintendo's compressed format: groups of eight items, a byte or a copy of
// what came before, told apart by the bits of their first byte. Anything else
// comes back as it is.
Bytes unpack(Bytes d) {
  if (d.size() < 16 || std::memcmp(d.data(), "Yaz0", 4)) return d;
  const size_t size = be32(d, 4);
  if (size > 64u << 20) return {};
  Bytes out;
  out.reserve(size);
  size_t at = 16;
  for (uint32_t bits = 0, left = 0; out.size() < size && at < d.size();
       bits <<= 1, --left) {
    if (!left) bits = d[at++], left = 8;
    if (bits & 0x80) {
      out.push_back(uint8_t(be(d, at++, 1)));
      continue;
    }
    const uint32_t pair = be(d, at, 2), distance = (pair & 0xFFF) + 1;
    at += 2;
    const uint32_t length = pair >> 12 ? (pair >> 12) + 2 : be(d, at++, 1) + 18;
    if (distance > out.size()) return {};
    for (uint32_t i = 0; i < length && out.size() < size; ++i)
      out.push_back(out[out.size() - distance]);
  }
  return out;
}

bool ends_with(std::string text, const char* end) {
  for (char& c : text) c = char(std::tolower(uint8_t(c)));
  return text.ends_with(end);
}

// The files of an archive (RARC): a header, then a list of entries, their names
// and their contents.
std::vector<Bytes> modules_in(const Bytes& d) {
  std::vector<Bytes> out;
  if (d.size() < 0x40 || std::memcmp(d.data(), "RARC", 4)) return out;
  const uint64_t info = be32(d, 8), data = info + be32(d, 12),
                 entries = info + be32(d, info + 12),
                 names = info + be32(d, info + 20);
  const uint32_t count = be32(d, info + 8);
  for (uint64_t e = entries; e < entries + 20ull * count && e < d.size();
       e += 20) {
    std::string name;
    for (uint64_t c = names + (be32(d, e + 4) & 0xFFFFFF);
         c < d.size() && d[c]; ++c)
      name += char(d[c]);
    const uint64_t start = data + be32(d, e + 8), size = be32(d, e + 12);
    if (ends_with(name, ".rel") && start + size <= d.size())
      out.push_back(unpack({d.begin() + long(start),
                            d.begin() + long(start + size)}));
  }
  return out;
}

}  // namespace

// A module: a header, sections whose offsets are from its start (bit 0: code),
// and for each module it refers to, a list of relocations: distance from the
// previous one, type, target section and offset. Module 0 is the DOL, by
// address.
bool link_module(Bytes d, uint32_t base, uint32_t bss, bool moves,
                 Module* out) {
  if (d.size() < 0x48) return false;
  const uint32_t id = be32(d, 0), count = be32(d, 0x0C), table = be32(d, 0x10),
                 imports = be32(d, 0x28), imports_size = be32(d, 0x2C);
  if (table + 8ull * count > d.size() ||
      imports + uint64_t(imports_size) > d.size())
    return false;
  auto address = [&](uint32_t section) {
    const uint32_t offset =
        section < count ? be32(d, table + 8 * section) & ~1u : 0;
    return offset ? base + offset : bss;
  };
  enum : uint8_t {
    kAddr32 = 1,
    kAddr24,
    kAddr16,
    kLow,
    kHigh,
    kHighAdjusted,
    kAddr14,
    kRel24 = 10,
    kRel14,
    kNone = 201,
    kSection,
    kEnd = 203
  };
  for (uint32_t i = imports; i < imports + imports_size; i += 8) {
    const uint32_t module = be32(d, i);
    const bool known = module == 0 || module == id;
    bool text = false;
    uint32_t place = 0;
    for (uint32_t r = be32(d, i + 4); r + 8ull <= d.size(); r += 8) {
      const uint8_t type = d[r + 2];
      if (type == kEnd) break;
      if (type == kSection) {
        place = be32(d, table + 8 * d[r + 3]);
        text = place & 1;
        place &= ~1u;
        continue;
      }
      place += be(d, r, 2);
      if (place + 4ull > d.size()) return false;
      auto put = [&](uint32_t mask, uint32_t value) {
        const uint32_t word = (be32(d, place) & ~mask) | (value & mask);
        for (int b = 0; b < 4; ++b)
          d[place + b] = uint8_t(word >> (24 - 8 * b));
      };
      const bool half = type >= kAddr16 && type <= kHighAdjusted,
                 far = module != id;
      if (moves && text && type != kNone && (far || type < kRel24) &&
          !(half && module == 0)) {
        const uint32_t instruction = base + (place & ~3u);
        out->moving[instruction] = half              ? 0xFFFF
                                   : type == kRel24 ? 0x03FFFFFC
                                                    : 0xFFFFFFFF;
      }
      if (!known) {
        if (moves && type == kRel24)
          put(0x03FFFFFC, 0x01FFFFFC);  // as far as can be: no code there
        // Linked at run time: an invalid word leaves that instruction to the
        // interpreter, which reads RAM.
        else if (text && type != kNone && !(moves && half))
          std::fill_n(d.begin() + (place & ~3u), 4, uint8_t(0));
        continue;
      }
      const uint32_t target = be32(d, r + 4) + (module ? address(d[r + 3]) : 0);
      switch (type) {
        case kAddr32:
          put(0xFFFFFFFF, target);
          break;
        case kAddr24:
          put(0x03FFFFFC, target);
          break;
        case kAddr16:
        case kLow:
          put(0xFFFF0000, target << 16);
          break;
        case kHigh:
          put(0xFFFF0000, target);
          break;
        case kHighAdjusted:
          put(0xFFFF0000, target + 0x8000);
          break;
        case kRel24:
          put(0x03FFFFFC, target - (base + place));
          break;
        case kAddr14:
          put(0x0000FFFC, target);
          break;
        case kRel14:
          put(0x0000FFFC, target - (base + place));
          break;
        default:
          break;  // kNone, or a mark
      }
    }
  }
  out->id = id;
  if (const uint8_t section = d[0x30]) out->prolog = address(section) + be32(d, 0x34);
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t offset = be32(d, table + 8 * i), start = offset & ~1u,
                   size = be32(d, table + 8 * i + 4);
    if (!start || !size) continue;
    if (start + uint64_t(size) > d.size()) return false;
    out->sections.push_back({(offset & 1) != 0,
                             int(i),
                             base + start,
                             size,
                             {d.begin() + start, d.begin() + start + size}});
  }
  return true;
}

std::vector<Module> read_modules(const Disc& disc,
                                 const std::vector<std::string>& linked) {
  std::vector<Module> out;
  auto add = [&](Bytes file) {
    Module m;
    const uint32_t bss = PPC_MODULE_BASE + ((uint32_t(file.size()) + 31) & ~31u);
    if (link_module(std::move(file), PPC_MODULE_BASE, bss, true, &m))
      out.push_back(std::move(m));
  };
  for (const auto& f : disc.files()) {
    const bool archive = ends_with(f.path, "rels.arc");
    if ((!archive && !ends_with(f.path, ".rel")) ||
        std::find(linked.begin(), linked.end(), f.path) != linked.end())
      continue;
    Bytes file(f.size);
    if (!disc.read(f.offset, file.data(), file.size())) continue;
    file = unpack(std::move(file));
    if (!archive)
      add(std::move(file));
    else
      for (Bytes& module : modules_in(file)) add(std::move(module));
  }
  return out;
}

}  // namespace ppc
