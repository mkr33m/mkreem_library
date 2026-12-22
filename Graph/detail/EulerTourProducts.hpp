#ifndef EulerTourProducts_HPP
#define EulerTourProducts_HPP

#include <algorithm>
#include <utility>
#include <vector>
#include "../EulerTourIndex.hpp"

namespace euler_tour_detail {

// DFS の行きがけ順に並べ、辺は子頂点と同じ位置に置く。根の辺の枠は単位元。
template <typename S, auto op, auto e, class Seg>
struct SubtreeProducts : EulerTourIndex {
protected:
    // 遅延セグメント木の場合、取得時にも遅延値を子に伝播する。
    mutable Seg vertices, edges;

private:
    template <bool Edge>
    std::vector<S> flatten(const std::vector<S>& values) const {
        check_size(values, size() - int(Edge));
        std::vector<S> a;
        a.reserve(size());
        if constexpr (Edge) a.push_back(e());
        for (int i = int(Edge); i < size(); ++i) {
            const int v = vertex_at(i);
            a.push_back(values[Edge ? vertex_to_edge(v) : v]);
        }
        return a;
    }

    template <bool Edge, bool Outside>
    S ranges_product(int v, int r) const {
        Seg& seg = Edge ? edges : vertices;
        S ans = e();
        auto take = [&](int l, int end) {
            ans = op(std::move(ans), seg.prod(l, end));
        };
        if constexpr (Outside) for_outside(v, Edge, take);
        else for_subtree(v, r, Edge, take);
        return ans;
    }

    template <bool Edge, bool Last, class Pred>
    int boundary(int v, Pred pred) const {
        const int l = in(v) + int(Edge), r = out(v);
        if (l == r) return l;
        Seg& seg = Edge ? edges : vertices;
        if constexpr (Last) return std::max(l, seg.min_left(r, pred));
        else return std::min(r, seg.max_right(l, pred));
    }

    template <bool Edge, bool Last, class Pred>
    int find_bound(int v, Pred pred) const {
        const int i = boundary<Edge, Last>(v, pred) - int(Last);
        if (i < in(v) + int(Edge) || out(v) <= i) return -1;
        const int u = vertex_at(i);
        return Edge ? vertex_to_edge(u) : u;
    }

public:
    template <typename W>
    SubtreeProducts(const Tree<W>& tree)
        : EulerTourIndex(tree), vertices(size()), edges(flatten<true>(edge_values<S, e>(tree, *this))) {}

    template <typename W>
    SubtreeProducts(const Tree<W>& tree, const std::vector<S>& vertex_values)
        : EulerTourIndex(tree), vertices(flatten<false>(vertex_values)),
          edges(flatten<true>(edge_values<S, e>(tree, *this))) {}

    template <typename W>
    SubtreeProducts(const Tree<W>& tree, const std::vector<S>& vertex_values, const std::vector<S>& edge_values_by_id)
        : EulerTourIndex(tree), vertices(flatten<false>(vertex_values)), edges(flatten<true>(edge_values_by_id)) {}

    S get_vertex(int v) const { return vertices.get(in(v)); }
    S get_edge(int i) const { return edges.get(edge_pos(i)); }

    S all_prod_vertex() const { return vertices.all_prod(); }
    S all_prod_edge() const { return edges.all_prod(); }
    S prod_vertex(int v) const {
        return v == get_root() ? vertices.all_prod() : vertices.prod(in(v), out(v));
    }
    S prod_edge(int v) const {
        return v == get_root() ? edges.all_prod() : edges.prod(in(v) + 1, out(v));
    }
    S prod_vertex(int v, int r) const { return ranges_product<false, false>(v, r); }
    S prod_edge(int v, int r) const { return ranges_product<true, false>(v, r); }
    S prod_subtree_vertex(int v) const { return prod_vertex(v); }
    S prod_subtree_edge(int v) const { return prod_edge(v); }
    S prod_subtree_vertex(int v, int r) const { return prod_vertex(v, r); }
    S prod_subtree_edge(int v, int r) const { return prod_edge(v, r); }
    S prod_descendants_vertex(int v) const { return vertices.prod(in(v) + 1, out(v)); }
    S prod_outside_vertex(int v) const { return ranges_product<false, true>(v, get_root()); }
    S prod_outside_edge(int v) const { return ranges_product<true, true>(v, get_root()); }

    // 部分木の範囲に切り詰めた半開区間の右端・左端（DFS 順）を返す。
    template <class Pred>
    int max_right_vertex(int v, Pred pred) const { return boundary<false, false>(v, pred); }
    template <class Pred>
    int min_left_vertex(int v, Pred pred) const { return boundary<false, true>(v, pred); }
    template <class Pred>
    int max_right_edge(int v, Pred pred) const { return boundary<true, false>(v, pred); }
    template <class Pred>
    int min_left_edge(int v, Pred pred) const { return boundary<true, true>(v, pred); }

    // pred(e()) は true。区間を延ばして初めて pred が false となる頂点・辺を返す。
    template <class Pred>
    int find_first_vertex(int v, Pred pred) const { return find_bound<false, false>(v, pred); }
    template <class Pred>
    int find_last_vertex(int v, Pred pred) const { return find_bound<false, true>(v, pred); }
    template <class Pred>
    int find_first_edge(int v, Pred pred) const { return find_bound<true, false>(v, pred); }
    template <class Pred>
    int find_last_edge(int v, Pred pred) const { return find_bound<true, true>(v, pred); }
};

}  // namespace euler_tour_detail

#endif // EulerTourProducts_HPP
