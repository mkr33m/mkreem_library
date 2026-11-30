#ifndef INT128_HPP
#define INT128_HPP

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

inline __int128_t parse(const std::string& s) {
    const bool negative = !s.empty() && s.front() == '-';
    std::size_t i = !s.empty() && (s.front() == '-' || s.front() == '+') ? 1 : 0;
    if (i == s.size()) {
        throw std::invalid_argument("expected a decimal integer");
    }
    const __uint128_t max_negative_magnitude = __uint128_t{1} << 127;
    const __uint128_t limit = negative ? max_negative_magnitude : max_negative_magnitude - 1;
    __uint128_t magnitude = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') {
            throw std::invalid_argument("expected a decimal integer");
        }
        unsigned digit = s[i] - '0';
        if (magnitude > (limit - digit) / 10) {
            throw std::out_of_range("decimal integer is outside the signed 128-bit range");
        }
        magnitude = magnitude * 10 + digit;
    }
    if (negative && magnitude != 0) {
        return -static_cast<__int128_t>(magnitude - 1) - 1;
    }
    return static_cast<__int128_t>(magnitude);
}

inline std::istream& operator>>(std::istream& is, __int128_t& value) {
    std::string s;
    if (is >> s) {
        try {
            value = parse(s);
        } catch (const std::logic_error&) {
            is.setstate(std::ios::failbit);
        }
    }
    return is;
}

inline std::ostream& operator<<(std::ostream& os, __int128_t value) {
    __uint128_t magnitude = static_cast<__uint128_t>(value);
    const bool negative = value < 0;
    if (negative) {
        magnitude = 0 - magnitude;
    }

    char buffer[41];
    char* out = buffer + sizeof(buffer);
    *--out = '\0';
    do {
        *--out = static_cast<char>('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0);
    if (negative) {
        *--out = '-';
    }
    return os << out;
}

#endif // INT128_HPP
