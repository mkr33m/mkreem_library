#ifndef EulerTour_Group_HPP
#define EulerTour_Group_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>
#include "./EulerTourIndex.hpp"

/**
 * @brief 群の頂点・辺の一点更新と、根からの積・任意の 2 頂点間の経路積
 */
template <typename S, S (*op)(S, S), S (*e)(), S (*inv)(S)>
struct EulerTour_Group : EulerTourIndex {
private:
    // 入場に x、退場に inv(x) を置く。逆順積でも完全な部分木は単位元になる。
    // 順方向・逆方向で葉を共有し、逆順積を持つのは内部ノードだけ。
    struct EventTree {
        using Index = std::size_t;
        Index base = 1;
        std::vector<S> forward;
        mutable std::vector<S> backward;

        explicit EventTree(int n) {
            const Index m = Index(n) * 2;
            while (base < m) base <<= 1;
            forward.assign(base + m, e());
        }

        S get(int t) const { return forward[base + t]; }

        template <bool Both>
        void pull(Index k) {
            const Index i = k << 1;
            forward[k] = op(forward[i], forward[i + 1]);
            if constexpr (Both) {
                const auto& rev = i < base ? backward : forward;
                backward[k] = op(rev[i + 1], rev[i]);
            }
        }

        void put(int first, int last, S x) {
            forward[base + last] = inv(x);
            forward[base + first] = std::move(x);
        }

        template <bool Reverse>
        void build_into(std::vector<S>& data) const {
            Index end = forward.size();
            for (Index start = base; start > 1; start >>= 1) {
                const auto& src = start == base ? forward : data;
                for (Index k = start >> 1; k < (end >> 1); ++k) {
                    const Index i = k << 1;
                    if constexpr (Reverse) data[k] = op(src[i + 1], src[i]);
                    else data[k] = op(src[i], src[i + 1]);
                }
                if (end & 1) data[end >> 1] = src[end - 1];
                end = (end + 1) >> 1;
            }
        }

        void build() { build_into<false>(forward); }

        // 根・祖先からの問い合わせだけなら逆順積の領域も更新も不要。
        void prepare_backward() const {
            if (!backward.empty()) return;
            std::vector<S> rev(base, e());
            build_into<true>(rev);
            backward.swap(rev);
        }

        template <bool Both>
        void update(int first, int last) {
            // 両端を含む区間の積は不変。共通祖先に着く手前で打ち切る。
            Index i = (base + first) >> 1, j = (base + last) >> 1;
            while (i != j) {
                pull<Both>(i);
                pull<Both>(j);
                i >>= 1;
                j >>= 1;
            }
        }

        void set(int first, int last, S x) {
            put(first, last, std::move(x));
            if (backward.empty()) update<false>(first, last);
            else update<true>(first, last);
        }

        static int trailing_zeros(unsigned int x) {
#if defined(__GNUC__) || defined(__clang__)
            return __builtin_ctz(x);
#else
            int k = 0;
            while (!(x & 1)) { ++k; x >>= 1; }
            return k;
#endif
        }

        static int highest_bit(unsigned int x) {
#if defined(__GNUC__) || defined(__clang__)
            return std::numeric_limits<unsigned int>::digits - 1 - __builtin_clz(x);
#else
            int k = 0;
            while (x >>= 1) ++k;
            return k;
#endif
        }

        template <bool Reverse>
        S node(Index k) const {
            if constexpr (Reverse) {
                if (k < base) return backward[k];
            }
            return forward[k];
        }

        template <bool Reverse>
        static S join(S x, S y) {
            if constexpr (Reverse) return op(std::move(y), std::move(x));
            return op(std::move(x), std::move(y));
        }

        // Segtree と同様、区間の両端から必要なノードだけを取り出す。
        template <bool Reverse>
        S fold_left(Index end, unsigned int mask) const {
            S acc = node<Reverse>((end >> trailing_zeros(mask)) - 1);
            while ((mask &= mask - 1) != 0)
                acc = join<Reverse>(node<Reverse>((end >> trailing_zeros(mask)) - 1), std::move(acc));
            return acc;
        }

        S prefix(int r) const { return fold_left<false>(base + r, r); }

        template <bool Reverse>
        S prod(int l, int r) const {
            if (l == r) return e();
            if (l + 1 == r) return get(l);
            if (l == 0) return fold_left<Reverse>(base + r, r);
            const int h = highest_bit(l ^ (r - 1));
            const Index width = Index(1) << h;
            const Index i = base + l, j = base + r;
            if (j - i == 2 * width) return node<Reverse>(i >> (h + 1));
            const Index mid = (j - 1) & ~(width - 1);
            unsigned int mask = static_cast<unsigned int>(mid - i);
            S left = node<Reverse>(i >> trailing_zeros(mask));
            while ((mask &= mask - 1) != 0) {
                const Index k = ((i - 1) >> trailing_zeros(mask)) + 1;
                left = join<Reverse>(std::move(left), node<Reverse>(k));
            }
            return join<Reverse>(std::move(left), fold_left<Reverse>(j, static_cast<unsigned int>(j - mid)));
        }
    };

