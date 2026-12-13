/* arm64-linux.elf-misa77.cpp -- Misa77 decoder for the Linux ARM64 stub

   This file is part of the UPX executable compressor.
   See COPYING for license information.
 */

#include "decompressor_zoo/entropy_safe_dimpl.h"
#include "decompressor_zoo/heavy_safe_dimpl.h"
#include "decompressor_zoo/light_safe_dimpl.h"
#include "format.h"
#include "isa/lib_neon.h"

#include <cstddef>
#include <new>

extern "C" void *mmap(void *, std::size_t, int, int, int, long);
extern "C" int munmap(void *, std::size_t);

namespace std {
extern const nothrow_t nothrow;
const nothrow_t nothrow{};
} // namespace std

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
