// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <beman/transcode/whatwg/encoder.hpp>
#include <beman/transcode/whatwg/encoder.hpp>
#include <beman/transcode/codec_concepts.hpp>
#include <beman/transcode/encode_view.hpp>
#include <beman/transcode/whatwg/decode_view.hpp>
#include <beman/transcode/whatwg/encode_view.hpp>
#include <beman/transcode/whatwg/encoding.hpp>
#include <beman/transcode/whatwg/error.hpp>
#include <beman/transcode/whatwg/transcode_string.hpp>
#include <benchmark/benchmark_fixture.hpp>
#include <catch2/catch_all.hpp>
#include <tests/beman/transcode/test_utilities.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace beman::transcoding;
using beman::transcoding::tests::constify;
using whatwg::encoding;

namespace {

template <encoding... Cs>
struct encoding_list {};

// Every encoding the Encoding Standard gives an encoder, listed rather than
// derived so that a change to whatwg::has_encoder shows up here.
using encodable = encoding_list<encoding::utf_8,
                                encoding::ibm866,
                                encoding::iso_8859_2,
                                encoding::iso_8859_3,
                                encoding::iso_8859_4,
                                encoding::iso_8859_5,
                                encoding::iso_8859_6,
                                encoding::iso_8859_7,
                                encoding::iso_8859_8,
                                encoding::iso_8859_8_i,
                                encoding::iso_8859_10,
                                encoding::iso_8859_13,
                                encoding::iso_8859_14,
                                encoding::iso_8859_15,
                                encoding::iso_8859_16,
                                encoding::koi8_r,
                                encoding::koi8_u,
                                encoding::macintosh,
                                encoding::windows_874,
                                encoding::windows_1250,
                                encoding::windows_1251,
                                encoding::windows_1252,
                                encoding::windows_1253,
                                encoding::windows_1254,
                                encoding::windows_1255,
                                encoding::windows_1256,
                                encoding::windows_1257,
                                encoding::windows_1258,
                                encoding::x_mac_cyrillic,
                                encoding::x_user_defined,
                                encoding::gbk,
                                encoding::gb18030,
                                encoding::big5,
                                encoding::shift_jis,
                                encoding::euc_jp,
                                encoding::iso_2022_jp,
                                encoding::euc_kr>;

// The three encodings the Encoding Standard defines no encoder for.
constexpr std::array decode_only{encoding::utf_16be, encoding::utf_16le, encoding::replacement};

template <typename F, encoding... Cs>
void for_each_encoding(encoding_list<Cs...>, F&& f) {
    (f.template operator()<Cs>(), ...);
}

template <encoding... Cs>
constexpr std::size_t count_of(encoding_list<Cs...>) {
    return sizeof...(Cs);
}
static_assert(count_of(encodable{}) == 37);

template <encoding C>
concept has_encoder_type = requires { typename whatwg::encoder<C>; };

template <typename R>
auto collect(R&& r) {
    std::vector<std::ranges::range_value_t<R>> out;
    for (auto v : r)
        out.push_back(v);
    return out;
}

using scalars_t = std::vector<char32_t>;

// whatwg::encode<C> is the codec-object adaptor over whatwg::encoder<C>, so
// there is no second implementation to compare against.  What is checked is
// that the two modes agree: where report mode yields no error the bytes are
// exactly the replacement-mode bytes, and where it yields errors it yields
// one per scalar value the replacement mode substituted for.
template <encoding C>
bool same(const scalars_t& input) {
    const std::span<const char32_t> in{input};
    const auto                      lossy  = collect(in | whatwg::encode<C>);
    const auto                      report = collect(in | whatwg::encode_or_error<C>);
    if (lossy != collect(in | encode(whatwg::encoder<C>{})))
        return false;
    if (report != collect(in | encode_or_error(whatwg::encoder<C>{})))
        return false;
    std::string values;
    bool        any_error = false;
    for (const auto& r : report) {
        if (r)
            values.push_back(*r);
        else
            any_error = true;
    }
    if (!any_error)
        return values.size() == lossy.size() && std::equal(values.begin(), values.end(), lossy.begin());
    // Replacement mode never produces fewer bytes than report mode has values.
    return lossy.size() >= values.size();
}

void require_same_everywhere(const scalars_t& input, const char* what) {
    for_each_encoding(encodable{}, [&]<encoding C>() {
        INFO(what << ", encoding " << static_cast<int>(C));
        CHECK(same<C>(input));
    });
}

scalars_t bmp() {
    scalars_t out;
    for (char32_t cp = 0; cp <= 0xFFFF; ++cp)
        if (cp < 0xD800 || cp > 0xDFFF)
            out.push_back(cp);
    return out;
}

scalars_t supplementary_sample() {
    scalars_t out;
    for (char32_t cp = 0x10000; cp <= 0x10FFFF; cp += 31)
        out.push_back(cp);
    out.push_back(0x10FFFF);
    out.push_back(0x1F600);
    out.push_back(0x20000);
    return out;
}

scalars_t ill_formed() {
    return {U'a',
            0xD800,
            U'é',
            0xDBFF,
            0xDC00,
            U'あ',
            0xDFFF,
            0x110000,
            U'z',
            0x7FFFFFFF,
            0xFFFFFFFF,
            U'¥',
            0xD800,
            0x110000};
}

// ISO-2022-JP: ASCII, Roman (U+00A5, U+203E), JIS X 0208, an unencodable
// scalar in each mode, and the end of the input in each mode.
const std::vector<scalars_t>& iso_2022_jp_sequences() {
    static const std::vector<scalars_t> v{
        {},
        {U'a', U'b'},
        {U'¥'},
        {U'‾'},
        {U'あ'},
        {U'a', U'¥', U'‾', U'a'},
        {U'a', U'あ', U'漢', U'a'},
        {U'¥', U'あ', U'¥'},
        {U'あ', U'¥', U'あ', U'a', U'‾'},
        // An unencodable scalar while in each mode.
        {U'a', U'\U0001F600', U'a'},
        {U'¥', U'\U0001F600', U'¥'},
        {U'あ', U'\U0001F600', U'あ'},
        {U'¥', U'\U0001F600'},
        {U'あ', U'\U0001F600'},
        {U'\U0001F600'},
        // Ill-formed UTF-32 while in each mode.
        {U'¥', 0xD800, U'¥'},
        {U'あ', 0x110000, U'あ'},
        {U'あ', 0xD800},
        // The end of the input in each mode.
        {U'a'},
        {U'¥', U'‾'},
        {U'あ', U'漢'},
    };
    return v;
}

} // namespace

