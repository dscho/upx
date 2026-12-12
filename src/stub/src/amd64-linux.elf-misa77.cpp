/* amd64-linux.elf-misa77.cpp -- Misa77 decoder for the Linux x86-64 stub

   This file is part of the UPX executable compressor.
   See COPYING for license information.

   The stub has no libc, so this file supplies what the unmodified
   Misa77 decoder needs from it.
 */

#include "decompressor_zoo/entropy_safe_dimpl.h"
#include "decompressor_zoo/heavy_safe_dimpl.h"
#include "decompressor_zoo/light_safe_dimpl.h"
#include "format.h"
#include "isa/lib_sse2.h"

#include <cstddef>
#include <cstdint>
#include <new>

extern "C" void *memcpy(void *dst, const void *src, size_t size) noexcept {
    void *result = dst;
    asm volatile("rep movsb" : "+D"(dst), "+S"(src), "+c"(size) : : "memory");
    return result;
}

extern "C" int __popcountdi2(uint64_t value) {
    value -= (value >> 1) & 0x5555555555555555ull;
    value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
    value = (value + (value >> 4)) & 0x0f0f0f0f0f0f0f0full;
    return (value * 0x0101010101010101ull) >> 56;
}

static long sys(long nr, long a, long b, long c = 0, long d = 0, long e = -1, long f = 0) {
    register long r10 asm("r10") = d, r8 asm("r8") = e, r9 asm("r9") = f;
    asm volatile("syscall"
                 : "+a"(nr)
                 : "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
                 : "rcx", "r11", "memory");
    return nr;
}

// Normally provided by libstdc++, which the stub does not link.
namespace std {
extern const nothrow_t nothrow;
const nothrow_t nothrow{};
} // namespace std

// The entropy decoder allocates its scratch space with these replaceable
// allocation functions (C++ [replacement.functions]). Take it straight from
// mmap and keep the mapping size in a 16-byte header for munmap.
void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    size += 16;
    const long p = sys(9 /* mmap */, 0, long(size), 3 /* PROT_READ|PROT_WRITE */,
                       0x22 /* MAP_PRIVATE|MAP_ANONYMOUS */);
    if ((unsigned long) p > -4096UL)
        return nullptr;
    *reinterpret_cast<std::size_t *>(p) = size;
    return reinterpret_cast<char *>(p) + 16;
}

void operator delete(void *ptr) noexcept {
    if (ptr == nullptr)
        return;
    char *base = static_cast<char *>(ptr) - 16;
    sys(11 /* munmap */, long(base), long(*reinterpret_cast<std::size_t *>(base)));
}

extern "C" size_t upx_misa77_decompress(const unsigned char *src, size_t src_size,
                                        unsigned char *dst, size_t dst_cap) {
    using namespace misa77;

    if (src_size < header_size)
        return 0;
    switch (src[7] & format_mask) {
    case format_light:
        return size_t(light_safe_dimpl<lib_sse2>(src, src_size, dst, dst_cap));
    case format_heavy:
        return size_t(heavy_safe_dimpl<lib_sse2>(src, src_size, dst, dst_cap));
    case format_entropy:
        return size_t(entropy_safe_dimpl<lib_sse2>(src, src_size, dst, dst_cap));
    default:
        return 0;
    }
}
