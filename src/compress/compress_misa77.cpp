/* compress_misa77.cpp -- EXPERIMENTAL glue for misa77

   This file is part of the UPX executable compressor.

   UPX and the UCL library are free software; you can redistribute them
   and/or modify them under the terms of the GNU General Public License as
   published by the Free Software Foundation; either version 2 of
   the License, or (at your option) any later version.
 */

#include "../util/system_headers.h"
#include <misa77/misa77.h>
#include "../conf.h"
#include "compress.h"
#include "../util/membuffer.h"
#include "../util/util.h"

#include <cstdint>
#include <cstdlib>

int upx_misa77_compress(const upx_bytep src, unsigned src_len, upx_bytep dst, unsigned *dst_len,
                        upx_callback_t *cb, int method, int level,
                        const upx_compress_config_t *cconf, upx_compress_result_t *cresult) {
    assert(method == M_MISA77);
    UNUSED(method);
    UNUSED(level);
    UNUSED(cb);
    UNUSED(cconf);
    UNUSED(cresult);

    long misa_level = 13;
    if (const char *value = getenv("UPX_MISA77_LEVEL")) {
        char *end = nullptr;
        misa_level = std::strtol(value, &end, 10);
        if (end == value || *end != '\0' || misa_level < 1 || misa_level > 13 ||
            !misa77::config::valid_level(static_cast<int>(misa_level)))
            return UPX_E_ERROR;
    }

    const misa77::config cfg(static_cast<int8_t>(misa_level));
    if (misa77::compress_bound(src_len, cfg) > *dst_len)
        return UPX_E_OUTPUT_OVERRUN;
    const uint64_t n = misa77::compress(src, src_len, dst, *dst_len, cfg);
    if (n == 0)
        return UPX_E_ERROR;
    *dst_len = static_cast<unsigned>(n);
    return UPX_E_OK;
}

int upx_misa77_decompress(const upx_bytep src, unsigned src_len, upx_bytep dst, unsigned *dst_len,
                          int method, const upx_compress_result_t *cresult) {
    assert(method == M_MISA77);
    UNUSED(method);
    UNUSED(cresult);

    const upx_ptraddr_t s = ptr_get_address(src);
    const upx_ptraddr_t d = ptr_get_address(dst);
    uint64_t n;
    // misa77's decoder requires disjoint input and output.
    if ((s >= d && s - d < *dst_len) || (s < d && d - s < src_len)) {
        MemBuffer copy(src_len);
        memcpy(raw_bytes(copy, src_len), src, src_len);
        n = misa77::decompress(raw_bytes(copy, src_len), src_len, dst, *dst_len);
    } else {
        n = misa77::decompress(src, src_len, dst, *dst_len);
    }
    if (n == 0)
        return UPX_E_ERROR;
    *dst_len = static_cast<unsigned>(n);
    return UPX_E_OK;
}

int upx_misa77_test_overlap(const upx_bytep buf, const upx_bytep tbuf, unsigned src_off,
                            unsigned src_len, unsigned *dst_len, int method,
                            const upx_compress_result_t *cresult) {
    assert(method == M_MISA77);
    MemBuffer b(src_off + src_len);
    memcpy(b + src_off, buf + src_off, src_len);
    const unsigned saved_dst_len = *dst_len;
    int r = upx_misa77_decompress(raw_index_bytes(b, src_off, src_len), src_len,
                                  raw_bytes(b, *dst_len), dst_len, method, cresult);
    if (r != UPX_E_OK || *dst_len != saved_dst_len)
        return UPX_E_ERROR;
    if (tbuf != nullptr && memcmp(tbuf, b, *dst_len) != 0)
        return UPX_E_ERROR;
    return UPX_E_OK;
}

TEST_CASE("upx_misa77_decompress") {
    constexpr unsigned input_len = 4096;
    byte input[input_len];
    byte compressed[input_len * 2];
    byte output[input_len * 2] = {};
    for (unsigned i = 0; i < input_len; i++)
        input[i] = static_cast<byte>(i % 61);

    const int levels[] = {3, 6, 13};
    for (const int level : levels) {
        const uint64_t n = misa77::compress(input, input_len, compressed, sizeof(compressed),
                                            misa77::config(static_cast<int8_t>(level)));
        REQUIRE(n > 0);
        REQUIRE(n < input_len);

        unsigned output_len = input_len;
        CHECK(upx_misa77_decompress(compressed, static_cast<unsigned>(n), output, &output_len,
                                    M_MISA77, nullptr) == UPX_E_OK);
        CHECK(output_len == input_len);
        CHECK(memcmp(output, input, input_len) == 0);

        const unsigned offset = input_len - static_cast<unsigned>(n / 2);
        memcpy(output + offset, compressed, static_cast<size_t>(n));
        output_len = input_len;
        CHECK(upx_misa77_decompress(output + offset, static_cast<unsigned>(n), output, &output_len,
                                    M_MISA77, nullptr) == UPX_E_OK);
        CHECK(output_len == input_len);
        CHECK(memcmp(output, input, input_len) == 0);
    }

    byte invalid[] = {0};
    unsigned output_len = input_len;
    CHECK(upx_misa77_decompress(invalid, sizeof(invalid), output, &output_len, M_MISA77, nullptr) ==
          UPX_E_ERROR);
}

/* vim:set ts=4 sw=4 et: */