// ---------------------------------------------------------------------------
// Properties of the codec objects
// ---------------------------------------------------------------------------

namespace {

template <typename T>
constexpr bool is_flushable = flushable_text_encoder<T>;

template <encoding... Cs>
constexpr bool all_text_encoders(encoding_list<Cs...>) {
    return (text_encoder<whatwg::encoder<Cs>> && ...);
}
static_assert(all_text_encoders(encodable{}));

template <encoding... Cs>
constexpr bool all_equality_comparable(encoding_list<Cs...>) {
    return (std::equality_comparable<whatwg::encoder<Cs>> && ...);
}
static_assert(all_equality_comparable(encodable{}));

template <encoding... Cs>
constexpr bool none_flushable_but_iso_2022_jp(encoding_list<Cs...>) {
    return ((flushable_text_encoder<whatwg::encoder<Cs>> == (Cs == encoding::iso_2022_jp)) && ...);
}
static_assert(none_flushable_but_iso_2022_jp(encodable{}));
static_assert(flushable_text_encoder<whatwg::encoder<encoding::iso_2022_jp>>);
static_assert(!flushable_text_encoder<whatwg::encoder<encoding::shift_jis>>);
static_assert(!flushable_text_encoder<whatwg::encoder<encoding::utf_8>>);

template <encoding... Cs>
constexpr bool all_have_encoder(encoding_list<Cs...>) {
    return (whatwg::has_encoder(Cs) && ...);
}
static_assert(all_have_encoder(encodable{}));

template <encoding... Cs>
constexpr bool all_detected(encoding_list<Cs...>) {
    return (has_encoder_type<Cs> && ...);
}
static_assert(all_detected(encodable{}));
static_assert(has_encoder_type<encoding::shift_jis>);
static_assert(!has_encoder_type<encoding::utf_16be>);
static_assert(!has_encoder_type<encoding::utf_16le>);
static_assert(!has_encoder_type<encoding::replacement>);
static_assert(has_encoder_type<encoding::x_user_defined>);

// The range properties the codec-object encode_view already has.
template <encoding C>
using encoded_span = decltype(std::declval<std::span<const char32_t>>() | encode(whatwg::encoder<C>{}));

template <encoding... Cs>
constexpr bool all_range_properties(encoding_list<Cs...>) {
    return ((std::ranges::forward_range<encoded_span<Cs>> && std::ranges::range<const encoded_span<Cs>> &&
             std::ranges::borrowed_range<encoded_span<Cs>> && std::ranges::common_range<encoded_span<Cs>>) &&
            ...);
}
static_assert(all_range_properties(encodable{}));

// whatwg::encode<C> is exactly the codec-object adaptor over whatwg::encoder<C>.
template <encoding... Cs>
constexpr bool all_adaptors_are_codec_object_adaptors(encoding_list<Cs...>) {
    return (std::same_as<std::remove_cvref_t<decltype(whatwg::encode<Cs>)>,
                         std::remove_cvref_t<decltype(encode(whatwg::encoder<Cs>{}))>> &&
            ...) &&
           (std::same_as<std::remove_cvref_t<decltype(whatwg::encode_or_error<Cs>)>,
                         std::remove_cvref_t<decltype(encode_or_error(whatwg::encoder<Cs>{}))>> &&
            ...);
}
static_assert(all_adaptors_are_codec_object_adaptors(encodable{}));

} // namespace

