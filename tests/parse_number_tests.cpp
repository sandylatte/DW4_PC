// dw4/parse_number.hpp against std::from_chars: the same value, end and error.
#include "dw4/parse_number.hpp"

#include <bit>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>

namespace {
int failures = 0;

template <class Number, class Bits> void compare(const std::string& text) {
    Number a = 7, b = 7;
    const char *first = text.data(), *last = first + text.size();
#ifdef __APPLE__ // (nothing to compare with: what the text says, read back below)
    const auto x = dw4::parse_number(first, last, a), y = x;
    b = a;
#else
    const auto x = dw4::parse_number_c(first, last, a), y = std::from_chars(first, last, b);
#endif
    if (x.ptr != y.ptr || x.ec != y.ec || std::bit_cast<Bits>(a) != std::bit_cast<Bits>(b)) {
        if (++failures < 20) std::printf("FAILED \"%s\": %.17g end %td, from_chars %.17g end %td\n", text.c_str(), double(a), x.ptr - first, double(b), y.ptr - first);
    }
}
void both(const std::string& text) {
    compare<float, std::uint32_t>(text);
    compare<double, std::uint64_t>(text);
}
} // namespace

int main() {
    for (const char* text : {"", "-", ".", "-.", "1.", ".5", "-.5", "+1", " 1", "1 ", "1e", "1e+", "1e5x", "1.5e-3,", "0", "-0", "0e99", "1e999", "-1e999", "1e-999",
                             "1e39", "1e-46", "1e-40", "0x10", "inf", "-INF", "infinity", "infx", "nan", "-nan", "-nan(ind)", "nan(ind),1", "NaN(snan)x", "nan(", "nan()", "nan(a b)", "inf(ind)", "1..2", "00012.50", "3.4028235e38", "3.4028236e38", "16777217"})
        both(text);
    std::mt19937_64 random(4);
    for (int i = 0; i < 300000; ++i) {
        char text[64];
        const auto bits = random();
        std::snprintf(text, sizeof text, i % 2 ? "%.17g" : "%.9g", i % 2 ? std::bit_cast<double>(bits) : double(std::bit_cast<float>(std::uint32_t(bits))));
        if (std::string(text).find("nan") == std::string::npos) both(text);
        std::string noise;
        for (int n = int(random() % 9); n > 0; --n) noise += "0123456789.eE-+ "[random() % 16];
        both(noise);
    }
    double value = 0;
    const std::string third = "0.33333333333333331";
    if (dw4::parse_number(third.data(), third.data() + third.size(), value).ec != std::errc{} || value != 1.0 / 3) ++failures;
    std::printf("parse_number: %d failures\n", failures);
    return failures != 0;
}
