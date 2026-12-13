/* arm64-linux.elf-misa77.cpp -- Misa77 decoder for the ARM64 stubs

   This file is part of the UPX executable compressor.
   See COPYING for license information.
 */

#include "decompressor_zoo/entropy_safe_dimpl.h"
#include "decompressor_zoo/heavy_safe_dimpl.h"
#include "decompressor_zoo/light_safe_dimpl.h"
#include "format.h"
#include "isa/lib_neon.h"

#include <cstddef>
#include <cstdint>
#include <new>

namespace std {
extern const nothrow_t nothrow;
const nothrow_t nothrow{};
} // namespace std

#if defined(UPX_MISA77_WIN64)
extern "C" void *misa77_virtual_alloc(void *, std::size_t, unsigned, unsigned);
extern "C" int misa77_virtual_free(void *, std::size_t, unsigned);

extern "C" void *memcpy(void *dst, const void *src, std::size_t size) noexcept {
    auto *out = static_cast<unsigned char *>(dst);
    auto *in = static_cast<const unsigned char *>(src);
    while (size--)
        *out++ = *in++;
    return dst;
}

extern "C" void *memset(void *dst, int value, std::size_t size) noexcept {
    auto *out = static_cast<unsigned char *>(dst);
    while (size--)
        *out++ = static_cast<unsigned char>(value);
    return dst;
}

static void *allocate(std::size_t size) noexcept {
    return misa77_virtual_alloc(nullptr, size, 0x3000 /* MEM_COMMIT | MEM_RESERVE */,
                                4 /* PAGE_READWRITE */);
}

static void release(void *ptr) noexcept {
    if (ptr)
        misa77_virtual_free(ptr, 0, 0x8000 /* MEM_RELEASE */);
}

void *operator new(std::size_t size, const std::nothrow_t &) noexcept { return allocate(size); }

void operator delete(void *ptr) noexcept { release(ptr); }
#else
extern "C" void *mmap(void *, std::size_t, int, int, int, long);
extern "C" int munmap(void *, std::size_t);

void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    size += 16;
    void *base = mmap(nullptr, size, 3 /* PROT_READ | PROT_WRITE */,
                      0x22 /* MAP_PRIVATE | MAP_ANONYMOUS */, -1, 0);
    if (reinterpret_cast<unsigned long>(base) >= -4095UL)
        return nullptr;
    *static_cast<std::size_t *>(base) = size;
    return static_cast<unsigned char *>(base) + 16;
}

void operator delete(void *ptr) noexcept {
    if (ptr) {
        auto *base = static_cast<unsigned char *>(ptr) - 16;
        munmap(base, *reinterpret_cast<std::size_t *>(base));
    }
}
#endif

extern "C" std::size_t upx_misa77_decompress(const unsigned char *src, std::size_t src_size,
                                            unsigned char *dst, std::size_t dst_size) {
    using namespace misa77;
    if (src_size < header_size)
        return 0;
    switch (src[7] & format_mask) {
    case format_light:
        return light_safe_dimpl<lib_neon>(src, src_size, dst, dst_size);
    case format_heavy:
        return heavy_safe_dimpl<lib_neon>(src, src_size, dst, dst_size);
    case format_entropy:
        return entropy_safe_dimpl<lib_neon>(src, src_size, dst, dst_size);
    default:
        return 0;
    }
}

#if defined(UPX_MISA77_WIN64)
extern "C" bool upx_misa77_win64(const unsigned char *src, std::size_t src_size, unsigned char *dst,
                                 std::size_t dst_size) {
    unsigned char *copy = nullptr;
    const auto s = reinterpret_cast<std::uintptr_t>(src);
    const auto d = reinterpret_cast<std::uintptr_t>(dst);
    if (s < d + dst_size && d < s + src_size) {
        copy = static_cast<unsigned char *>(allocate(src_size));
        if (!copy)
            return false;
        memcpy(copy, src, src_size);
        src = copy;
    }
    const std::size_t result = upx_misa77_decompress(src, src_size, dst, dst_size);
    release(copy);
    return result == dst_size;
}
#endif