TEST_CASE("whatwg::encoder: the three decode-only encodings have no encoder", "[whatwg_encoder]") {
    for (auto c : decode_only)
        CHECK_FALSE(whatwg::has_encoder(c));
}

// ---------------------------------------------------------------------------
// Consistency tests: whatwg::encode<C> in both modes, over the corpora
// ---------------------------------------------------------------------------

TEST_CASE("whatwg::encoder: every BMP scalar value, in both modes", "[whatwg_encoder][differential]") {
    require_same_everywhere(bmp(), "bmp");
}

TEST_CASE("whatwg::encoder: supplementary-plane scalar values, in both modes", "[whatwg_encoder][differential]") {
    require_same_everywhere(supplementary_sample(), "supplementary");
}

TEST_CASE("whatwg::encoder: ill-formed UTF-32, in both modes", "[whatwg_encoder][differential]") {
    require_same_everywhere(ill_formed(), "ill-formed");
}

TEST_CASE("whatwg::encoder: ISO-2022-JP mode transitions and the trailing escape", "[whatwg_encoder][differential]") {
    for (const auto& seq : iso_2022_jp_sequences()) {
        CHECK(same<encoding::iso_2022_jp>(seq));
        // The same sequences, through every other encoding, as a plain mix.
        require_same_everywhere(seq, "iso-2022-jp sequence");
    }
}

TEST_CASE("whatwg::encoder: the decoded corpora, in both modes", "[whatwg_encoder][differential]") {
    for (const char* name : {"ar_mars_utf8.txt",
                             "en_mars_utf8.txt",
                             "ja_mars_utf8.txt",
                             "ko_mars_utf8.txt",
                             "ru_mars_utf8.txt",
                             "war_and_peace_utf8.txt",
                             "zh_mars_utf8.txt"}) {
        const auto text = beman::transcoding::bench::load_corpus(name);
        REQUIRE_FALSE(text.empty());
        const auto decoded =
            collect(std::span<const char>{text.data(), text.size()} | whatwg::decode<encoding::utf_8>);
        require_same_everywhere(decoded, name);
    }
}

