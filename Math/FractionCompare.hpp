#ifndef FractionCompare_HPP
#define FractionCompare_HPP

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
class Fraction;

namespace fraction_detail {
template<class T>
constexpr bool signed_word = std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8;

template<class T>
constexpr auto magnitude(T x) {
    using U = std::make_unsigned_t<T>;
    return U(x < 0 ? U(0) - U(x) : U(x));
}

template<class... Ts>
using Wide = std::conditional_t<((sizeof(Ts) <= 4) && ...), std::int64_t, __int128_t>;

// 有限なら交差積は符号付き倍幅に収まる。最小値の符号反転は不要。
template<bool Less, class A, class B, class C, class D>
constexpr auto compare(A a, B b, C c, D d) {
    static_assert(signed_word<A> && signed_word<B> && signed_word<C> && signed_word<D>);
    using W = Wide<A, B, C, D>;
    if (b != 0 && d != 0) {
        W x = W(a) * d, y = W(c) * b;
        bool flip = (b < 0) != (d < 0);
        if constexpr (Less) return flip ? y < x : x < y;
        else return flip ? (x < y) - (y < x) : (y < x) - (x < y);
    }
    if ((!b && !a) || (!d && !c)) throw std::domain_error("fraction: 0/0");
    int x = b ? 0 : (a > 0 ? 1 : -1);
    int y = d ? 0 : (c > 0 ? 1 : -1);
    if constexpr (Less) return x < y;
    else return (x > y) - (x < y);
}
} // namespace fraction_detail

template<class A, class B, class C, class D>
constexpr int compare_fraction(A a, B b, C c, D d) {
    return fraction_detail::compare<false>(a, b, c, d);
}

template<class A, class B, class C, class D>
constexpr bool fraction_less(A a, B b, C c, D d) {
    return fraction_detail::compare<true>(a, b, c, d);
}

struct FractionLess {
    template<class A, class B, class C, class D>
    constexpr bool operator()(const std::pair<A, B>& x, const std::pair<C, D>& y) const {
        return fraction_less(x.first, x.second, y.first, y.second);
    }
    template<class T, class U>
    constexpr bool operator()(const Fraction<T>& x, const Fraction<U>& y) const {
        if constexpr (std::is_same_v<T, U>) return x < y;
        else return fraction_less(x.num(), x.den(), y.num(), y.den());
    }
    template<class T, class A, class B>
    constexpr bool operator()(const Fraction<T>& x, const std::pair<A, B>& y) const {
        return fraction_less(x.num(), x.den(), y.first, y.second);
    }
    template<class A, class B, class T>
    constexpr bool operator()(const std::pair<A, B>& x, const Fraction<T>& y) const {
        return fraction_less(x.first, x.second, y.num(), y.den());
    }
};

