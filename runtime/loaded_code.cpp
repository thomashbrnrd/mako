#include "loaded_code.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <utility>
#include <vector>

#include "game.hpp"
#include "ppc_runtime.h"
#include "ppc_sem.h"

namespace {

constexpr uint32_t kLine = 32;

struct Range {
  uint32_t end;
  bool examined = false;
};

std::string g_directory;
std::vector<std::pair<uint32_t, uint32_t>>
    g_by_line;  // (cache line, function that has code there), sorted
std::map<uint32_t, Range> g_ranges;  // code loaded, by start address
uint32_t g_last_line = 0, g_last_start = 0;

// The code of a module in memory: what was translated of it is used once the
// game's linker, which invalidates each section when it is done with it, has
// reached its end.
struct Linked {
  uint32_t start, end;
  const PPCModuleCode* code;  // null while it is being linked
};
std::multimap<uint32_t, const PPCModuleCode*> g_modules;  // by module
std::vector<Linked> g_linked;
Linked g_linking = {};  // the section being invalidated
uint32_t g_linking_module = 0;

uint32_t g_seen_start = 0,
         g_seen_end = 0;  // the interpreter is in this range, already examined

auto functions_at(uint32_t line) {
  return std::equal_range(
      g_by_line.begin(), g_by_line.end(), std::pair{line, 0u},
      [](const auto& a, const auto& b) { return a.first < b.first; });
}

void add_line(uint32_t line) {
  g_seen_start = g_seen_end = 0;
  if (g_ranges.empty() || line != g_last_line + kLine) {
    g_last_start = line;
    auto before = g_ranges.lower_bound(line);
    if (before != g_ranges.begin() && (--before)->second.end > line)
      before->second.end = line;
  }
  g_last_line = line;
  g_ranges.erase(g_ranges.upper_bound(g_last_start),
                 g_ranges.lower_bound(line + kLine));
  g_ranges[g_last_start] = {line + kLine};
}

// Not worth keeping: a range already translated, but for code the recompiler
// did not find there.
bool is_new(uint32_t start, uint32_t end, uint32_t pc) {
  const auto [first, last] = functions_at(pc & ~(kLine - 1));
  for (auto i = first; i != last; ++i) {
    const PPCLoadedFunction& f = game->loaded[i->second];
    if (pc >= f.addr && pc < f.addr + f.size)
      return true;  // other code was there
  }
  for (uint32_t a = start; a < end; a += 4)
    if (ppc_lookup(a)) return false;
  return true;
}

// Whether the code around `at` was kept already with this range. The rest may
// be data that changes: Mario Power Tennis unpacks both into the same 1.5 MB.
bool is_kept(uint32_t start, const uint8_t* code, size_t size, size_t at) {
  constexpr size_t kPage = 4096;
  const size_t page = at / kPage * kPage, length = std::min(kPage, size - page);
  char prefix[16], bytes[kPage];
  std::snprintf(prefix, sizeof prefix, "%08X-", start);
  std::error_code ec;
  for (const auto& file :
       std::filesystem::directory_iterator(g_directory, ec)) {
    if (!file.path().filename().string().starts_with(prefix)) continue;
    std::ifstream in(file.path(), std::ios::binary);
    if (in.seekg(std::streamoff(page)).read(bytes, std::streamsize(length)) &&
        !std::memcmp(bytes, code + page, length))
      return true;
  }
  return false;
}

void use_functions(const Linked& l, bool use) {
  const uint32_t moved = l.start - l.code->addr;
  if (use) *l.code->moved = moved;
  for (uint32_t i = 0; i < l.code->function_count; ++i) {
    const PPCFuncEntry& f = l.code->functions[i];
    if (use || ppc_lookup(f.addr + moved) == f.fn)
      ppc_set_function(f.addr + moved, use ? f.fn : nullptr);
  }
}

// The section of a module that holds `line`, from the list of modules that the
// SDK's linker keeps, for debuggers.
Linked find_section(PPCState* s, uint32_t line) {
  constexpr uint32_t kFirstModule = 0x800030C8;
  constexpr int kMostModules = 1000;
  auto read = [&](uint32_t at) {
    return ppc_ram_ptr(s, at, 4) ? ppc_read32(s, at) : 0;
  };
  uint32_t module = read(kFirstModule);
  for (int n = 0; module && n < kMostModules; ++n, module = read(module + 4)) {
    const uint32_t count = std::min(read(module + 12), 64u),
                   table = read(module + 16);
    for (uint32_t i = 0; i < count; ++i) {
      const uint32_t start = read(table + 8 * i),
                     size = read(table + 8 * i + 4);
      if ((start & 1) && line + kLine > start && line < start + size) {
        g_linking_module = read(module);
        return {start & ~1u, (start & ~1u) + size, nullptr};
      }
    }
  }
  return {};
}

uint64_t hash_linked(const PPCModuleCode& m, const uint8_t* linked) {
  std::vector<uint8_t> code(linked, linked + m.size);
  for (uint32_t i = 0; i < m.moving_count; ++i)
    for (uint32_t b = 0, at = m.moving[i] & ~3u; b < 4 && at + b < m.size; ++b)
      code[at + b] &= uint8_t(~ppc_moving_mask(m.moving[i]) >> (24 - 8 * b));
  return ppc_code_hash(code.data(), code.size());
}

void module_invalidated(PPCState* s, uint32_t line) {
  static uint32_t last = 0;
  if (std::exchange(last, line) + kLine != line || line >= g_linking.end)
    g_linking = find_section(s, line);
  std::erase_if(g_linked, [&](const Linked& l) {
    const bool changed = line + kLine > l.start && line < l.end;
    if (changed) use_functions(l, false);
    return changed;
  });
  if (line + kLine < g_linking.end || !g_linking.end) return;
  const uint32_t size = g_linking.end - g_linking.start;
  const uint8_t* code = ppc_ram_ptr(s, g_linking.start, size);
  const auto [first, last_one] = g_modules.equal_range(g_linking_module);
  for (auto i = first; code && i != last_one; ++i) {
    if (i->second->size != size ||
        hash_linked(*i->second, code) != i->second->hash)
      continue;
    g_linked.push_back({g_linking.start, g_linking.end, i->second});
    use_functions(g_linked.back(), true);
    break;
  }
}

}  // namespace

