// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <tests/beman/transcode/wpt_legacy_vectors.hpp>
#include <catch2/catch_all.hpp>
#include <iterator>

namespace wpt = beman::transcoding::tests::wpt;

TEST_CASE("WPT legacy multibyte fixture inventory", "[wpt::legacy]") {
    REQUIRE(std::size(wpt::decode_gb_ranges) == 27);
    CHECK(std::size(wpt::decode_gbk_index) == 82);
    CHECK(std::size(wpt::decode_jis0212) == 4);
    CHECK(std::size(wpt::decode_shift_jis_replacement) == 1);
    CHECK(std::size(wpt::decode_shift_jis_sticky) == 2);
    CHECK(std::size(wpt::decode_big5_replacement) == 5);
    CHECK(std::size(wpt::decode_big5_sticky) == 2);
    CHECK(std::size(wpt::decode_euc_kr_replacement) == 3);
    CHECK(std::size(wpt::decode_euc_kr_sticky) == 2);
    CHECK(std::size(wpt::decode_euc_jp) == 11);
    CHECK(std::size(wpt::decode_euc_kr) == 8);
    CHECK(std::size(wpt::decode_big5) == 8);
    CHECK(std::size(wpt::decode_sjis_single) == 1);
    CHECK(std::size(wpt::encode_euc_jp) == 2);
    CHECK(std::size(wpt::encode_shift_jis) == 2);
    CHECK(std::size(wpt::encode_iso_2022_jp) == 64);
    CHECK(std::size(wpt::encode_iso_href) == 12);
    CHECK(wpt::decode_gb_ranges[1].expected == wpt::decode_gb_ranges[4].expected);
    CHECK(wpt::decode_gb_ranges[1].fatal == false);
    CHECK(wpt::decode_gb_ranges[4].fatal == true);
    CHECK_FALSE(wpt::decode_sjis_single[0].fatal.has_value());
}

#include <beman/transcode/whatwg/decode_view.hpp>

namespace web = beman::transcoding::whatwg;
using web::encoding;

namespace {
template <encoding C>
void check_decode(const wpt::LegacyDecode& row) {
    INFO(row.id);
    CAPTURE(row.input);
    std::vector<char32_t> text;
    for (auto cp : row.input | web::decode<C>)
        text.push_back(cp);
    CHECK(text == row.expected);

    text.clear();
    bool failed = false;
    for (auto cp : row.input | web::decode_or_error<C>) {
        failed |= !cp.has_value();
        text.push_back(cp.value_or(U'\uFFFD'));
    }
    CHECK(text == row.expected);
    if (row.fatal.has_value())
        CHECK(failed == *row.fatal);
}
} // namespace

TEST_CASE("WPT GB18030 and GBK version and ranges", "[wpt::legacy]") {
    for (const auto& row : wpt::decode_gb_ranges) {
        check_decode<encoding::gb18030>(row);
        check_decode<encoding::gbk>(row);
    }
    for (const auto& row : wpt::decode_gbk_index)
        check_decode<encoding::gbk>(row);
}