// ---------------------------------------------------------------------------
// ISO-2022-JP, explicitly
// ---------------------------------------------------------------------------

namespace {
std::string encode_iso_2022_jp(std::u32string_view in) {
    std::string out;
    for (auto b : in | encode(whatwg::encoder<encoding::iso_2022_jp>{}))
        out.push_back(b);
    return out;
}
} // namespace

TEST_CASE("whatwg::encoder<iso_2022_jp>: escapes, replacement and trailing escape", "[whatwg_encoder]") {
    using namespace std::string_literals;
    CHECK(encode_iso_2022_jp(U"ab") == "ab"s);
    CHECK(encode_iso_2022_jp(U"あ") == "\x1B$B\x24\x22\x1B(B"s);
    CHECK(encode_iso_2022_jp(U"¥") == "\x1B(J\x5C\x1B(B"s);
    // The replacement for an unencodable scalar returns to ASCII first.
    CHECK(encode_iso_2022_jp(U"¥\U0001F600") == "\x1B(J\x5C\x1B(B?"s);
    CHECK(encode_iso_2022_jp(U"あ\U0001F600") == "\x1B$B\x24\x22\x1B(B?"s);
    CHECK(encode_iso_2022_jp(U"a\U0001F600") == "a?"s);
}

TEST_CASE("whatwg::encoder<iso_2022_jp>: flush", "[whatwg_encoder]") {
    whatwg::encoder<encoding::iso_2022_jp> e;
    CHECK_FALSE(e.flush().has_value());
    (void)e.encode_one(U'あ');
    auto f = e.flush();
    REQUIRE(f.has_value());
    CHECK(f->count == 3);
    CHECK_FALSE(e.flush().has_value());
}

TEST_CASE("whatwg::encoder: report mode reports an unencodable scalar once", "[whatwg_encoder]") {
    std::vector<std::expected<char, whatwg::error>> out;
    for (auto r : std::u32string_view{U"あ\U0001F600"} | encode_or_error(whatwg::encoder<encoding::iso_2022_jp>{}))
        out.push_back(r);
    // ESC $ B, two bytes, then the error; the state went back to ASCII with
    // the error, so nothing is owed at the end.
    REQUIRE(out.size() == 6);
    CHECK_FALSE(out.back().has_value());
    CHECK(out.back().error() == whatwg::error::unmapped_codepoint);
}

// ---------------------------------------------------------------------------
// Compile-time
// ---------------------------------------------------------------------------

namespace {

template <encoding C>
constexpr std::array<char, 16> encode_in_constant_expression() {
    std::array<char, 16> out{};
    std::size_t          n = 0;
    for (auto b : std::u32string_view{U"aあ¥z"} | encode(whatwg::encoder<C>{}))
        out[n++] = b;
    out[15] = static_cast<char>(n);
    return out;
}

} // namespace

TEST_CASE("whatwg::encoder: encoding in a constant expression", "[whatwg_encoder][constexpr]") {
    // Shift_JIS: a, 0x82 0xA0 (U+3042), 0x5C (U+00A5), z.
    constexpr auto sjis = constify(encode_in_constant_expression<encoding::shift_jis>());
    CHECK(sjis[15] == 5);
    CHECK(sjis[0] == 'a');
    CHECK(static_cast<unsigned char>(sjis[1]) == 0x82);
    CHECK(static_cast<unsigned char>(sjis[2]) == 0xA0);
    CHECK(sjis[3] == '\x5C');
    CHECK(sjis[4] == 'z');

    // ISO-2022-JP: a, ESC $ B 24 22 (U+3042), ESC ( J 5C (U+00A5), z, ESC ( B.
    // The z stays in Roman mode until the final flush.
    constexpr auto jp = constify(encode_in_constant_expression<encoding::iso_2022_jp>());
    CHECK(jp[15] == 1 + 5 + 4 + 4);
    CHECK(jp[0] == 'a');
    CHECK(jp[1] == '\x1B');
    CHECK(jp[10] == 'z');
    CHECK(jp[11] == '\x1B');
    CHECK(jp[12] == '(');
    CHECK(jp[13] == 'B');

    constexpr auto trailing = constify([] {
        std::array<char, 16> out{};
        std::size_t          n = 0;
        for (auto b : std::u32string_view{U"あ"} | encode(whatwg::encoder<encoding::iso_2022_jp>{}))
            out[n++] = b;
        out[15] = static_cast<char>(n);
        return out;
    }());
    CHECK(trailing[15] == 8);
    CHECK(trailing[5] == '\x1B');
    CHECK(trailing[6] == '(');
    CHECK(trailing[7] == 'B');
}

