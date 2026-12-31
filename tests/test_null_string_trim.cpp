#include <catch2/catch_test_macros.hpp>

#include <classify_scalar.hpp>

#include <cstdint>

using classify_scalar::scalar_int8;
using classify_scalar::scalar_null;
using classify_scalar::scalar_string;

TEST_CASE("classifies null and string spans") {
    CHECK(classify_scalar::classify_scalar("   \t\r\n") == scalar_null);
    CHECK(classify_scalar::classify_scalar("hello") == scalar_string);
    CHECK(classify_scalar::classify_scalar("123 main") == scalar_string);
    CHECK(classify_scalar::classify_scalar("1 2") == scalar_string);
}

TEST_CASE("trims ASCII whitespace by default") {
    std::int64_t integer = 0;
    long double number = 0;
    bool boolean = false;

    CHECK(classify_scalar::classify_scalar("   42  ", classify_scalar::output_refs(number, integer, boolean)) == scalar_int8);
    CHECK(integer == 42);
}

TEST_CASE("can preserve exact scalar boundaries") {
    CHECK(classify_scalar::classify_scalar<classify_scalar::ScalarKind, false>("   42  ") == scalar_string);
    CHECK(classify_scalar::classify_scalar<classify_scalar::ScalarKind, false>("42") == scalar_int8);
}

TEST_CASE("ASCII helpers match scalar boundaries for every byte") {
    for (int byte = 0; byte < 256; ++byte) {
        CAPTURE(byte);
        const char ch = static_cast<char>(byte);
        const bool space = byte == 32 || (byte >= 9 && byte <= 13);
        CHECK(classify_scalar::is_ascii_space(ch) == space);
        CHECK(classify_scalar::is_ascii_digit(ch) == (byte >= 48 && byte <= 57));
        const char text[] = {ch, '1', ch};
        const auto span = classify_scalar::trim_ascii(text, text + 3);
        CHECK(span.first == text + (space ? 1 : 0));
        CHECK(span.last == text + (space ? 2 : 3));
    }
}

TEST_CASE("ASCII trimming handles empty, whitespace and invalid bounds") {
    const char text[] = " \t\n\v\f\r";
    const char* end = text + 6;
    CHECK(classify_scalar::trim_ascii(text, end).first == end);
    CHECK(classify_scalar::trim_ascii(text, end).last == end);
    CHECK(classify_scalar::trim_ascii(end, end).first == end);
    CHECK(classify_scalar::trim_ascii(end, text).first == nullptr);
    CHECK(classify_scalar::trim_ascii(nullptr, end).last == nullptr);
    CHECK(classify_scalar::trim_ascii(text, nullptr).first == nullptr);
}
