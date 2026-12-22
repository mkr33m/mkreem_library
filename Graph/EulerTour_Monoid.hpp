#ifndef EulerTour_Monoid_HPP
#define EulerTour_Monoid_HPP

#include <utility>
#include "EulerTourIndex.hpp"
#include "detail/EulerTourProducts.hpp"
#include "detail/EulerTourPath.hpp"
#include "../DataStructure/Segtree.hpp"

/** @brief 部分木に含まれる頂点・辺の積（非可換モノイド可） */
template <typename S, S (*op)(S, S), S (*e)()>
struct EulerTour_Monoid : euler_tour_detail::SubtreeProducts<S, op, e, Segtree<S, op, e>> {
private:
    using Base = euler_tour_detail::SubtreeProducts<S, op, e, Segtree<S, op, e>>;
    mutable euler_tour_detail::PathProduct<S, op, e> path_vertex, path_edge;

public:
    using Base::Base;
    void set_vertex(int v, S x) {
        this->vertices.set(this->in(v), x);
        path_vertex.set(*this, v, x);
    }
    void set_edge(int i, S x) {
        const int v = this->edge_to_vertex(i);
        this->edges.set(this->edge_pos(i), x);
        path_edge.set(*this, v, x);
    }
    void add_vertex(int v, S x) { set_vertex(v, op(this->get_vertex(v), std::move(x))); }
    void add_edge(int i, S x) { set_edge(i, op(this->get_edge(i), std::move(x))); }

    // 任意パス用の補助木は、頂点・辺ごとに初回の問い合わせで構築する。
    void prepare_path_vertex() const { (void)path_prod_vertex(this->get_root(), this->get_root()); }
    void prepare_path_edge() const { (void)path_prod_edge(this->get_root(), this->get_root()); }
    S path_prod_vertex(int u, int v) const {
        return path_vertex.prod(*this, u, v, false, [&](int x) { return this->get_vertex(x); });
    }
    S path_prod_edge(int u, int v) const {
        return path_edge.prod(*this, u, v, true, [&](int i) { return this->get_edge(i); });
    }
};

#endif // EulerTour_Monoid_HPP
