#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "ppc_sem.h"

#if PPC_MIRRORED_RAM
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace {

constexpr uint64_t kSpan =
    0x100000000 + 8;  // an access at the last address stays inside
struct Mirror {
  uint64_t at, size, offset;  // in the span, and in the memory shown there
};
constexpr Mirror kMirrors[] = {
    {0, PPC_RAM_SIZE, 0},
    {PPC_MEM2, PPC_MEM2_SIZE, PPC_RAM_SIZE},
    {0x80000000, PPC_RAM_SIZE, 0},
    {0x80000000 + PPC_MEM2, PPC_MEM2_SIZE, PPC_RAM_SIZE},
    {0xC0000000, PPC_RAM_SIZE, 0},
    {0xC0000000 + PPC_MEM2, PPC_MEM2_SIZE, PPC_RAM_SIZE},
};

#ifdef _WIN32

uint8_t* g_span;

// The rest of the span takes memory page by page, as it is touched.
LONG CALLBACK touch(EXCEPTION_POINTERS* e) {
  const auto* what = e->ExceptionRecord;
  if (what->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
    return EXCEPTION_CONTINUE_SEARCH;
  const uint64_t at =
      what->ExceptionInformation[1] - reinterpret_cast<uint64_t>(g_span);
  return at < kSpan && VirtualAlloc(g_span + at, 1, MEM_COMMIT, PAGE_READWRITE)
             ? EXCEPTION_CONTINUE_EXECUTION
             : EXCEPTION_CONTINUE_SEARCH;
}

uint8_t* map_span() {
  constexpr uint64_t kReserved = (kSpan + 0xFFFF) & ~0xFFFFull;
  HANDLE memory =
      CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                         PPC_RAM_SIZE + PPC_MEM2_SIZE, nullptr);
  auto* base = static_cast<uint8_t*>(VirtualAlloc2(
      nullptr, nullptr, kReserved, MEM_RESERVE | MEM_RESERVE_PLACEHOLDER,
      PAGE_NOACCESS, nullptr, 0));
  bool ok = memory && base;
  uint64_t done =
      0;  // placeholders are cut from the start, each one then replaced
  auto cut = [&](uint64_t size) {
    return done + size == kReserved ||
           VirtualFree(base + done, size,
                       MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER);
  };
  auto blank = [&](uint64_t end) {
    const uint64_t size = end - done;
    ok = ok && (!size || (cut(size) &&
                          VirtualAlloc2(nullptr, base + done, size,
                                        MEM_RESERVE | MEM_REPLACE_PLACEHOLDER,
                                        PAGE_READWRITE, nullptr, 0)));
    done = end;
  };
  for (const Mirror& m : kMirrors) {
    blank(m.at);
    ok = ok && cut(m.size) &&
         MapViewOfFile3(memory, nullptr, base + m.at, m.offset, m.size,
                        MEM_REPLACE_PLACEHOLDER, PAGE_READWRITE, nullptr, 0);
    done += m.size;
  }
  blank(kReserved);
  g_span = base;
  AddVectoredExceptionHandler(1, touch);
  return ok ? base : nullptr;
}

#else

uint8_t* map_span() {
  char name[32];  // shared memory, to map it twice; its name goes at once
  std::snprintf(name, sizeof name, "/ppcram.%d.%p", int(getpid()),
                static_cast<void*>(name));
  const int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
  if (fd >= 0) shm_unlink(name);
  void* base = mmap(nullptr, kSpan, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
  bool ok = fd >= 0 && ftruncate(fd, PPC_RAM_SIZE + PPC_MEM2_SIZE) == 0 &&
            base != MAP_FAILED;
  for (const Mirror& m : kMirrors)
    ok = ok && mmap(static_cast<uint8_t*>(base) + m.at, m.size,
                    PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd,
                    off_t(m.offset)) != MAP_FAILED;
  if (fd >= 0) close(fd);
  return ok ? static_cast<uint8_t*>(base) : nullptr;
}

#endif

}  // namespace
#endif

extern "C" uint8_t* ppc_alloc_ram(uint8_t** l2c) {
#if PPC_MIRRORED_RAM
  uint8_t* const span = map_span();
  if (!span) {
    std::fputs("cannot map the game's memory\n", stderr);
    std::exit(1);
  }
  *l2c = span + PPC_L2C_BASE;
  return span;
#else
  *l2c = static_cast<uint8_t*>(std::calloc(PPC_L2C_SIZE, 1));
  return static_cast<uint8_t*>(std::calloc(PPC_RAM_SIZE, 1));
#endif
}

extern "C" void ppc_free_ram(uint8_t* ram) {
#if !PPC_MIRRORED_RAM
  std::free(ram);
#elif !defined(_WIN32)  // there, a game is a program: its end is enough
  munmap(ram, kSpan);
#endif
}

// `name` for recompiled code (PPC_RARE_CALL), over `name_c`, a normal C
// function. In assembly because Apple clang 17 miscompiles large preserve_all
// functions: it saves registers outside a frame of more than 504 bytes. The
// ones left to it below call nothing but such functions, so they hardly need a
// frame.
#if defined(__aarch64__) && __has_attribute(preserve_all)
#ifdef __APPLE__
#define ASM_NAME(name) "_" #name
#else
#define ASM_NAME(name) #name
#endif
#define RARE_CALL_OVER(name) \
  asm(".text\n.p2align 2\n.globl " ASM_NAME(name) "\n" ASM_NAME(name) ":\n"                         \
      "stp x29, x30, [sp, #-464]!\nmov x29, sp\n"                                                  \
      "stp x9, x10, [sp, #16]\nstp x11, x12, [sp, #32]\nstp x13, x14, [sp, #48]\nstr x15, [sp, #64]\n" \
      "stp q8, q9, [sp, #80]\nstp q10, q11, [sp, #112]\nstp q12, q13, [sp, #144]\n"                \
      "stp q14, q15, [sp, #176]\nstp q16, q17, [sp, #208]\nstp q18, q19, [sp, #240]\n"             \
      "stp q20, q21, [sp, #272]\nstp q22, q23, [sp, #304]\nstp q24, q25, [sp, #336]\n"             \
      "stp q26, q27, [sp, #368]\nstp q28, q29, [sp, #400]\nstp q30, q31, [sp, #432]\n"             \
      "bl " ASM_NAME(name##_c) "\n"                                                                \
      "ldp x9, x10, [sp, #16]\nldp x11, x12, [sp, #32]\nldp x13, x14, [sp, #48]\nldr x15, [sp, #64]\n" \
      "ldp q8, q9, [sp, #80]\nldp q10, q11, [sp, #112]\nldp q12, q13, [sp, #144]\n"                \
      "ldp q14, q15, [sp, #176]\nldp q16, q17, [sp, #208]\nldp q18, q19, [sp, #240]\n"             \
      "ldp q20, q21, [sp, #272]\nldp q22, q23, [sp, #304]\nldp q24, q25, [sp, #336]\n"             \
      "ldp q26, q27, [sp, #368]\nldp q28, q29, [sp, #400]\nldp q30, q31, [sp, #432]\n"             \
      "ldp x29, x30, [sp], #464\nret\n")
#define RARE_CALL_BODY(name) name##_c
#else
#define RARE_CALL_OVER(name)
#define RARE_CALL_BODY(name) name
#endif

namespace {

// Whether `ea` can be reached from s->ram as it is: neither uncached nor a
// register.
inline bool is_direct(uint32_t ea) {
  return PPC_MIRRORED_RAM &&
         (!(ea & 0x40000000) || ea >> 28 == PPC_L2C_BASE >> 28 ||
          (ea >= PPC_VM_BASE && ea < 0x80000000));
}

template <int kSize>
inline uint32_t load_direct(const PPCState* s, uint32_t ea) {
  uint32_t v = 0;
  std::memcpy(&v, s->ram + ea, kSize);
  return __builtin_bswap32(v) >> (32 - 8 * kSize);
}

}  // namespace

extern "C" PPC_RARE_CALL uint32_t ppc_read_elsewhere(PPCState* s, uint32_t ea,
                                                     int size);
RARE_CALL_OVER(ppc_read_elsewhere);
extern "C" [[gnu::used]] uint32_t RARE_CALL_BODY(ppc_read_elsewhere)(
    PPCState* s, uint32_t ea, int size) {
  uint8_t* p = ppc_ram_ptr(s, ea, (uint32_t)size);  // through its uncached view
  if (!p) p = ppc_other_ptr(s, ea, (uint32_t)size);
  if (p) {
    uint32_t v = 0;
    for (int i = 0; i < size; ++i) v = (v << 8) | p[i];
    return v;
  }
  return s->host && s->host->mmio_read ? s->host->mmio_read(s, ea, size) : 0;
}

// Some games keep much of their data in the SDK's virtual memory (Super Mario
// Strikers): no register saved for it.
extern "C" PPC_RARE_CALL uint32_t ppc_read_slow(PPCState* s, uint32_t ea,
                                                int size) {
  if (!is_direct(ea)) return ppc_read_elsewhere(s, ea, size);
  return size == 1   ? load_direct<1>(s, ea)
         : size == 2 ? load_direct<2>(s, ea)
                     : load_direct<4>(s, ea);
}

extern "C" PPC_RARE_CALL void ppc_write_elsewhere(PPCState* s, uint32_t ea,
                                                  uint32_t v, int size);
RARE_CALL_OVER(ppc_write_elsewhere);
extern "C" [[gnu::used]] void RARE_CALL_BODY(ppc_write_elsewhere)(PPCState* s,
                                                                  uint32_t ea,
                                                                  uint32_t v,
                                                                  int size) {
  uint8_t* p = ppc_ram_ptr(s, ea, (uint32_t)size);  // through its uncached view
  if (!p) p = ppc_other_ptr(s, ea, (uint32_t)size);
  if (p) {
    for (int i = size - 1; i >= 0; --i, v >>= 8) p[i] = (uint8_t)v;
    return;
  }
  if (s->host && s->host->mmio_write) s->host->mmio_write(s, ea, v, size);
}

extern "C" PPC_RARE_CALL void ppc_rare_pipe_burst(PPCPipe* pipe);
RARE_CALL_OVER(ppc_rare_pipe_burst);
extern "C" [[gnu::used]] void RARE_CALL_BODY(ppc_rare_pipe_burst)(
    PPCPipe* pipe) {
  pipe->burst(pipe->user);
}

namespace {

template <int kSize>
inline void store_direct(PPCState* s, uint32_t ea, uint32_t v) {
  v = __builtin_bswap32(v << (32 - 8 * kSize));
  std::memcpy(s->ram + ea, &v, kSize);
}

// Most writes only add to the GX pipe, or go to the locked cache (video
// decoders) or virtual memory: these paths call nothing, hence save no
// register.
template <int kSize>
inline PPC_RARE_CALL void write_slow(PPCState* s, uint32_t ea, uint32_t v) {
  if (is_direct(ea)) return store_direct<kSize>(s, ea, v);
  if ((ea & 0xFFFFF000) != PPC_PIPE_BASE || !s->pipe)
    return ppc_write_elsewhere(s, ea, v, kSize);
  if (ppc_pipe_append(s->pipe, v, kSize)) ppc_rare_pipe_burst(s->pipe);
}

}  // namespace

extern "C" PPC_RARE_CALL void ppc_write_slow8(PPCState* s, uint32_t ea,
                                              uint32_t v) {
  write_slow<1>(s, ea, v);
}
extern "C" PPC_RARE_CALL void ppc_write_slow16(PPCState* s, uint32_t ea,
                                               uint32_t v) {
  write_slow<2>(s, ea, v);
}
extern "C" PPC_RARE_CALL void ppc_write_slow32(PPCState* s, uint32_t ea,
                                               uint32_t v) {
  write_slow<4>(s, ea, v);
}

extern "C" double ppc_single_to_double(uint32_t v) {
  return ppc_bits_f64(ppc_single_to_double_bits(v));
}
extern "C" uint32_t ppc_double_to_single(double d) {
  return ppc_double_to_single_bits(ppc_f64_bits(d));
}

extern "C" PPC_RARE_CALL ppc_v2d ppc_psq_load_elsewhere(PPCState* s,
                                                        uint32_t ea,
                                                        uint32_t wbit,
                                                        uint32_t gqr);
RARE_CALL_OVER(ppc_psq_load_elsewhere);
extern "C" [[gnu::used]] ppc_v2d RARE_CALL_BODY(ppc_psq_load_elsewhere)(
    PPCState* s, uint32_t ea, uint32_t wbit, uint32_t gqr) {
  const uint32_t type = (gqr >> 16) & 7, scale = (gqr >> 24) & 0x3F;
  const double first = ppc_dequantize(s, ea, type, scale);
  return {
      first,
      wbit ? 1.0 : ppc_dequantize(s, ea + ppc_quant_size(type), type, scale)};
}

typedef int32_t ppc_v2w __attribute__((vector_size(8)));

// Integers in memory, the usual case.
extern "C" PPC_RARE_CALL ppc_v2d ppc_psq_load_slow(PPCState* s, uint32_t ea,
                                                   uint32_t wbit,
                                                   uint32_t gqr) {
  const uint32_t type = (gqr >> 16) & 7, scale = (gqr >> 24) & 0x3F;
  if (type < 4 || !is_direct(ea))
    return ppc_psq_load_elsewhere(s, ea, wbit, gqr);
  // Both at once, extended to 32 bits: the slots then convert the same way.
  const bool bytes = type == 4 || type == 6;
  const uint32_t shift = bytes ? 24 : 16;
  uint32_t raw = load_direct<2>(s, ea) << 16;  // the first on top
  if (!bytes && !wbit) raw |= load_direct<2>(s, ea + 2);
  const uint32_t top[2] = {raw, raw << (32 - shift)};
  const ppc_v2w slots =
      type >= 6 ? ppc_v2w{int32_t(top[0]) >> shift, int32_t(top[1]) >> shift}
                : ppc_v2w{int32_t(top[0] >> shift), int32_t(top[1] >> shift)};
  const double unit = ppc_pow2(-(int32_t(scale << 26) >> 26));
  const ppc_v2d v = __builtin_convertvector(slots, ppc_v2d) * unit;
  return wbit ? ppc_v2d{v[0], 1.0} : v;
}

extern "C" PPC_RARE_CALL void ppc_psq_store_elsewhere(PPCState* s, uint32_t ea,
                                                      ppc_v2d v, uint32_t wbit,
                                                      uint32_t gqr);
RARE_CALL_OVER(ppc_psq_store_elsewhere);
extern "C" [[gnu::used]] void RARE_CALL_BODY(ppc_psq_store_elsewhere)(
    PPCState* s, uint32_t ea, ppc_v2d v, uint32_t wbit, uint32_t gqr) {
  const uint32_t type = gqr & 7, scale = (gqr >> 8) & 0x3F;
  ppc_quantize(s, ea, v[0], type, scale);
  if (!wbit) ppc_quantize(s, ea + ppc_quant_size(type), v[1], type, scale);
}

extern "C" PPC_RARE_CALL void ppc_psq_store_slow(PPCState* s, uint32_t ea,
                                                 ppc_v2d v, uint32_t wbit,
                                                 uint32_t gqr) {
  const uint32_t type = gqr & 7, scale = (gqr >> 8) & 0x3F;
  if (type >= 4 && is_direct(ea)) {
    // Both slots at once, as ppc_quantized does one.
    static constexpr double kLow[4] = {0, 0, -128, -32768},
                            kHigh[4] = {255, 65535, 127, 32767};
    const ppc_v2d low = ppc_v2d{} + kLow[type & 3],
                  high = ppc_v2d{} + kHigh[type & 3];
    ppc_v2d scaled = v * ppc_pow2(int32_t(scale << 26) >> 26);
    scaled = (ppc_v2d)((ppc_v2i)scaled & (scaled == scaled));  // NaN gives 0
    scaled = scaled < low ? low : scaled;
    scaled = scaled > high ? high : scaled;
    const ppc_v2w raw = __builtin_convertvector(scaled, ppc_v2w);
    if (type == 5 || type == 7) {
      store_direct<2>(s, ea, raw[0]);
      if (!wbit) store_direct<2>(s, ea + 2, raw[1]);
    } else {
      store_direct<1>(s, ea, raw[0]);
      if (!wbit) store_direct<1>(s, ea + 1, raw[1]);
    }
    return;
  }
  const ppc_v2f f = __builtin_convertvector(v, ppc_v2f);
  if (!wbit && type < 4 && f[0] == v[0] && f[1] == v[1]) {  // matrices
    if (is_direct(ea)) {  // in the locked cache
      const ppc_v8b b = ppc_bswap2((ppc_v8b)f);
      std::memcpy(s->ram + ea, &b, 8);
      return;
    }
    if (s->pipe && (ea & 0xFFFFF000) == PPC_PIPE_BASE) {  // sent to the GPU
      for (int i = 0; i < 2; ++i)
        if (ppc_pipe_append(s->pipe, ppc_f32_bits(f[i]), 4))
          ppc_rare_pipe_burst(s->pipe);
      return;
    }
  }
  ppc_psq_store_elsewhere(s, ea, v, wbit, gqr);
}
