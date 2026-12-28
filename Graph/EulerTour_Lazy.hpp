#ifndef EulerTour_Lazy_HPP
#define EulerTour_Lazy_HPP

#include <utility>
#include <vector>
#include "../DataStructure/LazySegtree.hpp"
#include "EulerTourIndex.hpp"
#include "detail/EulerTourProducts.hpp"

/** @brief 遅延セグメント木で部分木の頂点・辺に作用させ、区間積を取得する */
template <typename S, auto op, auto e, typename F, auto mapping, auto composition, auto id>
struct EulerTour_Lazy : euler_tour_detail::SubtreeProducts<S, op, e,
        LazySegtree<S, op, e, F, mapping, composition, id>> {
private:
    using Seg = LazySegtree<S, op, e, F, mapping, composition, id>;
    using Base = euler_tour_detail::SubtreeProducts<S, op, e, Seg>;

public:
    using Base::Base;

    void set_vertex(int v, S x) { this->vertices.set(this->in(v), std::move(x)); }
    void set_edge(int i, S x) { this->edges.set(this->edge_pos(i), std::move(x)); }
    void add_vertex(int v, S x) { set_vertex(v, op(this->get_vertex(v), std::move(x))); }
    void add_edge(int i, S x) { set_edge(i, op(this->get_edge(i), std::move(x))); }

    void apply_vertex(int v, F f) { this->vertices.apply(this->in(v), f); }
    void apply_edge(int i, F f) { this->edges.apply(this->edge_pos(i), f); }
    void apply_subtree_vertex(int v, F f) {
        this->vertices.apply(this->in(v), this->out(v), f);
    }
    void apply_subtree_edge(int v, F f) {
        this->edges.apply(this->in(v) + 1, this->out(v), f);
    }
    void apply_descendants_vertex(int v, F f) {
        this->vertices.apply(this->in(v) + 1, this->out(v), f);
    }
    void apply_subtree_vertex(int v, F f, int r) {
        this->for_subtree(v, r, false, [&](int l, int end) { this->vertices.apply(l, end, f); });
    }
    void apply_subtree_edge(int v, F f, int r) {
        this->for_subtree(v, r, true, [&](int l, int end) { this->edges.apply(l, end, f); });
    }
    void apply_outside_vertex(int v, F f) {
        this->for_outside(v, false, [&](int l, int end) { this->vertices.apply(l, end, f); });
    }
    void apply_outside_edge(int v, F f) {
        this->for_outside(v, true, [&](int l, int end) { this->edges.apply(l, end, f); });
    }
};

#endif // EulerTour_Lazy_HPP
