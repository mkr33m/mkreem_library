#ifndef LazySegtree_arith_add_HPP
#define LazySegtree_arith_add_HPP

#include <algorithm>
#include <cassert>
#include <vector>
#include "../Others/macros.hpp"
#include "LazySegtree.hpp"

namespace arith_add {

struct S {
    ll sum;
    int l, r;
};
inline S op(S L, S R) {
    return S{L.sum + R.sum, std::min(L.l, R.l), std::max(L.r, R.r)};
}
inline S e() {
    return S{0LL, INF, -INF};
}
struct F {
    ll a, b;
    bool operator==(const F& f) const { return a == f.a && b == f.b; }
};
inline S mapping(F f, S s) {
    if ((f.a == 0 && f.b == 0) || s.l >= s.r) {
        return s;
    }
    // 添字和の 2 倍は ll に収まる。係数を掛ける前に 2 で割り、各項の相殺まで幅を保つ。
    const ll len = ll(s.r) - s.l;
    const ll index_sum = (ll(s.l) + s.r - 1) * len / 2;
    s.sum = (ll)(s.sum + (__int128)f.a * index_sum + (__int128)f.b * len);
    return s;
}
inline F composition(F f, F g) {
    return {f.a + g.a, f.b + g.b};
}
inline F id() {
    return F{0, 0};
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
    static S leaf(int i, ll x) { return S{x, i, i + 1}; }

public:
    using lazy::lazy;
    // 葉ごとに異なる端点が必要なので、同じ S を全葉に複製する初期化は禁止する。
    LazySegtree_arith(int, const S&) = delete;
    LazySegtree_arith(int n)
        : lazy(std::in_place, checked_size(n), [](int i) { return leaf(i, 0); }) {}
    LazySegtree_arith(const std::vector<T>& values)
        : lazy(std::in_place, checked_size(values.size()), [&](int i) { return leaf(i, values[i]); }) {}

    /**
     * @brief b, a+b, ..., (r-l-1)a + b を加算
     */
    void apply(int l, int r, F f) {
        if (l != r) {
            f.b = (ll)((__int128)f.b - (__int128)f.a * l);
        }
        lazy::apply(l, r, f);
    }
    /**
     * @brief la + b, (l+1)a + b, ..., (r-1)a + b を加算
     */
    void apply_idx(int l, int r, F f) {
        lazy::apply(l, r, f);
    }
};

} // namespace arith_add

#endif // LazySegtree_arith_add_HPP