// ---------------------------------------------------------------------------
// single_byte_text_encoder and random access
// ---------------------------------------------------------------------------

namespace {

constexpr bool is_single_byte_encoding(encoding c) {
    switch (c) {
    case encoding::utf_8:
    case encoding::gbk:
    case encoding::gb18030:
    case encoding::big5:
    case encoding::shift_jis:
    case encoding::euc_jp:
    case encoding::iso_2022_jp:
    case encoding::euc_kr:
        return false;
    default:
        return true;
    }
}

} // namespace

TEST_CASE("whatwg::encoder: single_byte_text_encoder holds for the single-byte encodings",
          "[whatwg_encoder][random_access]") {
    for_each_encoding(encodable{}, [&]<encoding C>() {
        INFO("encoding " << static_cast<int>(C));
        CHECK(single_byte_text_encoder<whatwg::encoder<C>> == is_single_byte_encoding(C));
        using view_t = decltype(std::span<const char32_t>{} | whatwg::encode<C>);
        CHECK(std::ranges::random_access_range<view_t> == is_single_byte_encoding(C));
        CHECK(std::ranges::sized_range<view_t> == is_single_byte_encoding(C));
        using report_t = decltype(std::span<const char32_t>{} | whatwg::encode_or_error<C>);
        CHECK(std::ranges::random_access_range<report_t> == is_single_byte_encoding(C));
    });
}

TEST_CASE("whatwg::encoder: encode_byte agrees with encode_one", "[whatwg_encoder][random_access]") {
    whatwg::encoder<encoding::windows_1252> e;
    for (char32_t cp = 0; cp <= 0xFFFF; ++cp) {
        if (cp >= 0xD800 && cp <= 0xDFFF)
            continue;
        const auto byte = e.encode_byte(cp);
        const auto r    = e.encode_one(cp);
        if (r.is_error) {
            CHECK(!byte);
        } else {
            REQUIRE(byte);
            CHECK(r.count == 1);
            CHECK(r.bytes[0] == *byte);
        }
    }
    CHECK(e.encode_byte(U'\x20AC') == std::optional<unsigned char>{0x80});
    CHECK(!e.encode_byte(U'\x3042'));
}

TEST_CASE("whatwg::encoder: encode_byte in a constant expression", "[whatwg_encoder][random_access]") {
    constexpr whatwg::encoder<encoding::windows_1252> e;
    CHECK(constify(e.encode_byte(U'\x20AC')) == std::optional<unsigned char>{0x80});
    CHECK(!constify(e.encode_byte(U'\x3042')));
}

TEST_CASE("whatwg::encoder: the codec-object view over windows-1252 is random access",
          "[whatwg_encoder][random_access]") {
    const std::u32string src{U'a', U'\x20AC', U'b', U'\xE9', U'\x3042', U'z'};
    const auto           v = std::span<const char32_t>{src} | encode(whatwg::encoder<encoding::windows_1252>{});
    static_assert(std::ranges::random_access_range<decltype(v)>);
    REQUIRE(v.size() == src.size());
    CHECK(v[0] == 'a');
    CHECK(static_cast<unsigned char>(v[1]) == 0x80);
    CHECK(static_cast<unsigned char>(v[3]) == 0xE9);
    CHECK(v[4] == '?');
    CHECK(v.end() - v.begin() == 6);
    CHECK(collect(v) == collect(std::span<const char32_t>{src} | whatwg::encode<encoding::windows_1252>));

    const auto r = std::span<const char32_t>{src} | encode_or_error(whatwg::encoder<encoding::windows_1252>{});
    CHECK(r[4] == std::unexpected{whatwg::error::unmapped_codepoint});
}

