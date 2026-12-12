/* compress_misa77.cpp -- Misa77 host codec tests

   This file is part of the UPX executable compressor.
   See COPYING for license information.
 */

#include "../util/system_headers.h"
#if WITH_MISA77
#include <misa77/misa77.h>
#endif
#include "../conf.h"

#if WITH_MISA77
TEST_CASE("compress_misa77") {
    constexpr unsigned input_len = 4096;
    byte input[input_len];
    byte compressed[input_len * 2];
    byte output[input_len];
    for (unsigned i = 0; i < input_len; ++i)
        input[i] = static_cast<byte>(i % 61);

    for (int8_t level : {3, 6, 13}) {
        const misa77::config config(level);
        REQUIRE(misa77::compress_bound(input_len, config) <= sizeof(compressed));
        const auto size =
            misa77::compress(input, input_len, compressed, sizeof(compressed), config);
        REQUIRE(size > 0);
        REQUIRE(size < input_len);
        REQUIRE(misa77::decompress(compressed, size, output, sizeof(output)) == input_len);
        CHECK(memcmp(input, output, input_len) == 0);
    }
}
#endif
