#ifndef EulerTour_AbelianGroup_HPP
#define EulerTour_AbelianGroup_HPP

#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>
#include "EulerTourIndex.hpp"

namespace euler_tour_detail {

// 部分木積用の点列と、根からの積用の差分列をそれぞれ長さ N で管理する。
template <class S, auto op, auto e, auto inv>
class AbelianData {
    std::vector<S> values, points, delta;

    static void build(std::vector<S>& a) {
        const int n = int(a.size());
        for (int i = 0; i < n; ++i) {
            int j = i | (i + 1);
            if (j < n) a[j] = op(a[j], a[i]);
        }
    }
    static S prefix(const std::vector<S>& a, int end) {
        S res = e();
        for (; end; end &= end - 1) res = op(std::move(res), a[end - 1]);
        return res;
    }

public:
    explicit AbelianData(int n) : values(n, e()), points(n, e()), delta(n, e()) {}

    void init(const EulerTourIndex& t, const std::vector<S>& a, bool edges) {
        check_size(a, t.size() - int(edges));
        for (int i = int(edges); i < t.size(); ++i) {
            int v = t.vertex_at(i), end = t.out(v);
            const S& x = a[edges ? t.vertex_to_edge(v) : v];
            values[i] = points[i] = x;
            delta[i] = op(delta[i], x);
            if (end < t.size()) delta[end] = op(delta[end], inv(x));
        }
        build(points);
        build(delta);
    }

    S get(int i) const { return values[i]; }
    S root_prod(int i) const { return prefix(delta, i + 1); }
    S prod(int l, int r) const {
        if (l == r) return e();
        if (l + 1 == r) return values[l];
        if (!l) return prefix(points, r);
        // 左右で重なる Fenwick 木のノードは相殺される。
        S x = e(), y = e();
        while (l != r) {
            if (l < r) {
                y = op(std::move(y), points[r - 1]);
                r &= r - 1;
            } else {
                x = op(std::move(x), points[l - 1]);
                l &= l - 1;
            }
        }
        return op(inv(std::move(x)), std::move(y));
    }

    void update(int l, int r, S value, S change) {
        const int n = int(points.size());
        values[l] = std::move(value);
        for (int i = l; i < n; i |= i + 1) points[i] = op(points[i], change);
        // 差分の 2 点が同じノードに合流したら、それ以上の更新は不要。
        const S undo = inv(change);
        while (l != r && (l < n || r < n)) {
            if (l < r) {
                delta[l] = op(delta[l], change);
                l |= l + 1;
            } else {
                delta[r] = op(delta[r], undo);
                r |= r + 1;
            }
        }
    }
};
} // namespace euler_tour_detail

/** @brief 可換群の一点更新、部分木積、経路積 */
template <class S, auto op, auto e, auto inv>
class EulerTour_AbelianGroup : public EulerTourIndex {
    using Data = euler_tour_detail::AbelianData<S, op, e, inv>;
    Data vertices, edges;

    void set(Data& data, int v, S x) {
        S change = op(inv(data.get(in(v))), x);
        data.update(in(v), out(v), std::move(x), std::move(change));
    }
    void add(Data& data, int v, S x) {
        S value = op(data.get(in(v)), x);
        data.update(in(v), out(v), std::move(value), std::move(x));
    }
    S path(const Data& data, int u, int v, bool edge) const {
        if (u == v) return edge ? e() : data.get(in(u));
        int w = lca(u, v);
        S cancel = inv(data.root_prod(in(w)));
        if (u == w) std::swap(u, v);
        S res = op(data.root_prod(in(u)), cancel);
        if (v != w) res = op(res, op(data.root_prod(in(v)), cancel));
        return edge ? res : op(res, data.get(in(w)));
    }
    S subtree(const Data& data, int v, int r, bool edge) const {
        S res = e();
        for_subtree(v, r, edge, [&](int l, int end) { res = op(res, data.prod(l, end)); });
        return res;
    }
    S outside(const Data& data, int v, bool edge) const {
        S res = e();
        for_outside(v, edge, [&](int l, int end) { res = op(res, data.prod(l, end)); });
        return res;
    }

public:
    template <class W>
    explicit EulerTour_AbelianGroup(const Tree<W>& tree)
        : EulerTourIndex(tree), vertices(size()), edges(size()) {
        edges.init(*this, euler_tour_detail::edge_values<S, e>(tree, *this), true);
    }
    template <class W>
    EulerTour_AbelianGroup(const Tree<W>& tree, const std::vector<S>& a)
        : EulerTour_AbelianGroup(tree) {
        vertices.init(*this, a, false);
    }
    template <class W>
    EulerTour_AbelianGroup(const Tree<W>& tree, const std::vector<S>& a, const std::vector<S>& b)
        : EulerTourIndex(tree), vertices(size()), edges(size()) {
        vertices.init(*this, a, false);
        edges.init(*this, b, true);
    }

