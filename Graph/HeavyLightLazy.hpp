#ifndef HeavyLightLazy_HPP
#define HeavyLightLazy_HPP

#include <type_traits>
#include <utility>
#include <vector>
#include "EulerTourIndex.hpp"
#include "../DataStructure/LazySegtree.hpp"

// 1 本の木で頂点または辺を管理する。辺の初期値・一点操作は入力順の辺 ID。
enum class HeavyLightTarget { Vertex, Edge };

namespace heavy_light_lazy_detail {

template <class Ops>
class Table : public lazy_segtree_detail::Tree<Ops> {
    using Base = lazy_segtree_detail::Tree<Ops>;
public:
    template <class Init>
    Table(int n, Init init) : Base(n, init) {}
    using Base::update;
    using Base::get_node;
    using Base::set_leaf;
    using Base::update_point;
};

template <class T, class Ops>
class Base : public EulerTourIndex {
    bool edges_;

    int id_at(int i) const {
        const int v = vertex_at(i + int(edges_));
        return edges_ ? vertex_to_edge(v) : v;
    }
    int checked_size(const std::vector<T>& a) const {
        const int n = size() - int(edges_);
        euler_tour_detail::check_size(a, n);
        return n;
    }

protected:
    using Node = typename Ops::Node;
    using Tag = typename Ops::Tag;
    Table<Ops> seg;

    template <class W>
    Base(const Tree<W>& tree, const std::vector<T>& a, HeavyLightTarget target)
        : EulerTourIndex(tree, Order::HeavyFirst), edges_(target == HeavyLightTarget::Edge),
          seg(checked_size(a), [&](int i) -> decltype(auto) { return a[id_at(i)]; }) {}

    // 頂点は 0、辺は木の重みから構築。未 build の木でも辺を一度だけ走査する。
    template <class W>
    Base(const Tree<W>& tree, HeavyLightTarget target)
        : EulerTourIndex(tree, Order::HeavyFirst), edges_(target == HeavyLightTarget::Edge),
          seg(make_table(tree)) {}

    template <class W>
    Table<Ops> make_table(const Tree<W>& tree) const {
        if (!edges_) return Table<Ops>(size(), [](int) { return T{}; });
        if constexpr (!std::is_constructible_v<T, const W&>) {
            throw std::invalid_argument("HeavyLightLazy: incompatible edge weight type");
        } else {
            auto a = euler_tour_detail::edge_values<T, zero>(tree, *this);
            return Table<Ops>(size() - 1, [&](int i) { return a[id_at(i)]; });
        }
    }
    static T zero() { return T{}; }

    int pos(int i) const { return edges_ ? edge_pos(i) - 1 : in(i); }

    void update_path(int u, int v, const Tag& f) {
        for_each_path(u, v, edges_, [&](int l, int r) {
            seg.update(l - int(edges_), r - int(edges_), f);
        });
    }
    void update_subtree(int v, const Tag& f) {
        // 辺は子に置き、根に対応する空き 1 要素を詰めた。境界の親辺を含めない。
        seg.update(in(v), out(v) - int(edges_), f);
    }
    template <class S, class Merge>
    S fold_path(int u, int v, S result, Merge merge) const {
        for_each_path(u, v, edges_, [&](int l, int r, bool rev) {
            result = merge(result, seg.prod(l - int(edges_), r - int(edges_)), rev);
        });
        return result;
    }
    Node fold_subtree(int v) const { return seg.prod(in(v), out(v) - int(edges_)); }

public:
    bool on_edges() const { return edges_; }
};

} // namespace heavy_light_lazy_detail

// 区間加算・代入と和・最小・最大。値は T、区間和と演算途中の和は Sum に収める。
template <class T = long long, class Sum = std::conditional_t<
    std::is_integral_v<T> && sizeof(T) <= 4, long long, T>>
