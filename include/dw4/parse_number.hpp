#pragma once

// std::from_chars for float and double. Apple's C++ library has it only from
// macOS 26 on, so macOS reads the same text with the C library: the same
// grammar (no white space, no '+', no hexadecimal), the same end and error,
// and both round correctly. tests/parse_number_tests.cpp compares the two.
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <string>
#include <system_error>
#ifdef __APPLE__
#include <xlocale.h>
#endif

namespace dw4 {

template <class Number> std::from_chars_result parse_number_c(const char* first, const char* last, Number& out) {
    const char* at = first;
    const auto digit = [&] { return at < last && *at >= '0' && *at <= '9'; };
    const auto word = [&](const char* text) {
        const char* here = at;
        for (; *text; ++text, ++here)
            if (here == last || std::tolower(static_cast<unsigned char>(*here)) != *text) return false;
        at = here;
        return true;
    };
    if (at < last && *at == '-') ++at;
    bool digits = false, nonzero = false;
    const char* named_end = nullptr;
    if (word("infinity") || word("inf") || word("nan")) {
        digits = nonzero = true;
        // (MSVC writes "-nan(ind)": letters, digits and '_' in brackets belong to a NaN.)
        if (std::tolower(static_cast<unsigned char>(at[-1])) == 'n' && at < last && *at == '(') {
            const char* end = at + 1;
            while (end < last && (std::isalnum(static_cast<unsigned char>(*end)) || *end == '_')) ++end;
            if (end < last && *end == ')') named_end = at, at = end + 1;
        }
    } else {
        for (; digit(); ++at) digits = true, nonzero |= *at != '0';
        if (at < last && *at == '.') {
            const char* const point = at++;
            const bool before = digits;
            for (; digit(); ++at) digits = true, nonzero |= *at != '0';
            if (!before && !digits) at = point;
        }
        if (digits && at < last && (*at == 'e' || *at == 'E')) {
            const char* const exponent = at++;
            if (at < last && (*at == '-' || *at == '+')) ++at;
            if (digit()) while (digit()) ++at;
            else at = exponent;
        }
    }
    if (!digits) return {first, std::errc::invalid_argument};
    const std::string text(first, named_end ? named_end : at);
    Number value{};
#ifdef __APPLE__ // (nullptr: the C locale)
    if constexpr (sizeof(Number) == sizeof(float)) value = strtof_l(text.c_str(), nullptr, nullptr);
    else value = strtod_l(text.c_str(), nullptr, nullptr);
#else
    if constexpr (sizeof(Number) == sizeof(float)) value = std::strtof(text.c_str(), nullptr);
    else value = std::strtod(text.c_str(), nullptr);
#endif
    const bool named = std::isalpha(static_cast<unsigned char>(text.back())) != 0;
    if (!named && (std::isinf(value) || (value == 0 && nonzero))) return {at, std::errc::result_out_of_range};
    out = value;
    return {at, std::errc{}};
}

template <class Number> std::from_chars_result parse_number(const char* first, const char* last, Number& out) {
#ifdef __APPLE__
    return parse_number_c(first, last, out);
#else
    return std::from_chars(first, last, out);
#endif
}

} // namespace dw4
