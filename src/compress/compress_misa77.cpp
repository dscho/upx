/* compress_misa77.cpp -- Misa77 host codec glue

   This file is part of the UPX executable compressor.
   See COPYING for license information.
 */

#include "../util/system_headers.h"
#if WITH_MISA77
#include <misa77/misa77.h>
#endif
#include "../conf.h"

#if WITH_MISA77
#include "compress.h"
#include "../util/membuffer.h"

// UPX levels 1..6 select Misa77's LZ levels 1..6, 7..9 its LZ + entropy levels 11..13.
static int8_t misa77_level(int level) {
    if (level <= 6)
        return int8_t(level);
    return int8_t(UPX_MIN(level, 9) + 4);
}

int upx_misa77_compress(const upx_bytep src, unsigned src_len, upx_bytep dst, unsigned *dst_len,
                        upx_callback_t *cb, int method, int level,
                        const upx_compress_config_t *cconf, upx_compress_result_t *cresult) {
    assert(method == M_MISA77);
    assert(level > 0);
    UNUSED(cb);
    UNUSED(cconf);
    UNUSED(cresult);

    const misa77::config config(misa77_level(level));
    if (misa77::compress_bound(src_len, config) > *dst_len)
        return UPX_E_OUTPUT_OVERRUN;
    const uint64_t n = misa77::compress(src, src_len, dst, *dst_len, config);
    if (n == 0)
        return UPX_E_ERROR;
    *dst_len = unsigned(n);
    return UPX_E_OK;
}

int upx_misa77_decompress(const upx_bytep src, unsigned src_len, upx_bytep dst, unsigned *dst_len,
                          int method, const upx_compress_result_t *cresult) {
    assert(method == M_MISA77);
    UNUSED(method);
    UNUSED(cresult);

    // Misa77 cannot decompress in place.
    const upx_ptraddr_t s = ptr_get_address(src);
    const upx_ptraddr_t d = ptr_get_address(dst);
    const byte *input = src;
    MemBuffer copy;
    if (s < d + *dst_len && d < s + src_len) {
        copy.alloc(src_len);
        memcpy(copy, src, src_len);
        input = copy;
    }
    const uint64_t n = misa77::decompress(input, src_len, dst, *dst_len);
    if (n == 0)
        return UPX_E_ERROR;
    *dst_len = unsigned(n);
    return UPX_E_OK;
}

/*************************************************************************
// test_overlap - see <ucl/ucl.h> for semantics
**************************************************************************/

int upx_misa77_test_overlap(const upx_bytep buf, const upx_bytep tbuf, unsigned src_off,
                            unsigned src_len, unsigned *dst_len, int method,
                            const upx_compress_result_t *cresult) {
    assert(method == M_MISA77);
    const unsigned saved_dst_len = *dst_len;
    MemBuffer dst(*dst_len);
    int r = upx_misa77_decompress(buf + src_off, src_len, dst, dst_len, method, cresult);
    if (r != UPX_E_OK)
        return r;
    if (*dst_len != saved_dst_len || (tbuf != nullptr && memcmp(tbuf, dst, *dst_len) != 0))
        return UPX_E_ERROR;
    return UPX_E_OK;
}

/*************************************************************************
// doctest checks
**************************************************************************/

TEST_CASE("upx_misa77") {
    constexpr unsigned input_len = 4096;
    byte input[input_len];
    byte buf[input_len * 3];
    for (unsigned i = 0; i < input_len; ++i)
        input[i] = byte(i % 61);

    CHECK(misa77_level(1) == 1);
    CHECK(misa77_level(6) == 6);
    CHECK(misa77_level(7) == 11);
    CHECK(misa77_level(9) == 13);
    CHECK(misa77_level(10) == 13);

    for (int level : {1, 6, 7, 10}) {
        upx_compress_result_t cresult;
        unsigned c_len = input_len * 2;
        REQUIRE(upx_misa77_compress(input, input_len, buf + input_len, &c_len, nullptr, M_MISA77,
                                    level, nullptr, &cresult) == UPX_E_OK);
        REQUIRE(c_len < input_len);

        unsigned d_len = input_len;
        CHECK(upx_misa77_decompress(buf + input_len, c_len, buf, &d_len, M_MISA77, nullptr) ==
              UPX_E_OK);
        CHECK(d_len == input_len);
        CHECK(memcmp(buf, input, input_len) == 0);

        // overlapping input and output are decoded from a copy
        const unsigned overlap_off = input_len - c_len / 2;
        memmove(buf + overlap_off, buf + input_len, c_len);
        d_len = input_len;
        CHECK(upx_misa77_test_overlap(buf, input, overlap_off, c_len, &d_len, M_MISA77, nullptr) ==
              UPX_E_OK);
        CHECK(d_len == input_len);

        d_len = input_len;
        CHECK(upx_misa77_decompress(buf + overlap_off, c_len, buf, &d_len, M_MISA77, nullptr) ==
              UPX_E_OK);
        CHECK(d_len == input_len);
        CHECK(memcmp(buf, input, input_len) == 0);
    }
}
#endif