class HeavyLightLazy : public heavy_light_lazy_detail::Base<T, lazy_segtree_detail::AddSet<T, Sum>> {
    using Ops = lazy_segtree_detail::AddSet<T, Sum>;
    using Base = heavy_light_lazy_detail::Base<T, Ops>;

public:
    using Node = typename Ops::Node;
    template <class W>
    explicit HeavyLightLazy(const Tree<W>& tree, HeavyLightTarget target = HeavyLightTarget::Vertex)
        : Base(tree, target) {}
    template <class W>
    HeavyLightLazy(const Tree<W>& tree, const std::vector<T>& a,
                   HeavyLightTarget target = HeavyLightTarget::Vertex)
        : Base(tree, a, target) {}

    T get(int i) {
        int p = this->pos(i);
        return this->seg.prod(p, p + 1).min;
    }
    void set(int i, T x) {
        int p = this->pos(i);
        this->seg.update(p, p + 1, {x, true});
    }
    void add_path(int u, int v, T x) { this->update_path(u, v, {x, false}); }
    void assign_path(int u, int v, T x) { this->update_path(u, v, {x, true}); }
    void add_subtree(int v, T x) { this->update_subtree(v, {x, false}); }
    void assign_subtree(int v, T x) { this->update_subtree(v, {x, true}); }

    Node prod_path(int u, int v) {
        return this->fold_path(u, v, Node{}, [](const Node& a, const Node& b, bool) {
            return Ops::merge(a, b);
        });
    }
    Node prod_subtree(int v) { return this->fold_subtree(v); }
    Sum sum_path(int u, int v) { return prod_path(u, v).sum; }
    Sum sum_subtree(int v) { return prod_subtree(v).sum; }
    T min_path(int u, int v) { return prod_path(u, v).min; }
    T min_subtree(int v) { return prod_subtree(v).min; }
    T max_path(int u, int v) { return prod_path(u, v).max; }
    T max_subtree(int v) { return prod_subtree(v).max; }
};

// パス積は u から v の順、部分木積は重い子を先に訪れる DFS 順。
// op が可換なら Commutative=true で逆順の保持と計算を省ける。作用の合成順は不変。
template <class Action, bool Commutative = false>
class HeavyLightLazyFor : public heavy_light_lazy_detail::Base<typename Action::S,
        lazy_segtree_detail::Monoid<Action, !Commutative>> {
    using Ops = lazy_segtree_detail::Monoid<Action, !Commutative>;
    using Base = heavy_light_lazy_detail::Base<typename Action::S, Ops>;

public:
    using S = typename Action::S;
    using F = typename Action::F;
    using action_type = Action;

    template <class W>
    HeavyLightLazyFor(const Tree<W>& tree, const std::vector<S>& a,
                      HeavyLightTarget target = HeavyLightTarget::Vertex)
        : Base(tree, a, target) {}

    S get(int i) const { return this->seg.get_node(this->pos(i)).forward; }
    void set(int i, const S& x) { this->seg.set_leaf(this->pos(i), x); }
    void apply(int i, const F& f) { this->seg.update_point(this->pos(i), Ops::wrap(f)); }
    void apply_path(int u, int v, const F& f) { this->update_path(u, v, Ops::wrap(f)); }
    void apply_subtree(int v, const F& f) { this->update_subtree(v, Ops::wrap(f)); }
    S prod_path(int u, int v) const {
        return this->fold_path(u, v, S(Action::e()), [](const S& a, const typename Ops::Node& b, bool rev) {
            if constexpr (Commutative) return Action::op(a, b.forward);
            else return Action::op(a, rev ? b.backward : b.forward);
        });
    }
    S prod_subtree(int v) const { return this->fold_subtree(v).forward; }
};

template <class S, auto op, auto e, class F, auto mapping, auto composition>
class HeavyLightLazyMonoid : public HeavyLightLazyFor<LazyAction<S, op, e, F, mapping, composition>> {
    using Base = HeavyLightLazyFor<LazyAction<S, op, e, F, mapping, composition>>;
public:
    using Base::Base;
};

#endif // HeavyLightLazy_HPP
