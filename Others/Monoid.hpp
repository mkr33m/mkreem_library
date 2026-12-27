#ifndef Monoid_HPP
#define Monoid_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

// op(x, y) は左の区間 x の後ろに右の区間 y をつなげた積。
// 和・積・個数などは中間結果が収まる型を使う。浮動小数点の極値では NaN を除く。
namespace monoid {

template<class T>
struct Sum {
    using S = T;
    static constexpr S op(S x, S y) { return x + y; }
    static constexpr S e() { return T{}; }
};

template<class T>
struct Product {
    using S = T;
    static constexpr S op(S x, S y) { return x * y; }
    static constexpr S e() { return T(1); }
};

template<class T>
struct Min {
    using S = T;
    static constexpr S op(S x, S y) { return std::min(x, y); }
    static constexpr S e() {
        static_assert(std::numeric_limits<T>::is_specialized);
        if constexpr (std::numeric_limits<T>::has_infinity) return std::numeric_limits<T>::infinity();
        else return std::numeric_limits<T>::max();
    }
};

template<class T>
struct Max {
    using S = T;
    static constexpr S op(S x, S y) { return std::max(x, y); }
    static constexpr S e() {
        static_assert(std::numeric_limits<T>::is_specialized);
        if constexpr (std::numeric_limits<T>::has_infinity) return -std::numeric_limits<T>::infinity();
        else return std::numeric_limits<T>::lowest();
    }
};

// 非負整数に限る。負数では op(x, e()) == x を満たさない。
template<class T>
struct Gcd {
    using S = T;
    static constexpr S op(S x, S y) {
        assert(x >= 0 && y >= 0);
        return std::gcd(x, y);
    }
    static constexpr S e() { return 0; }
};

template<class T>
struct Lcm {
    using S = T;
    static constexpr S op(S x, S y) {
        assert(x >= 0 && y >= 0);
        if (!x || !y) return 0;
        x /= std::gcd(x, y);
#if defined(__GNUC__) || defined(__clang__)
        S result{};
        if (__builtin_mul_overflow(x, y, &result)) throw std::overflow_error("Lcm: overflow");
        return result;
#else
        if (x > std::numeric_limits<T>::max() / y) throw std::overflow_error("Lcm: overflow");
        return x * y;
#endif
    }
    static constexpr S e() { return 1; }
};

template<class T>
struct BitAnd {
    using S = T;
    static constexpr S op(S x, S y) { return x & y; }
    static constexpr S e() {
        if constexpr (std::is_same_v<T, bool>) return true;
        else return static_cast<T>(~T{});
    }
};

template<class T>
struct BitOr {
    using S = T;
    static constexpr S op(S x, S y) { return x | y; }
    static constexpr S e() { return T{}; }
};

template<class T>
struct BitXor {
    using S = T;
    static constexpr S op(S x, S y) { return x ^ y; }
    static constexpr S e() { return T{}; }
};

namespace detail {
template<class T, class Count, bool Maximum>
struct ExtremeCount {
    using Extreme = std::conditional_t<Maximum, Max<T>, Min<T>>;
    struct S {
        T value = Extreme::e();
        Count count = 0;
        friend constexpr bool operator==(const S& x, const S& y) {
            return x.value == y.value && x.count == y.count;
        }
        friend constexpr bool operator!=(const S& x, const S& y) { return !(x == y); }
    };
    static constexpr S op(S x, S y) {
        if (x.value == y.value) return {x.value, Count(x.count + y.count)};
        return (Maximum ? y.value < x.value : x.value < y.value) ? x : y;
    }
    static constexpr S e() { return {}; }
    static constexpr S leaf(T x, int = 0) { return {x, 1}; }
};

template<class T, bool Maximum>
struct ArgExtreme {
    using Extreme = std::conditional_t<Maximum, Max<T>, Min<T>>;
    struct S {
        T value = Extreme::e();
        int index = -1;
        friend constexpr bool operator==(const S& x, const S& y) {
            return x.value == y.value && x.index == y.index;
        }
        friend constexpr bool operator!=(const S& x, const S& y) { return !(x == y); }
    };
    static constexpr S op(S x, S y) {
        // 空と同じ値の葉も有効。同値なら演算順によらず最小添字を選ぶ。
        if (x.value == y.value)
            return static_cast<unsigned>(x.index) < static_cast<unsigned>(y.index) ? x : y;
        return (Maximum ? y.value < x.value : x.value < y.value) ? x : y;
    }
    static constexpr S e() { return {}; }
    static constexpr S leaf(T x, int index) {
        assert(index >= 0);
        return {x, index};
    }
};
} // namespace detail

template<class T, class Count = int>
using MinCount = detail::ExtremeCount<T, Count, false>;
template<class T, class Count = int>
using MaxCount = detail::ExtremeCount<T, Count, true>;
template<class T>
using Argmin = detail::ArgExtreme<T, false>;
template<class T>
using Argmax = detail::ArgExtreme<T, true>;

// 非空区間では既定で 1 要素以上を選ぶ。AllowEmpty なら空の部分配列も候補。
template<class T, bool AllowEmpty = false>
struct MaxSubarray {
    struct S {
        T sum{}, pref{}, suff{}, best{};
        bool empty = true;
        friend constexpr bool operator==(const S& x, const S& y) {
            return x.sum == y.sum && x.pref == y.pref && x.suff == y.suff
                && x.best == y.best && x.empty == y.empty;
        }
        friend constexpr bool operator!=(const S& x, const S& y) { return !(x == y); }
    };
    static constexpr S op(S x, S y) {
        if (x.empty) return y;
        if (y.empty) return x;
        return {T(x.sum + y.sum), std::max(x.pref, T(x.sum + y.pref)),
                std::max(y.suff, T(x.suff + y.sum)),
                std::max(std::max(x.best, y.best), T(x.suff + y.pref)), false};
    }
    static constexpr S e() { return {}; }
    static constexpr S leaf(T x, int = 0) {
        const T best = AllowEmpty ? std::max(T{}, x) : x;
        return {x, best, best, best, false};
    }
};

// 1 次関数 f(x) = a*x + b。左から右に適用するので op(f,g) は g ∘ f。
template<class T>
struct Affine {
    using S = Affine;
    T a = 1, b = 0;
    constexpr T operator()(T x) const { return a * x + b; }
    static constexpr S op(S f, S g) { return {T(g.a * f.a), T(g.a * f.b + g.b)}; }
    static constexpr S e() { return {}; }
    friend constexpr bool operator==(const S& x, const S& y) { return x.a == y.a && x.b == y.b; }
    friend constexpr bool operator!=(const S& x, const S& y) { return !(x == y); }
};

template<class M, class T>
std::vector<typename M::S> make_leaves(const std::vector<T>& a) {
    if (a.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("make_leaves: too many elements");
    std::vector<typename M::S> result;
    result.reserve(a.size());
    for (int i = 0; i < static_cast<int>(a.size()); ++i) result.push_back(M::leaf(a[i], i));
    return result;
}

} // namespace monoid

#endif // Monoid_HPP
