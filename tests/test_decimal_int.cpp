#include <catch2/catch_test_macros.hpp>

#include <classify_scalar.hpp>

#include <cstdint>
#include <limits>
#include <string>

using classify_scalar::scalar_bigint;
using classify_scalar::scalar_int8;
using classify_scalar::scalar_int32;
using classify_scalar::scalar_int64;
using classify_scalar::scalar_string;

TEST_CASE("classifies decimal integers and preserves signed minimum") {
    std::int64_t integer = 0;
    long double number = 99.0L;
    bool boolean = false;

    CHECK(classify_scalar::classify_scalar("-2147483648", classify_scalar::output_refs(number, integer, boolean)) == scalar_int32);
    CHECK(integer == -2147483648LL);
    CHECK(number == 99.0L);

    CHECK(classify_scalar::classify_scalar("+42", classify_scalar::output_refs(number, integer, boolean)) == scalar_int8);
    CHECK(integer == 42);

    CHECK(classify_scalar::classify_scalar("-9223372036854775808", classify_scalar::output_refs(number, integer, boolean)) == scalar_int64);
    CHECK(integer == std::numeric_limits<std::int64_t>::min());
}

TEST_CASE("decimal integer overflow is classified as bigint") {
    CHECK(classify_scalar::classify_scalar("9223372036854775807") == scalar_int64);
    CHECK(classify_scalar::classify_scalar("9223372036854775808") == scalar_bigint);
    CHECK(classify_scalar::classify_scalar("-9223372036854775808") == scalar_int64);
    CHECK(classify_scalar::classify_scalar("-9223372036854775809") == scalar_bigint);
    CHECK(classify_scalar::classify_scalar("1234567890123456789012345678901234567890") == scalar_bigint);
    CHECK(classify_scalar::classify_scalar("-1234567890123456789012345678901234567890") == scalar_bigint);
    CHECK(classify_scalar::classify_scalar("000000000000000000000000001") == scalar_int8);
    CHECK(classify_scalar::classify_scalar("0009223372036854775808") == scalar_bigint);
    CHECK(classify_scalar::classify_scalar("12345678901234567890abc") == scalar_string);
}

TEST_CASE("a signed decimal prefix leaves its boundary for the caller") {
    const char input[] = {'+', '0', '7', ',', '-', '8', '\r', '9'};
    const char* cursor = input;
    const char* last = input + sizeof(input);
    int value = 0;
    REQUIRE(classify_scalar::parse_integer_prefix(cursor, last, value));
    CHECK(value == 7);
    REQUIRE(cursor == input + 3);
    CHECK(*cursor == ',');
    ++cursor;
    REQUIRE(classify_scalar::parse_integer_prefix(cursor, last, value));
    CHECK(value == -8);
    REQUIRE(cursor == input + 6);
    CHECK(*cursor == '\r');
    ++cursor;
    REQUIRE(classify_scalar::parse_integer_prefix(cursor, last, value));
    CHECK(value == 9);
    CHECK(cursor == last);
}

TEST_CASE("integer prefix parsing leaves nondecimal suffixes unconsumed") {
    for (const std::string input : {"12.3", "12e5", "12a", "12 ", "12,3"}) {
        const char* cursor = input.data();
        int value = 0;
        REQUIRE(classify_scalar::parse_integer_prefix(cursor, cursor + input.size(), value));
        CHECK(value == 12);
        CHECK(cursor == input.data() + 2);
    }
    CHECK(classify_scalar::classify_scalar("12a") == scalar_string);
    CHECK(classify_scalar::classify_scalar("0x1fg") == scalar_string);
}

TEST_CASE("integer prefixes respect both signed limits and preserve outputs on failure") {
    const std::string limits = "-9223372036854775808,9223372036854775807";
    const char* cursor = limits.data();
    const char* last = cursor + limits.size();
    std::int64_t value = 0;
    REQUIRE(classify_scalar::parse_integer_prefix(cursor, last, value));
    CHECK(value == (std::numeric_limits<std::int64_t>::min)());
    REQUIRE(cursor == limits.data() + 20);
    ++cursor;
    REQUIRE(classify_scalar::parse_integer_prefix(cursor, last, value));
    CHECK(value == (std::numeric_limits<std::int64_t>::max)());
    CHECK(cursor == last);

    for (const std::string input : {"", ",", "+", "-", "+,", " 5", "x", "9223372036854775808,",
            "-9223372036854775809", "18446744073709551616"}) {
        cursor = input.data();
        value = 42;
        CHECK_FALSE(classify_scalar::parse_integer_prefix(cursor, cursor + input.size(), value));
        CHECK(cursor == input.data());
        CHECK(value == 42);
    }

    const char too_large[] = "128,";
    cursor = too_large;
    std::int8_t small = 9;
    CHECK_FALSE(classify_scalar::parse_integer_prefix(cursor, cursor + 4, small));
    CHECK(cursor == too_large);
    CHECK(small == 9);
}
