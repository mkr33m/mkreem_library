#ifndef SegtreeNodes_HPP
#define SegtreeNodes_HPP

#include <limits>

namespace segtree_nodes_detail {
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

// 葉を [n,2n) に詰めた木。全区間は根だけを返す。列挙順は座標順とは限らない。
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
} // namespace segtree_nodes_detail

#endif // SegtreeNodes_HPP