    // 頻繁に参照するイベント位置を頂点番号と辺 ID から直接引けるようにする。
    struct Times {
        int first, last;
        bool contains(int t) const { return first <= t && t <= last; }
        // 根の辺イベントは単位元なので、含めて前置積として読める。
        int path_start(bool edge) const { return first + (edge && first != 0); }
    };
    std::vector<Times> vertex_time, edge_time;
    EventTree vertices, edges;

    void init_times() {
        vertex_time.resize(size());
        edge_time.resize(size() - 1);
        for (int v = 0; v < size(); ++v) {
            vertex_time[v] = {enter(v), leave(v)};
            if (v != get_root()) edge_time[vertex_to_edge(v)] = vertex_time[v];
        }
    }

    void init_vertices(const std::vector<S>& values) {
        euler_tour_detail::check_size(values, size());
        for (int v = 0; v < size(); ++v) vertices.put(enter(v), leave(v), values[v]);
        vertices.build();
    }

    void init_edges(const std::vector<S>& values) {
        euler_tour_detail::check_size(values, size() - 1);
        for (int i = 0; i < size() - 1; ++i) {
            int v = edge_to_vertex(i);
            edges.put(enter(v), leave(v), values[i]);
        }
        edges.build();
    }

    template <bool Edge>
    S path_prod(const EventTree& data, int u, int v) const {
        assert(0 <= u && u < size() && 0 <= v && v < size());
        data.prepare_backward();
        const auto tu = vertex_time[u], tv = vertex_time[v];
        if (tu.contains(tv.first))
            return data.template prod<false>(tu.first + Edge, tv.first + 1);
        if (tv.contains(tu.first))
            return data.template prod<true>(tv.first + Edge, tu.first + 1);

        // u から上り、先頭 h の部分木が v を含む最初の重パスに LCA がある。
        // 両端からそこまで上り、最後に通った軽辺の子をそれぞれ覚える。
        int x = u, y = v, cx = u, cy = v;
        int h = chain_head(x);
        while (!vertex_time[h].contains(tv.first)) {
            cx = h;
            x = parent(h);
            h = chain_head(x);
        }
        while (chain_head(y) != h) {
            cy = chain_head(y);
            y = parent(cy);
        }

        // x, y のうち入場が早い方が LCA。軽辺側はその子から読み始め、
        // それより前の兄弟部分木（順方向・逆方向とも積は単位元）を飛ばす。
        const auto tx = vertex_time[x], ty = vertex_time[y];
        const int l = tx.first <= ty.first ? vertex_time[cx].first : ty.path_start(Edge);
        const int r = ty.first <= tx.first ? vertex_time[cy].first : tx.path_start(Edge);
        S up = data.template prod<true>(l, tu.first + 1);
        if constexpr (!Edge) {
            // 両側が軽辺なら、どちらの区間にも LCA が入らない。
            if (x == y) up = op(std::move(up), data.get(tx.first));
        }
        return op(std::move(up), data.template prod<false>(r, tv.first + 1));
    }

public:
    template <typename W>
    EulerTour_Group(const Tree<W>& tree)
        : EulerTourIndex(tree), vertices(size()), edges(size()) {
        init_times();
        init_edges(euler_tour_detail::edge_values<S, e>(tree, *this));
    }

    template <typename W>
    EulerTour_Group(const Tree<W>& tree, const std::vector<S>& vertex_values)
        : EulerTour_Group(tree) {
        init_vertices(vertex_values);
    }

    template <typename W>
    EulerTour_Group(const Tree<W>& tree, const std::vector<S>& vertex_values,
                    const std::vector<S>& edge_values)
        : EulerTourIndex(tree), vertices(size()), edges(size()) {
        init_times();
        init_vertices(vertex_values);
        init_edges(edge_values);
    }

    void set_vertex(int v, S val) {
        assert(0 <= v && v < size());
        auto t = vertex_time[v];
        vertices.set(t.first, t.last, std::move(val));
    }
    void add_vertex(int v, S val) { set_vertex(v, op(get_vertex(v), std::move(val))); }
    S get_vertex(int v) const { assert(0 <= v && v < size()); return vertices.get(vertex_time[v].first); }

    void set_edge(int i, S val) {
        assert(0 <= i && i < size() - 1);
        auto t = edge_time[i];
        edges.set(t.first, t.last, std::move(val));
    }
    void add_edge(int i, S val) { set_edge(i, op(get_edge(i), std::move(val))); }
    S get_edge(int i) const { assert(0 <= i && i < size() - 1); return edges.get(edge_time[i].first); }

    S prod_vertex(int v) const { assert(0 <= v && v < size()); return vertices.prefix(vertex_time[v].first + 1); }
    S prod_edge(int v) const { assert(0 <= v && v < size()); return edges.prefix(vertex_time[v].first + 1); }

    S ancestor_prod_vertex(int a, int v) const {
        assert(is_ancestor(a, v));
        return vertices.template prod<false>(enter(a), enter(v) + 1);
    }
    S ancestor_prod_edge(int a, int v) const {
        assert(is_ancestor(a, v));
        return edges.template prod<false>(enter(a) + 1, enter(v) + 1);
    }

    void prepare_path_vertex() const { vertices.prepare_backward(); }
    void prepare_path_edge() const { edges.prepare_backward(); }
    S path_prod_vertex(int u, int v) const { return path_prod<false>(vertices, u, v); }
    S path_prod_edge(int u, int v) const { return path_prod<true>(edges, u, v); }
};

#endif // EulerTour_Group_HPP
