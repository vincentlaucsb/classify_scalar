#define CLASSIFY_SCALAR_FLOAT_BACKEND_HEADER "float_backend_adapter.hpp"
#include <classify_scalar.hpp>

namespace {

template <std::size_t Size>
bool parse(const char (&input)[Size], double& value, char decimal_symbol = '.') {
    return classify_scalar::parse_float(input, input + Size - 1, value, decimal_symbol);
}

} // namespace

int main() {
    double value = 0;
    if (!parse(" +1.25 ", value) || value != 2.5)
        return 1;
    value = 0;
    if (!parse("1,25", value, ',') || value != 2.5)
        return 2;
    value = 3.5;
    if (parse("1.25x", value) || parse("1e309", value) || parse("1.25", value, ',') || value != 3.5)
        return 3;
    long double number = 0;
    std::int64_t integer = 0;
    bool boolean = false;
    if (classify_scalar::classify_scalar("1.25",
            classify_scalar::output_refs(number, integer, boolean)) != classify_scalar::scalar_float
            || number != 2.5)
        return 4;
    if (classify_scalar::classify_scalar("1e309") != classify_scalar::scalar_bigfloat)
        return 5;
    const char input[] = "1.25x";
    const char* cursor = input;
    if (!classify_scalar::parse_float_prefix(cursor, input + 5, value) || value != 2.5 || cursor != input + 4)
        return 6;
    return 0;
}
