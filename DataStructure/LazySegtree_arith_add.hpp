#ifndef LazySegtree_arith_add_HPP
#define LazySegtree_arith_add_HPP

#include <algorithm>
#include <cassert>
#include <vector>
#include "../Others/macros.hpp"
#include <atcoder/lazysegtree>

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
            result.push_back(S{x, i, i + 1});
        }
        return result;
    }

public:
    using lazy::lazy;
    LazySegtree_arith(int n) : lazy(leaves(n, [](int) { return 0; })) {}
    LazySegtree_arith(const std::vector<T>& values)
        : lazy(leaves(values.size(), [&](int i) { return values[i]; })) {}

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