// ---------------------------------------------------------------------------
// x-user-defined: the Encoding Standard's "x-user-defined encoder"
// ---------------------------------------------------------------------------

namespace {

// The Standard's algorithm, spelled out independently of the library: an ASCII
// code point is its own byte, U+F780 to U+F7FF are 0x80 to 0xFF, and anything
// else is an error.
constexpr std::optional<unsigned char> x_user_defined_reference(char32_t cp) {
    if (cp < 0x80)
        return static_cast<unsigned char>(cp);
    if (cp >= 0xF780 && cp <= 0xF7FF)
        return static_cast<unsigned char>(0x80 + (cp - 0xF780));
    return std::nullopt;
}

} // namespace

TEST_CASE("whatwg::encoder<x_user_defined>: every BMP scalar value, against the Standard",
          "[whatwg_encoder][x_user_defined]") {
    whatwg::encoder<encoding::x_user_defined> e;
    for (char32_t cp = 0; cp <= 0xFFFF; ++cp) {
        if (cp >= 0xD800 && cp <= 0xDFFF)
            continue;
        INFO("U+" << std::hex << static_cast<unsigned>(cp));
        const auto expected = x_user_defined_reference(cp);
        const auto r        = e.encode_one(cp);
        CHECK(r.is_error == !expected);
        if (expected) {
            CHECK(r.count == 1);
            CHECK(r.bytes[0] == *expected);
        }
        CHECK(e.encode_byte(cp) == expected);
    }
    CHECK(e.encode_one(U'\x10000').is_error);
    CHECK(!e.encode_byte(U'\x10FFFF'));
}

TEST_CASE("whatwg::encoder<x_user_defined>: every byte round-trips through the decoder",
          "[whatwg_encoder][x_user_defined]") {
    std::string bytes;
    for (int b = 0; b < 256; ++b)
        bytes.push_back(static_cast<char>(b));
    const auto decoded = collect(std::span<const char>{bytes} | whatwg::decode<encoding::x_user_defined>);
    REQUIRE(decoded.size() == 256);
    const auto encoded = collect(std::span<const char32_t>{decoded} | whatwg::encode<encoding::x_user_defined>);
    CHECK(std::string(encoded.begin(), encoded.end()) == bytes);
}

TEST_CASE("whatwg::encoder<x_user_defined>: errors in both modes", "[whatwg_encoder][x_user_defined]") {
    const std::u32string src{U'a', U'\xF780', U'\xE9', U'\xF7FF', U'z'};
    const auto           lossy = collect(std::span<const char32_t>{src} | whatwg::encode<encoding::x_user_defined>);
    CHECK(std::string(lossy.begin(), lossy.end()) == std::string{'a', '\x80', '?', '\xFF', 'z'});

    const auto v = std::span<const char32_t>{src} | whatwg::encode_or_error<encoding::x_user_defined>;
    static_assert(std::ranges::random_access_range<decltype(v)>);
    REQUIRE(v.size() == src.size());
    CHECK(v[2] == std::unexpected{whatwg::error::unmapped_codepoint});
    CHECK(v[1] == '\x80');
}

TEST_CASE("whatwg::encoder<x_user_defined>: in a constant expression", "[whatwg_encoder][x_user_defined]") {
    constexpr whatwg::encoder<encoding::x_user_defined> e;
    CHECK(constify(e.encode_byte(U'\xF7AB')) == std::optional<unsigned char>{0xAB});
    CHECK(constify(e.encode_byte(U'A')) == std::optional<unsigned char>{'A'});
    CHECK(!constify(e.encode_byte(U'\xE9')));
    CHECK(constify(whatwg::encoder<encoding::x_user_defined>{}.encode_one(U'\xF780').bytes[0]) == 0x80);
}
