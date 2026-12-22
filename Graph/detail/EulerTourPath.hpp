#ifndef EulerTourPath_HPP
#define EulerTourPath_HPP

#include <optional>
#include <utility>
#include <vector>
#include "../EulerTourIndex.hpp"
#include "../../DataStructure/Segtree.hpp"

namespace euler_tour_detail {
// DFS 順を変えずに非可換モノイドの経路積を扱う。経路を使う側だけ初回に構築。
template <class S, auto op, auto e>
class PathProduct {
    using Pair = std::pair<S, S>;
    static Pair identity() { return {e(), e()}; }
    static Pair combine(const Pair& a, const Pair& b) {
        return {op(a.first, b.first), op(b.second, a.second)};
    }
    std::optional<Segtree<Pair, combine, identity>> seg;

public:
    void set(const EulerTourIndex& t, int v, const S& value) {
        if (seg) seg->set(t.chain_pos(v), {value, value});
    }

    template <class Get>
    S prod(const EulerTourIndex& t, int u, int v, bool edges, Get get) {
        if (!seg) {
            std::vector<Pair> a(t.size(), identity());
            for (int x = 0; x < t.size(); ++x) {
                if (edges && x == t.get_root()) continue;
                S value = get(edges ? t.vertex_to_edge(x) : x);
                a[t.chain_pos(x)] = {value, value};
            }
            seg.emplace(a);
        }
        S left = e(), right = e();
        while (t.chain_head(u) != t.chain_head(v)) {
            int a = t.chain_head(u), b = t.chain_head(v);
            if (t.depth(a) >= t.depth(b)) {
                left = op(std::move(left), seg->prod(t.chain_pos(a), t.chain_pos(u) + 1).second);
                u = t.parent(a);
            } else {
                right = op(seg->prod(t.chain_pos(b), t.chain_pos(v) + 1).first, std::move(right));
                v = t.parent(b);
            }
        }
        int i = t.chain_pos(u), j = t.chain_pos(v);
        S mid = i <= j ? seg->prod(i + int(edges), j + 1).first
                       : seg->prod(j + int(edges), i + 1).second;
        return op(op(std::move(left), std::move(mid)), std::move(right));
    }
};
} // namespace euler_tour_detail

#endif // EulerTourPath_HPP
