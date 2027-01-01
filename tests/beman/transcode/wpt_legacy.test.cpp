// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/transcode/whatwg/decode_view.hpp>
#include <beman/transcode/whatwg/encode_view.hpp>
#include <algorithm>
#include <tests/beman/transcode/wpt_legacy_vectors.hpp>
#include <catch2/catch_all.hpp>
#include <iterator>
#include <sstream>
#include <expected>
#include <ranges>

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

TEST_CASE("WPT legacy decoder ASCII recovery", "[wpt::legacy]") {
    for (const auto& row : wpt::decode_shift_jis_replacement)
        check_decode<encoding::shift_jis>(row);
    for (const auto& row : wpt::decode_shift_jis_sticky)
        check_decode<encoding::shift_jis>(row);
    for (const auto& row : wpt::decode_euc_kr_replacement)
        check_decode<encoding::euc_kr>(row);
    for (const auto& row : wpt::decode_euc_kr_sticky)
        check_decode<encoding::euc_kr>(row);
    for (const auto& row : wpt::decode_euc_kr)
        check_decode<encoding::euc_kr>(row);
    for (const auto& row : wpt::decode_euc_jp)
        check_decode<encoding::euc_jp>(row);
    for (const auto& row : wpt::decode_jis0212)
        check_decode<encoding::euc_jp>(row);
    for (const auto& row : wpt::decode_big5_replacement)
        check_decode<encoding::big5>(row);
    for (const auto& row : wpt::decode_big5_sticky)
        check_decode<encoding::big5>(row);
    for (const auto& row : wpt::decode_big5)
        check_decode<encoding::big5>(row);
}

TEST_CASE("WPT Shift_JIS recovery on a single pass", "[wpt::legacy]") {
    const auto&        bytes = wpt::decode_shift_jis_sticky[1].input;
    std::istringstream stream(std::string(bytes.begin(), bytes.end()));
    auto input   = std::ranges::subrange(std::istreambuf_iterator<char>{stream}, std::istreambuf_iterator<char>{});
    auto decoded = input | web::decode_or_error<encoding::shift_jis>;
    auto it      = decoded.begin();
    REQUIRE(it != decoded.end());
    CHECK(*it == std::unexpected(web::error::invalid_byte));
    REQUIRE(++it != decoded.end());
    CHECK(*it == U':');
    REQUIRE(++it != decoded.end());
    CHECK(*it == std::unexpected(web::error::truncated_sequence));
    CHECK(++it == decoded.end());
}

namespace {
template <encoding C>
void check_encode(const wpt::LegacyEncode& row) {
    INFO(row.id);
    std::vector<int> reported;
    for (auto item : row.input | web::encode_or_error<C>) {
        if (!item)
            CHECK(item.error() == web::error::unmapped_codepoint);
        reported.push_back(item ? static_cast<unsigned char>(*item) : -1);
    }
    CHECK(reported == row.expected);
    std::vector<int> bytes;
    for (auto byte : row.input | web::encode<C>)
        bytes.push_back(static_cast<unsigned char>(byte));
    auto expected = row.expected;
    std::ranges::replace(expected, -1, static_cast<int>('?'));
    CHECK(bytes == expected);
}
} // namespace

TEST_CASE("WPT Shift_JIS and EUC-JP mappings", "[wpt::legacy]") {
    for (const auto& row : wpt::decode_sjis_single)
        check_decode<encoding::shift_jis>(row);
    for (const auto& row : wpt::encode_shift_jis)
        check_encode<encoding::shift_jis>(row);
    for (const auto& row : wpt::encode_euc_jp)
        check_encode<encoding::euc_jp>(row);
}

TEST_CASE("WPT ISO-2022-JP mappings and control errors", "[wpt::legacy]") {
    for (const auto& row : wpt::encode_iso_2022_jp)
        check_encode<encoding::iso_2022_jp>(row);
    for (const auto& row : wpt::encode_iso_href) {
        INFO(row.id);
        auto first = std::ranges::find(row.expected, -1);
        if (first == row.expected.end()) {
            check_encode<encoding::iso_2022_jp>(row);
            continue;
        }
        // WPT emits an HTML reference for each error. Our replacement
        // policy returns to ASCII with the first '?' even in Roman mode.
        auto                   replacement = row.expected;
        const std::vector<int> reset{0x1B, 0x28, 0x42};
        if (row.input.front() == 0x203E) {
            REQUIRE(replacement.size() >= reset.size());
            REQUIRE(std::equal(reset.rbegin(), reset.rend(), replacement.rbegin()));
            replacement.resize(replacement.size() - reset.size());
            replacement.insert(std::ranges::find(replacement, -1), reset.begin(), reset.end());
        }
        auto reported = replacement;
        // Reporting yields just the error for that scalar, including when
        // the reset would have been part of its replacement bytes.
        if (auto pos = std::ranges::search(reported, reset); !pos.empty())
            reported.erase(pos.begin(), pos.end());
        std::ranges::replace(replacement, -1, static_cast<int>('?'));
        std::vector<int> actual;
        for (auto b : row.input | web::encode<encoding::iso_2022_jp>)
            actual.push_back(static_cast<unsigned char>(b));
        CHECK(actual == replacement);
        actual.clear();
        for (auto item : row.input | web::encode_or_error<encoding::iso_2022_jp>) {
            if (!item)
                CHECK(item.error() == web::error::unmapped_codepoint);
            actual.push_back(item ? static_cast<unsigned char>(*item) : -1);
        }
        CHECK(actual == reported);
    }
}

TEST_CASE("WPT ISO-2022-JP Katakana flush returns to ASCII once", "[wpt::legacy]") {
    web::encoder<encoding::iso_2022_jp> encoder;
    auto                                result = encoder.encode_one(U'\uFF61');
    CHECK_FALSE(result.is_error);
    const auto reset = encoder.flush();
    REQUIRE(reset.has_value());
    REQUIRE(reset->count == 3);
    CHECK(reset->bytes[0] == 0x1B);
    CHECK(reset->bytes[1] == 0x28);
    CHECK(reset->bytes[2] == 0x42);
    CHECK_FALSE(encoder.flush().has_value());
}
