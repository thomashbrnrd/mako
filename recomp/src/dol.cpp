#include "dol.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

#include "modules.hpp"

namespace ppc {

namespace {

uint32_t be32(const std::vector<uint8_t>& d, size_t off) {
  return (uint32_t(d[off]) << 24) | (uint32_t(d[off + 1]) << 16) |
         (uint32_t(d[off + 2]) << 8) | uint32_t(d[off + 3]);
}

// Large modules always loaded at the same place, where the game's own code
// mostly is. Another revision of the disc has other addresses.
struct KnownModule {
  const char* id;
  uint8_t revision;
  const char* where;
};
constexpr KnownModule kModules[] = {
    {"RMCP01", 0, "rel/StaticR.rel@805102E0,809BD6E0"},
    {"RSBE01", 2, "module/sora_melee.rel@8070A940,80B84DC0"},
};

// Instructions changed before the translation, for what no value in memory can
// change (the others: runtime/game_patches.hpp).
struct Patch {
  const char* id;
  uint8_t revision;
  uint32_t address, original, changed;
};
constexpr Patch kPatches[] = {
    // Pokemon XD skips the models out of a 640-point picture; 16:9 shows -107
    // to 747. These limits, -130 and 754, are constants it has for other uses.
    {"GXXP01", 0, 0x801A3BA0, 0xC042A428, 0xC042A7AC},
    {"GXXP01", 0, 0x801A3BC4, 0xC002A458, 0xC002A7D0},
    {"GXXP01", 0, 0x801A3C38, 0xC002A458, 0xC002A7D0},
};

}  // namespace

std::optional<Dol> Dol::load(const std::string& path, std::string* error) {
  Disc disc;
  if (!disc.open(path, error)) return std::nullopt;
  if (disc.is_gamecube() || disc.is_wii()) return load(disc, error);
  std::ifstream in(path, std::ios::binary);
  return parse({std::istreambuf_iterator<char>(in), {}}, error);
}

std::optional<Dol> Dol::load(const Disc& disc, std::string* error) {
  std::vector<uint8_t> offset(4), dol(0x100);
  if (!disc.read(0x420, offset.data(), 4) ||
      !disc.read(disc.offset(be32(offset, 0)), dol.data(), dol.size())) {
    *error = "no executable at the offset the disc header gives";
    return std::nullopt;
  }
  uint32_t end = 0x100;  // the DOL ends with its furthest section
  for (int i = 0; i < 18; ++i)
    end = std::max(end, be32(dol, i * 4) + be32(dol, 0x90 + i * 4));
  if (end <= 64u << 20) dol.resize(end);
  if (end > 64u << 20 ||
      !disc.read(disc.offset(be32(offset, 0)), dol.data(), end)) {
    *error = "cannot read the executable from the disc";
    return std::nullopt;
  }
  auto parsed = parse(dol, error);
  uint8_t head[8];  // game ID, disc number, revision
  if (!parsed || !disc.read(0, head, sizeof head)) return parsed;
  for (const Patch& p : kPatches) {
    if (std::memcmp(head, p.id, 6) || head[7] != p.revision ||
        parsed->read32(p.address) != p.original)
      continue;
    for (Section& s : parsed->sections)
      if (p.address >= s.address && p.address - s.address < s.size)
        for (int i = 0; i < 4; ++i)
          s.bytes[p.address - s.address + i] =
              uint8_t(p.changed >> (24 - 8 * i));
  }
  return parsed;
}

std::optional<Dol> Dol::parse(const std::vector<uint8_t>& data,
                              std::string* error) {
  if (data.size() < 0x100) {
    *error = "file too small for a DOL header";
    return std::nullopt;
  }

  Dol dol;
  for (int i = 0; i < 18; ++i) {
    const uint32_t offset = be32(data, 0x00 + i * 4);
    const uint32_t address = be32(data, 0x48 + i * 4);
    const uint32_t size = be32(data, 0x90 + i * 4);
    if (size == 0) continue;
    if (size_t(offset) + size > data.size()) {
      *error = "section " + std::to_string(i) + " extends past end of file";
      return std::nullopt;
    }
    Section s{i < 7, i < 7 ? i : i - 7, address, size,
              std::vector<uint8_t>(data.begin() + offset,
                                   data.begin() + offset + size)};
    dol.sections.push_back(std::move(s));
  }
  dol.bss_address = be32(data, 0xD8);
  dol.bss_size = be32(data, 0xDC);
  dol.entry = be32(data, 0xE0);
  if (!dol.is_text(dol.entry)) {
    *error = "neither a GameCube or Wii disc nor a DOL";
    return std::nullopt;
  }
  return dol;
}

bool Dol::add_modules(const Disc& disc, std::vector<std::string> places,
                      std::string* error) {
  uint8_t head[8];  // game ID, disc number, revision
  if (places.empty() && disc.read(0, head, sizeof head))
    for (const KnownModule& m : kModules)
      if (!std::memcmp(head, m.id, 6) && head[7] == m.revision)
        places.push_back(m.where);
  return std::all_of(places.begin(), places.end(), [&](const auto& where) {
    return add_module(disc, where, error);
  });
}

bool Dol::add_module(const Disc& disc, const std::string& where,
                     std::string* error) {
  const size_t at = where.rfind('@'), comma = where.rfind(',');
  *error = "cannot read module " + where;
  if (at == std::string::npos || comma == std::string::npos || comma < at)
    return false;
  const uint32_t base =
      uint32_t(std::strtoul(where.c_str() + at + 1, nullptr, 16));
  const uint32_t bss =
      uint32_t(std::strtoul(where.c_str() + comma + 1, nullptr, 16));
  std::vector<uint8_t> d;
  modules.push_back(where.substr(0, at));
  for (const auto& f : disc.files())
    if (f.path == modules.back()) {
      d.resize(f.size);
      if (!disc.read(f.offset, d.data(), d.size())) return false;
    }
  Module m;
  if (!link_module(std::move(d), base, bss, false, &m)) return false;
  std::move(m.sections.begin(), m.sections.end(), std::back_inserter(sections));
  return true;
}

const Section* Dol::section_at(uint32_t addr) const {
  for (const auto& s : sections)
    if (s.contains(addr)) return &s;
  return nullptr;
}

bool Dol::is_text(uint32_t addr) const {
  const Section* s = section_at(addr);
  return s && s->is_text;
}

std::optional<uint32_t> Dol::read32(uint32_t addr) const {
  const Section* s = section_at(addr);
  if (!s || addr - s->address + 4 > s->size) return std::nullopt;
  return be32(s->bytes, addr - s->address);
}

}  // namespace ppc
