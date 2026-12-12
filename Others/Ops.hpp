#ifndef Ops_HPP
#define Ops_HPP

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include "macros.hpp"

template <typename S>
struct AddMulOps {
    using T = S;
    static T add(T a, T b) { return a + b; }
    static T mul(T a, T b) { return a * b; }
    static T zero() { return T(0); }
    static T one() { return T(1); }
    static T sub(T a, T b) { return a - b; }
    static T inv(T a) {
        static_assert(!std::numeric_limits<T>::is_integer, "Elimination requires a field");
        return one() / a;
    }
};

namespace ops_detail {
template <typename T>
T finite_sum(T a, T b) {
    if constexpr (std::is_integral_v<T>) {
        if ((b > 0 && a > std::numeric_limits<T>::max() - b) ||
            (b < 0 && a < std::numeric_limits<T>::lowest() - b))
            throw std::overflow_error("path cost overflow");
    } else if (!std::isfinite(a + b)) {
        throw std::overflow_error("non-finite path cost");
    }
    return a + b;
}

template <typename T>
T all_bits() {
    if constexpr (std::is_same_v<T, bool>) return true;
    else return static_cast<T>(~T{});
}
} // namespace ops_detail

struct MinPlusOps {
    using T = long long;
    static T add(T a, T b) { return std::min(a, b); }
    static T mul(T a, T b) {
        if (a == zero() || b == zero()) return zero();
        T c = ops_detail::finite_sum(a, b);
        if (a > zero() || b > zero() || c >= zero())
            throw std::overflow_error("min-plus cost outside finite range");
        return c;
    }
    static constexpr T zero() { return LLINF; }
    static constexpr T one() { return 0; }
};

template <typename S = long long>
struct MaxPlusOps {
    using T = S;
    static_assert(std::is_signed_v<T>, "MaxPlusOps requires signed costs");
    static T add(T a, T b) { return std::max(a, b); }
    static T mul(T a, T b) {
        if (a == zero() || b == zero()) return zero();
        T c = ops_detail::finite_sum(a, b);
        if (a < zero() || b < zero() || c <= zero())
            throw std::overflow_error("max-plus cost outside finite range");
        return c;
    }
    static constexpr T zero() {
        if constexpr (std::is_same_v<T, long long>) return -LLINF;
        else if constexpr (std::is_floating_point_v<T>) return -std::numeric_limits<T>::infinity();
        else return std::numeric_limits<T>::lowest();
    }
    static constexpr T one() { return 0; }
};

struct BoolOps {
    using T = bool;
    static T add(T a, T b) { return a || b; }
    static T mul(T a, T b) { return a && b; }
    static T zero() { return false; }
    static T one() { return true; }
};

template <typename S>
struct OrAndOps {
    using T = S;
    static T add(T a, T b) { return a | b; }
    static T mul(T a, T b) { return a & b; }
    static T zero() { return T{}; }
    static T one() { return ops_detail::all_bits<T>(); }
};

template <typename S = bool>
struct XorAndOps : OrAndOps<S> {
    using T = S;
    static T add(T a, T b) { return a ^ b; }
    static T sub(T a, T b) { return add(a, b); }
    static T inv(T a) {
        static_assert(std::is_same_v<T, bool>, "Only a single bit forms GF(2)");
        return a;
    }
};

template <typename S>
struct MinMaxOps {
    using T = S;
    static T add(T a, T b) { return std::min(a, b); }
    static T mul(T a, T b) { return std::max(a, b); }
    static T zero() { return std::numeric_limits<T>::max(); }
    static T one() { return std::numeric_limits<T>::lowest(); }
};

template <typename S>
struct MaxMinOps {
    using T = S;
    static T add(T a, T b) { return std::max(a, b); }
    static T mul(T a, T b) { return std::min(a, b); }
    static T zero() { return std::numeric_limits<T>::lowest(); }
    static T one() { return std::numeric_limits<T>::max(); }
};

#endif // Ops_HPP