namespace fraction_detail {
// |a|/(|a|+|b|) は |a/b| に対し単調。整数の切り捨てで 22 bit のキーにする。
constexpr unsigned center = 1u << 21;

template<class T>
inline unsigned order_key(T a, T b) {
    static_assert(signed_word<T>);
    if (!b) {
        if (!a) throw std::domain_error("fraction: 0/0");
        return a < 0 ? 0 : 2 * center - 1;
    }
    using W = std::conditional_t<(sizeof(T) <= 4), std::uint64_t, __uint128_t>;
    W x = magnitude(a), y = magnitude(b);
    unsigned k = unsigned((x << 21) / (x + y));
    return (a < 0) != (b < 0) ? center - k : center + k;
}

// 値が集中しているときは基準値 u/v を引いて桁を揃え直す。
// |a*v-b*u| / |b| の指数と仮数の先頭 13 bit を使う。|v| は全要素で共通。
template<class T>
inline unsigned shifted_key(T a, T b, T u, T v) {
    if (!b) return order_key(a, b);
    __int128_t z = __int128_t(a) * v - __int128_t(b) * u;
    if (!z) return center;
    __uint128_t x = z < 0 ? -z : z;
    std::uint64_t y = magnitude(b);
    std::uint64_t top = std::uint64_t(x >> 64);
    int ex = top ? 127 - __builtin_clzll(top) : 63 - __builtin_clzll(std::uint64_t(x));
    int ey = 63 - __builtin_clzll(y);
    // x と y の最上位をそれぞれ bit 77 と 63 に置く。右シフトでも商の床は同じ。
    x = ex > 77 ? x >> (ex - 77) : x << (77 - ex);
    unsigned m = unsigned(x / (y << (63 - ey)));
    int adjust = m < 16384;
    unsigned e = 64 + ex - ey - adjust;
    unsigned k = (e << 13) + ((m >> (1 - adjust)) & 8191) + 1;
    return (z < 0) != ((b < 0) != (v < 0)) ? center - k : center + k;
}

// 必要な要素の分子・分母だけを読む。配列の変換や再約分は行わない。
template<class T>
constexpr const std::pair<T, T>& parts(const std::pair<T, T>& x) { return x; }

template<class T>
constexpr std::pair<T, T> parts(const Fraction<T>& x) { return {x.num(), x.den()}; }

// 同じ値なら元の添字が小さい方を先にする。
template<class Vector>
std::vector<int> argsort_impl(const Vector& values, bool descending) {
    if (values.size() > std::size_t(std::numeric_limits<int>::max()))
        throw std::length_error("fraction_argsort: too many elements");
    const int n = int(values.size());
    auto before = [&](int i, int j) {
        const auto [a, b] = parts(values[i]);
        const auto [c, d] = parts(values[j]);
        int cmp = compare_fraction(a, b, c, d);
        return cmp == 0 ? i < j : (descending ? cmp > 0 : cmp < 0);
    };
    std::vector<int> order(n);
    if (n < 256) {
        if (n == 1) {
            const auto [a, b] = parts(values[0]);
            if (!a && !b) throw std::domain_error("fraction: 0/0");
        }
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), before);
        return order;
    }

    // 11 bit ずつ 2 回の安定な基数ソート。2 桁の度数は一度に数える。
    constexpr int radix = 2048;
    int lo[radix] = {}, hi[radix] = {};
    struct Entry { unsigned key; int id; };
    std::vector<Entry> a(n), tmp(n);
    const auto [u, v] = parts(values[0]);
    bool shift = v != 0;
    const unsigned first = fraction_detail::order_key(u, v);
    for (int i = 1; shift && i < 16; ++i) {
        auto [x, y] = parts(values[i]);
        shift = fraction_detail::order_key(x, y) == first;
    }
    for (int i = 0; i < n; ++i) {
        auto [x, y] = parts(values[i]);
        unsigned key = shift ? fraction_detail::shifted_key(x, y, u, v)
                             : fraction_detail::order_key(x, y);
        if (descending) key ^= 2 * fraction_detail::center - 1;
        a[i] = {key, i};
        ++lo[key & (radix - 1)];
        ++hi[key >> 11];
    }
    for (int i = 1; i < radix; ++i) {
        lo[i] += lo[i - 1];
        hi[i] += hi[i - 1];
    }
    for (int i = n; i-- > 0;) tmp[--lo[a[i].key & (radix - 1)]] = a[i];
    for (int i = n; i-- > 0;) a[--hi[tmp[i].key >> 11]] = tmp[i];
    for (int i = 0; i < n;) {
        int j = i;
        do {
            order[j] = a[j].id;
            ++j;
        } while (j < n && a[j].key == a[i].key);
        if (j - i > 1) {
            auto l = order.begin() + i, r = order.begin() + j;
            if (!std::is_sorted(l, r, before)) std::sort(l, r, before);
        }
        i = j;
    }
    return order;
}

template<class Vector>
void sort_impl(Vector& values, bool descending) {
    auto order = argsort_impl(values, descending);
    Vector out(values.get_allocator());
    out.reserve(values.size());
    for (int i : order) out.push_back(values[i]);
    values.swap(out);
}
} // namespace fraction_detail

template<class T>
std::vector<int> fraction_argsort(const std::vector<std::pair<T, T>>& values, bool descending = false) {
    return fraction_detail::argsort_impl(values, descending);
}

// Alloc も推論させ、従来の fraction_argsort<int>({{1, 2}}) と区別する。
template<class T, class Alloc>
std::vector<int> fraction_argsort(const std::vector<Fraction<T>, Alloc>& values, bool descending = false) {
    return fraction_detail::argsort_impl(values, descending);
}

// 分子・分母は変更しない。同値な分数の順序を保つ。
template<class T>
void sort_fractions(std::vector<std::pair<T, T>>& values, bool descending = false) {
    fraction_detail::sort_impl(values, descending);
}

template<class T, class Alloc>
void sort_fractions(std::vector<Fraction<T>, Alloc>& values, bool descending = false) {
    fraction_detail::sort_impl(values, descending);
}

#endif // FractionCompare_HPP
