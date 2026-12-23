#ifndef XorBasis_HPP
#define XorBasis_HPP

#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

// 非負整数の XOR 線形基底。pivot 列は他の全行で 0 に保つ。
// 行を pivot の昇順に選ぶビット列が、そのまま異なる XOR 値の昇順の番号になる。
template<class T = unsigned long long, int Bits = std::numeric_limits<T>::digits>
class XorBasis {
    static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8);
    static_assert(1 <= Bits && Bits <= std::numeric_limits<T>::digits);
    using U = std::uint64_t;
    static constexpr U limit = UINT64_MAX >> (64 - Bits);
    std::array<T, Bits> rows{};
    U pivots = 0;
    int dim = 0;

    // 下位 dim ビットがすべて pivot なら、基底は単位ベクトルからなる。
    bool low_bits() const { return (pivots & (pivots + 1)) == 0; }
    U apply(U x, U mask) const {
        if (low_bits()) return x ^ mask;
        for (; mask; mask &= mask - 1) x ^= rows[__builtin_ctzll(mask)];
        return x;
    }

public:
    XorBasis() = default;
    explicit XorBasis(const std::vector<T>& a) {
        for (T x : a) insert(x);
    }

    int rank() const { return dim; }
    bool empty() const { return !dim; }
    void clear() { pivots = 0; dim = 0; }

    // 独立な場合だけ基底に追加する。挿入の成否を返す。
    bool insert(T value) {
        assert(U(value) <= limit);
        if (dim == Bits) return false;
        U x = apply(value, U(value) & pivots);
        if (!x) return false;
        const int pos = 63 - __builtin_clzll(x);
        const U flag = U(1) << pos;
        for (U mask = pivots & -flag; mask; mask &= mask - 1) {
            T& y = rows[__builtin_ctzll(mask)];
            if (U(y) & flag) y ^= T(x);
        }
        rows[pos] = T(x);
        pivots |= flag;
        ++dim;
        return true;
    }

    T min_xor(T x = 0) const {
        assert(U(x) <= limit);
        return dim == Bits ? 0 : T(apply(x, U(x) & pivots));
    }
    T max_xor(T x = 0) const {
        assert(U(x) <= limit);
        return dim == Bits ? T(limit) : T(apply(x, ~U(x) & pivots));
    }
    bool contains(T x) const { return U(x) <= limit && min_xor(x) == 0; }

    // 空集合も含めて、x XOR (部分集合の XOR) の異なる値を小さい順に 0-indexed。
    T kth_smallest(U k, T x = 0) const {
        assert(U(x) <= limit && (dim == 64 || k < (U(1) << dim)));
        if (low_bits()) return T((U(x) & ~pivots) | k);
        U ans = min_xor(x), mask = pivots;
        for (; k; k >>= 1, mask &= mask - 1) {
            ans ^= U(rows[__builtin_ctzll(mask)]) & -(k & 1);
        }
        return T(ans);
    }

    std::vector<T> basis() const {
        std::vector<T> result;
        result.reserve(dim);
        for (U m = pivots; m; m &= m - 1) result.push_back(rows[__builtin_ctzll(m)]);
        return result;
    }
    void merge(const XorBasis& other) {
        for (U m = other.pivots; m && dim < Bits; m &= m - 1) {
            insert(other.rows[__builtin_ctzll(m)]);
        }
    }
};

#endif // XorBasis_HPP
