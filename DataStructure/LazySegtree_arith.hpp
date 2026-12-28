#ifndef LazySegtree_arith_HPP
#define LazySegtree_arith_HPP

#include <cassert>
#include <vector>
#include <algorithm>
#include "../Others/macros.hpp"
#include "LazySegtree.hpp"

namespace arith {

struct S {
    ll max, min, sum;
    int l, r;
};
inline S op(S L, S R) {
    return S{std::max(L.max, R.max), std::min(L.min, R.min), L.sum + R.sum, std::min(L.l, R.l), std::max(L.r, R.r)};
}
inline S e() {
    return S{-LLINF, LLINF, 0LL, INF, -INF};
}
struct F {
    ll a, b;
    bool operator==(const F& f) const { return a == f.a && (a == LLINF || b == f.b); }
};
inline S mapping(F f, S s) {
    if (f.a == LLINF || s.l >= s.r) {
        return s;
    }
    const ll n = ll(s.r) - s.l;
    const __int128 offset = (__int128)f.b * n;
    if (f.a == 0) {
        return S{f.b, f.b, (ll)offset, s.l, s.r};
    }
    ll low = (ll)((__int128)f.a * s.l + f.b);
    ll high = (ll)((__int128)f.a * (s.r - 1) + f.b);
    if (f.a < 0) std::swap(low, high);
    // 0 <= l < r < INF なので添字の和の分子は ll に収まる。
    // 係数を掛ける前に 2 で割り、打ち消し合う 2 項は __int128 で足す。
    const ll index_sum = (ll(s.l) + s.r - 1) * n / 2;
    const ll sum = (ll)((__int128)f.a * index_sum + offset);
    return S{high, low, sum, s.l, s.r};
}
inline F composition(F f, F g) {
    return (f.a == LLINF ? g : f);
}
inline F id() {
    return F{LLINF, LLINF};
}

using lazy = LazySegtree<S, op, e, F, mapping, composition, id>;

template <typename T>
struct LazySegtree_arith : lazy {
private:
    using lazy::clear;  // 葉の端点まで単位元で上書きする操作は使わない。
    static std::size_t checked_size(std::size_t n) {
        assert(n < INF);
        return n;
    }
    static S leaf(int i, ll x) { return S{x, x, x, i, i + 1}; }

public:
    using lazy::lazy;
    // 葉ごとに異なる端点が必要なので、同じ S を全葉に複製する初期化は禁止する。
    LazySegtree_arith(int, const S&) = delete;
    LazySegtree_arith(int n)
        : lazy(std::in_place, checked_size(n), [](int i) { return leaf(i, 0); }) {}
    LazySegtree_arith(const std::vector<T>& values)
        : lazy(std::in_place, checked_size(values.size()), [&](int i) { return leaf(i, values[i]); }) {}

    /**
     * @brief b, a+b, ..., (r-l-1)a + b で更新
     */
    void apply(int l, int r, F f) {
        if (l != r && f.a != LLINF) {
            f.b = (ll)((__int128)f.b - (__int128)f.a * l);
        }
        lazy::apply(l, r, f);
    }
    /**
     * @brief la + b, (l+1)a + b, ..., (r-1)a + b で更新
     */
    void apply_idx(int l, int r, F f) {
        lazy::apply(l, r, f);
    }
};

} // namespace arith

#endif // LazySegtree_arith_HPP