uint32_t loaded_code_end() {
  // They are in the console's main memory, which ends there.
  if (game->module_count) return PPC_MODULE_BASE;
  uint32_t end = 0;
  for (uint32_t i = 0; i < game->loaded_count; ++i)
    end = std::max(end, game->loaded[i].addr);
  return end;
}

void start_loaded_code(const std::string& directory) {
  g_directory = directory;
  for (uint32_t i = 0; i < game->loaded_count; ++i) {
    const PPCLoadedFunction& f = game->loaded[i];
    for (uint32_t line = f.addr & ~(kLine - 1); line < f.addr + f.size;
         line += kLine)
      g_by_line.push_back({line, i});
  }
  for (uint32_t i = 0; i < game->module_count; ++i)
    g_modules.insert({game->modules[i].id, &game->modules[i]});
  std::sort(g_by_line.begin(), g_by_line.end());
}

void code_invalidated(PPCState* s, uint32_t line) {
  add_line(line);
  if (!g_modules.empty()) module_invalidated(s, line);
  const auto [first, last] = functions_at(line);
  for (auto i = first; i != last; ++i) {
    const PPCLoadedFunction& f = game->loaded[i->second];
    // Checked once, on its last line: all of it has been written by then.
    const uint8_t* code = line + kLine >= f.addr + f.size
                              ? ppc_ram_ptr(s, f.addr, f.size)
                              : nullptr;
    if (code && ppc_code_hash(code, f.size) == f.hash)
      ppc_set_function(f.addr, f.fn);
    else if (ppc_lookup(f.addr) == f.fn)
      ppc_set_function(f.addr, nullptr);
  }
}

void code_interpreted(PPCState* s, uint32_t pc) {
  if (g_directory.empty() || (pc >= g_seen_start && pc < g_seen_end)) return;
  auto range = g_ranges.upper_bound(pc);
  if (range == g_ranges.begin() || pc >= (--range)->second.end) return;
  const uint32_t start = g_seen_start = range->first,
                 end = g_seen_end = range->second.end;
  if (std::exchange(range->second.examined, true) || !is_new(start, end, pc))
    return;
  const uint8_t* code = ppc_ram_ptr(s, start, end - start);
  if (!code) return;
  char name[32];
  std::snprintf(name, sizeof name, "%08X-%016llX", start,
                (unsigned long long)ppc_code_hash(code, end - start));
  std::error_code ec;
  std::filesystem::create_directories(g_directory, ec);
  const std::string path = g_directory + "/" + name;
  if (is_kept(start, code, end - start, pc - start)) return;
  if (std::FILE* f = std::fopen(path.c_str(), "wb")) {
    std::fwrite(code, 1, end - start, f);
    std::fclose(f);
  }
}
