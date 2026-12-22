#ifndef Segtree2DBase_HPP
#define Segtree2DBase_HPP

#include <limits>
#include <stdexcept>

#include "../../Others/GridRect.hpp"

namespace segtree2d_detail {
inline std::size_t storage_size(int h, int w) {
    if (h < 0 || w < 0 || (w && std::size_t(h) > std::numeric_limits<std::size_t>::max() / 4 / w))
        throw std::length_error("Segtree2D: invalid dimensions");
    return std::size_t(h) * w * 4;
}

inline std::size_t capacity(int h, int w) {
    if (!storage_size(h, w)) return 0;
    // 番兵は全体に 1 個。行幅を奇数にし、2 冪幅の盤面でも同じ列の衝突を減らす。
    return (std::size_t(h) * 2 - 1) * (std::size_t(w) * 2 - 1) + 1;
}

inline int low_bit(unsigned x) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_SEGTREE_PORTABLE)
    return __builtin_ctz(x);
#else
    int k = 0;
    while (!(x & 1)) { x >>= 1; ++k; }
    return k;
#endif
}

inline int high_bit(unsigned x) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(MKREEM_SEGTREE_PORTABLE)
    return std::numeric_limits<unsigned>::digits - 1 - __builtin_clz(x);
#else
    int k = 0;
    while (x >>= 1) ++k;
    return k;
#endif
}

// 葉を [n,2n) に詰めた木。可換なので全区間は n が 2 冪でなくても根だけでよい。
// それ以外は両端の葉の最上位の相違ビットで分割し、必要な高さだけを列挙する。
template <class F>
inline void for_nodes(unsigned n, unsigned l, unsigned r, F f) {
    if (l == r) return;
    if (l == 0 && r == n) { f(1u); return; }
    l += n;
    r += n;
    if (r == l + 1) { f(l); return; }
    const int k = high_bit(l ^ (r - 1));
    const unsigned half = 1u << k;
    if (r - l == half * 2) { f(l >> (k + 1)); return; }
    const unsigned mid = (r - 1) & -half;
    for (unsigned m = mid - l; m; m &= m - 1) f(((l - 1) >> low_bit(m)) + 1);
    for (unsigned m = r - mid; m; m &= m - 1) f((r >> low_bit(m)) - 1);
}

struct Nodes {
    unsigned ids[2 * std::numeric_limits<unsigned>::digits];
    int count = 0;

    Nodes(unsigned n, unsigned l, unsigned r) {
        for_nodes(n, l, r, [&](unsigned i) { ids[count++] = i; });
    }
};
} // namespace segtree2d_detail

#endif // Segtree2DBase_HPP
