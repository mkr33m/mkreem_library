#ifndef LazySegtree_arith_HPP
#define LazySegtree_arith_HPP

#include <cassert>
#include <vector>
#include <algorithm>
#include "../Others/macros.hpp"
#include <atcoder/lazysegtree>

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

using lazy = atcoder::lazy_segtree<S, op, e, F, mapping, composition, id>;

template <typename T>
struct LazySegtree_arith : lazy {
private:
    // ACL の基底を直接構築し、完成した木の複製を避ける。
    template<class Get>
    static std::vector<S> leaves(std::size_t n, Get get) {
        assert(n < INF);
        std::vector<S> result;
        result.reserve(n);
        for (int i = 0; i < static_cast<int>(n); ++i) {
            const ll x = get(i);
            result.push_back(S{x, x, x, i, i + 1});
        }
        return result;
    }

public:
    using lazy::lazy;
    LazySegtree_arith(int n) : lazy(leaves(n, [](int) { return 0; })) {}
    LazySegtree_arith(const std::vector<T>& values)
        : lazy(leaves(values.size(), [&](int i) { return values[i]; })) {}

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
