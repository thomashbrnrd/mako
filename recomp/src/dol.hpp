#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "disc.hpp"

namespace ppc {

struct Section {
  bool is_text;
  int index;
  uint32_t address;
  uint32_t size;
  std::vector<uint8_t> bytes;

  bool contains(uint32_t addr) const {
    return addr >= address && addr - address < size;
  }
};

struct Dol {
  std::vector<Section> sections;
  uint32_t entry = 0;
  uint32_t bss_address = 0;
  uint32_t bss_size = 0;
  std::vector<std::string> modules;  // paths of those added below

  // A DOL file, or a disc image: its main executable.
  static std::optional<Dol> load(const std::string& path, std::string* error);
  static std::optional<Dol> load(const Disc& disc, std::string* error);
  static std::optional<Dol> parse(const std::vector<uint8_t>& data,
                                  std::string* error);

  // Adds relocatable modules (.rel) of the disc, linked where the game loads
  // them: "path@base,bss", both in hexadecimal. Games that load at a fixed
  // place get them recompiled with the rest. Without any, those known for this
  // disc.
  bool add_modules(const Disc& disc, std::vector<std::string> places,
                   std::string* error);

  const Section* section_at(uint32_t addr) const;
  bool is_text(uint32_t addr) const;
  // Big-endian word at a guest address; nullopt outside any loaded section.
  std::optional<uint32_t> read32(uint32_t addr) const;

 private:
  bool add_module(const Disc& disc, const std::string& where,
                  std::string* error);
};

}  // namespace ppc
