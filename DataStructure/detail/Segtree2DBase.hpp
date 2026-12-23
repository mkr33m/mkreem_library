#ifndef Segtree2DBase_HPP
#define Segtree2DBase_HPP

#include <limits>
#include <stdexcept>

#include "../../Others/GridRect.hpp"
#include "SegtreeNodes.hpp"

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

using segtree_nodes_detail::low_bit;
using segtree_nodes_detail::high_bit;
using segtree_nodes_detail::for_nodes;

struct Nodes {
    unsigned ids[2 * std::numeric_limits<unsigned>::digits];
    int count = 0;

    Nodes(unsigned n, unsigned l, unsigned r) {
        for_nodes(n, l, r, [&](unsigned i) { ids[count++] = i; });
    }
};
} // namespace segtree2d_detail

#endif // Segtree2DBase_HPP
