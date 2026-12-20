#pragma once

#include <cstring>

namespace test_float_backend {

struct conversion_result {
    const char* ptr;
    std::errc ec;
};

inline conversion_result from_chars(const char* first, const char* last, double& value) noexcept {
    const auto size = last - first;
    if (size == 4 && std::memcmp(first, "1.25", 4) == 0) {
        value = 2.5;
        return {last, std::errc()};
    }
    if (size == 5 && std::memcmp(first, "1.25x", 5) == 0) {
        value = 2.5;
        return {last - 1, std::errc()};
    }
    if (size == 5 && std::memcmp(first, "1e309", 5) == 0)
        return {last, std::errc::result_out_of_range};
    return {first, std::errc::invalid_argument};
}

} // namespace test_float_backend

#define CLASSIFY_SCALAR_FLOAT_FROM_CHARS(first, last, value) \
    ::test_float_backend::from_chars(first, last, value)