    S get_vertex(int v) const { return vertices.get(in(v)); }
    S get_edge(int i) const { return edges.get(edge_pos(i)); }
    void set_vertex(int v, S x) { set(vertices, v, std::move(x)); }
    void set_edge(int i, S x) { set(edges, edge_to_vertex(i), std::move(x)); }
    void add_vertex(int v, S x) { add(vertices, v, std::move(x)); }
    void add_edge(int i, S x) { add(edges, edge_to_vertex(i), std::move(x)); }

    S prod_vertex(int v) const { return vertices.root_prod(in(v)); }
    S prod_edge(int v) const { return edges.root_prod(in(v)); }
    S path_prod_vertex(int u, int v) const { return path(vertices, u, v, false); }
    S path_prod_edge(int u, int v) const { return path(edges, u, v, true); }
    S ancestor_prod_vertex(int a, int v) const {
        assert(is_ancestor(a, v));
        return a == get_root() ? prod_vertex(v) : op(inv(prod_vertex(parent(a))), prod_vertex(v));
    }
    S ancestor_prod_edge(int a, int v) const {
        assert(is_ancestor(a, v));
        return op(inv(prod_edge(a)), prod_edge(v));
    }

    S prod_subtree_vertex(int v) const { return vertices.prod(in(v), out(v)); }
    S prod_subtree_edge(int v) const { return edges.prod(in(v) + 1, out(v)); }
    S prod_subtree_vertex(int v, int r) const { return subtree(vertices, v, r, false); }
    S prod_subtree_edge(int v, int r) const { return subtree(edges, v, r, true); }
    S prod_descendants_vertex(int v) const { return vertices.prod(in(v) + 1, out(v)); }
    S prod_outside_vertex(int v) const { return outside(vertices, v, false); }
    S prod_outside_edge(int v) const { return outside(edges, v, true); }
    S all_prod_vertex() const { return vertices.prod(0, size()); }
    S all_prod_edge() const { return edges.prod(0, size()); }
};

namespace euler_tour_detail {
template <class S>
struct SumOps {
    static S zero() { return S(0); }
    // 符号付き整数の中間値（最小値の逆元を含む）は符号なしで計算する。
    static S add(S x, S y) {
        if constexpr (std::is_integral_v<S> && std::is_signed_v<S>) {
            using U = std::make_unsigned_t<S>;
            return static_cast<S>(U(x) + U(y));
        } else return x + y;
    }
    static S neg(S x) {
        if constexpr (std::is_integral_v<S> && std::is_signed_v<S>) {
            using U = std::make_unsigned_t<S>;
            return static_cast<S>(U(0) - U(x));
        } else return -x;
    }
};
template <class S>
struct XorOps {
    static S zero() { return S(0); }
    static S combine(S x, S y) { return x ^ y; }
    static S inv(S x) { return x; }
};
template <class S>
using SumBase = EulerTour_AbelianGroup<S, SumOps<S>::add, SumOps<S>::zero, SumOps<S>::neg>;
} // namespace euler_tour_detail

template <class S = long long>
struct EulerTourSum : euler_tour_detail::SumBase<S> {
    using Base = euler_tour_detail::SumBase<S>;
    using Base::Base;
    S subtree_sum_vertex(int v) const { return this->prod_subtree_vertex(v); }
    S subtree_sum_edge(int v) const { return this->prod_subtree_edge(v); }
    S subtree_sum_vertex(int v, int r) const { return this->prod_subtree_vertex(v, r); }
    S subtree_sum_edge(int v, int r) const { return this->prod_subtree_edge(v, r); }
    S path_sum_vertex(int u, int v) const { return this->path_prod_vertex(u, v); }
    S path_sum_edge(int u, int v) const { return this->path_prod_edge(u, v); }
};

template <class S = long long>
using EulerTourXor = EulerTour_AbelianGroup<S, euler_tour_detail::XorOps<S>::combine,
    euler_tour_detail::XorOps<S>::zero, euler_tour_detail::XorOps<S>::inv>;

#endif // EulerTour_AbelianGroup_HPP
