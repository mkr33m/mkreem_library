#ifndef RerootingDP_HPP
#define RerootingDP_HPP

#include <cassert>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

namespace rerooting_detail {
enum class Mode { Ordered, Commutative, Group, Extreme };

template <Mode M, class Op, class Extra = std::nullptr_t>
struct Policy {
    Op op;
    Extra extra;

    template <class T>
    T operator()(const T& a, const T& b) { return op(a, b); }
};

template <class> inline constexpr Mode mode = Mode::Ordered;
template <Mode M, class Op, class Extra>
inline constexpr Mode mode<Policy<M, Op, Extra>> = M;

template <class G, class = void>
struct HasOrder : std::false_type {};
template <class G>
struct HasOrder<G, std::void_t<decltype(std::declval<G&>().get_order()),
                             decltype(std::declval<G&>().get_parent(0)),
                             decltype(std::declval<G&>().get_root())>> : std::true_type {};
} // namespace rerooting_detail

struct RerootingBuiltTree {};
inline constexpr RerootingBuiltTree rerooting_built_tree{};

// 演算の性質が分かっている場合のみ merge の代わりに指定する。
template <class Op>
auto rerooting_commutative(Op op) {
    using namespace rerooting_detail;
    return Policy<Mode::Commutative, Op>{std::move(op), nullptr};
}

template <class Op, class Inverse>
auto rerooting_group(Op op, Inverse inverse) {
    using namespace rerooting_detail;
    return Policy<Mode::Group, Op, Inverse>{std::move(op), std::move(inverse)};
}

template <class T>
auto rerooting_sum() {
    using namespace rerooting_detail;
    return Policy<Mode::Group, std::plus<T>, std::minus<T>>{};
}

template <class T>
auto rerooting_xor() {
    using namespace rerooting_detail;
    return Policy<Mode::Group, std::bit_xor<T>, std::bit_xor<T>>{};
}

namespace rerooting_detail {
template <class T, class Better>
auto extreme() {
    auto best = [](const T& a, const T& b) { return Better{}(b, a) ? b : a; };
    return Policy<Mode::Extreme, decltype(best), Better>{best, {}};
}
} // namespace rerooting_detail

template <class T>
auto rerooting_max() { return rerooting_detail::extreme<T, std::greater<T>>(); }

template <class T>
auto rerooting_min() { return rerooting_detail::extreme<T, std::less<T>>(); }

// T は辺の寄与、V は頂点を加えた値。既存の 5 引数では V = T。
template <class Tree, class T, class Merge, class AddEdge, class AddRoot, class V = T>
struct RerootingDP {
    using const_reference = typename std::vector<V>::const_reference;

    Tree& G;
    Merge merge;
    AddEdge add_edge;
    AddRoot add_vertex;
    T id;
    int N;
    std::vector<V> bottom_up_dp, ans;

    RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id, int root = 0)
        : G(G), merge(std::move(merge)), add_edge(std::move(add_edge)),
          add_vertex(std::move(add_vertex)), id(std::move(id)), N(G.size()), root_(root) {
        rebuild();
    }

    RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id, RerootingBuiltTree)
        : G(G), merge(std::move(merge)), add_edge(std::move(add_edge)),
          add_vertex(std::move(add_vertex)), id(std::move(id)), N(G.size()),
          root_(G.get_root()), built_(true) {
        rebuild();
    }

    int size() const { return N; }
    bool empty() const { return N == 0; }
    int get_root() const { return N ? root_ : -1; }
    int get_parent(int v) const { check(v); return links_[v].parent; }
    const_reference operator[](int v) const { check(v); return ans[v]; }
    V get(int v) const { return (*this)[v]; }
    // Others/macros.hpp の all(x) が有効な場合は answers() を使える。
    const std::vector<V>& (all)() const { return ans; }
    const std::vector<V>& answers() const { return ans; }
    auto begin() const { return ans.begin(); }
    auto end() const { return ans.end(); }

    const_reference subtree(int v) const { check(v); return bottom_up_dp[v]; }
    const_reference outside(int v) const {
        assert(get_parent(v) != -1);
        return outside_[v];
    }

    // 辺 uv を切った u 側を u 根で評価する。切った辺の変換は含めない。
    const_reference side(int u, int v) const {
        check(u);
        check(v);
        if (links_[u].parent == v) return bottom_up_dp[u];
        assert(links_[v].parent == u);
        return outside_[v];
    }
    const_reference exclude(int v, int u) const { return side(v, u); }
    std::pair<V, V> both_sides(int u, int v) const { return {side(u, v), side(v, u)}; }

    // u が v から受け取る寄与。送り手が v でも e は G[u] の辺。
    T contribution(int u, int v) { return contribution_impl(u, v, add_edge); }
    T contribution(int u, int v) const { return contribution_impl(u, v, add_edge); }

    template <class Jump>
    const_reference subtree(int v, int r, Jump& tree) const {
        check(r);
        return v == r ? (*this)[v] : side(v, tree.jump(v, r, 1));
    }

    void rebuild() {
        N = G.size();
        links_.assign(N, Link{});
        if (!N) {
            bottom_up_dp.clear();
            ans.clear();
            outside_.clear();
            return;
        }
        if constexpr (rerooting_detail::HasOrder<Tree>::value) {
            if (built_) {
                root_ = G.get_root();
                const auto& order = G.get_order();
                assert(static_cast<int>(order.size()) == N);
                for (int v : order) links_[v].parent = G.get_parent(v);
                solve(order);
                return;
            }
        }
        check(root_);
        // 親番号が常に子番号より小さい森なら番号順がそのまま処理順になる。
        if (root_ == 0 && indexed_order()) {
            solve({});
            return;
        }
        std::vector<int> order;
        order.reserve(N);
        // 指定した根の成分から始め、残りの成分は最小番号を根にする。
        auto visit = [&](int root) {
            int front = static_cast<int>(order.size());
            links_[root].parent = -1;
            order.push_back(root);
            while (front < static_cast<int>(order.size())) {
                int v = order[front++];
                for (const auto& e : G[v]) {
                    int w = e.to;
                    check(w);
                    if (w == links_[v].parent) continue;
                    assert(links_[w].parent == -2);
                    links_[w].parent = v;
                    order.push_back(w);
                }
            }
        };
        visit(root_);
        if (static_cast<int>(order.size()) != N) {
            for (int v = 0; v < N; ++v) if (links_[v].parent == -2) visit(v);
        }
        solve(order);
    }

private:
    struct Link {
        int parent = -2, up = -1, down = -1;
    };
    std::vector<Link> links_;
    std::vector<V> outside_;
    int root_;
    bool built_ = false;
    using Mode = rerooting_detail::Mode;
    static constexpr Mode mode = rerooting_detail::mode<Merge>;

    void check([[maybe_unused]] int v) const { assert(0 <= v && v < N); }

    template <class F>
    T contribution_impl(int u, int v, F& f) const {
        const V& x = side(v, u);
        int i = links_[u].parent == v ? links_[u].up : links_[v].down;
        return lift(f, x, u, G[u][i]);
    }

    template <class F, class Edge>
    static T lift(F& f, const V& x, int to, const Edge& e) {
        if constexpr (std::is_invocable_v<F&, const V&, const Edge&>) {
            return f(x, e);
        } else {
            return f(x, e.to, to, e);
        }
    }

    bool indexed_order() {
        for (int v = 0; v < N; ++v) {
            int parent = -1;
            for (const auto& e : G[v]) {
                check(e.to);
                assert(e.to != v);
                if (e.to >= v) continue;
                if (parent != -1) {
                    for (int u = 0; u < v; ++u) links_[u].parent = -2;
                    return false;
                }
                parent = e.to;
            }
            links_[v].parent = parent;
        }
        return true;
    }

    T combine(const T& a, const T& b) { return merge(a, b); }

    void solve(const std::vector<int>& order) {
        // 同じ型なら、未確定の答えと親側 DP を作業領域として再利用する。
        if constexpr (std::is_same_v<T, V>) {
            bottom_up_dp.resize(N, id);
            ans.resize(N, id);
            outside_.resize(N, id);
            sweep(order, ans, outside_);
        } else {
            if constexpr (std::is_default_constructible_v<V>) {
                bottom_up_dp.resize(N);
                ans.resize(N);
                outside_.resize(N);
            } else {
                // 最後の頂点は必ず葉。初期値を兼ねて 1 回だけ計算する。
                int v = order.empty() ? N - 1 : order.back();
                V leaf = add_vertex(id, v);
                bottom_up_dp.resize(N, leaf);
                ans.resize(N, leaf);
                outside_.resize(N, leaf);
                bottom_up_dp[v] = std::move(leaf);
                links_[v].up = 0;
            }
            std::vector<T> values(N, id), folds(N, id);
            sweep(order, values, folds);
        }
    }

    void sweep(const std::vector<int>& order, std::vector<T>& values, std::vector<T>& folds) {
        constexpr int skip = !std::is_same_v<T, V> && !std::is_default_constructible_v<V>;
        if (order.empty()) {
            for (int v = N - 1 - skip; v >= 0; --v) process<true>(v, values, folds);
            for (int v = 0; v < N; ++v) process<false>(v, values, folds);
        } else {
            for (auto it = order.rbegin() + skip; it != order.rend(); ++it)
                process<true>(*it, values, folds);
            for (int v : order) process<false>(v, values, folds);
        }
    }

    // 子 w が親へ返す辺変換済みの値を values[w] に一度だけ作る。
    // folds[w] の累積積は下りで読み終えた順に outside_[w] で上書きできる。
    template <bool Up>
    void process(int v, std::vector<T>& values, std::vector<T>& folds) {
        const auto& adj = G[v];
        const int d = static_cast<int>(adj.size());
        const int parent = links_[v].parent;
        const bool root = parent == -1;
        if constexpr (Up) {
            int i = d;
            if (!root) {
                i = 0;
                while (i < d && adj[i].to != parent) ++i;
                assert(i < d);
            }
            links_[v].up = i;
        } else if (root) {
            ans[v] = bottom_up_dp[v];
        }
        const int p = links_[v].up;
        const int count = d - !root;
        // 可換な場合だけ、親辺の位置に最後の子を入れて子を先頭に集める。
        auto slot = [&](int i) {
            if constexpr (mode == Mode::Ordered) return i;
            else return i == p ? d - 1 : i;
        };
        auto child = [&](int i) { return adj[slot(i)].to; };
        auto read_child = [&](int i) -> T {
            int j = slot(i);
            const auto& e = adj[j];
            int w = e.to;
            assert(links_[w].parent == v);
            links_[w].down = j;
            T x = lift(add_edge, bottom_up_dp[w], v, e);
            values[w] = x;
            return x;
        };
        auto incoming = [&]() -> T { return lift(add_edge, outside_[v], v, adj[p]); };
        auto send = [&](int i, const T& x) { outside_[child(i)] = add_vertex(x, v); };

        // 孤立点、葉、一本道では前後の積を保存しない。
        if (d <= 2) {
            const int k = mode == Mode::Ordered && p == 0 ? 1 : 0;
            if constexpr (Up) {
                if (count == 0) bottom_up_dp[v] = add_vertex(id, v);
                else if (count == 1) bottom_up_dp[v] = add_vertex(read_child(k), v);
                else {
                    T x = read_child(0);
                    bottom_up_dp[v] = add_vertex(combine(x, read_child(1)), v);
                }
            } else if (root) {
                if (d == 1) send(0, id);
                if (d == 2) {
                    send(0, values[child(1)]);
                    send(1, values[child(0)]);
                }
            } else {
                T x = incoming();
                if (d == 1) ans[v] = add_vertex(x, v);
                else {
                    const T& y = values[child(k)];
                    ans[v] = add_vertex(k ? combine(x, y) : combine(y, x), v);
                    send(k, x);
                }
            }
            return;
        }

        if constexpr (mode == Mode::Group || mode == Mode::Extreme) {
            // 次数 3 以上なので子が少なくとも 2 人いる。重複する極値も 2 回数える。
            T best = id, second = id;
            auto insert = [&](const T& x) {
                if constexpr (mode == Mode::Extreme) {
                    if (merge.extra(x, best)) {
                        second = best;
                        best = x;
                    } else if (merge.extra(x, second)) second = x;
                } else best = combine(best, x);
            };
            if constexpr (Up) {
                best = read_child(0);
                for (int i = 1; i < count; ++i) insert(read_child(i));
                folds[child(0)] = best;
                if constexpr (mode == Mode::Extreme) folds[child(1)] = second;
                bottom_up_dp[v] = add_vertex(best, v);
            } else {
                best = folds[child(0)];
                if constexpr (mode == Mode::Extreme) second = folds[child(1)];
                if (!root) {
                    insert(incoming());
                    ans[v] = add_vertex(best, v);
                }
                for (int i = 0; i < count; ++i) {
                    const T& x = values[child(i)];
                    if constexpr (mode == Mode::Extreme) {
                        send(i, merge.extra(best, x) ? best : second);
                    } else if constexpr (std::is_invocable_v<decltype(merge.extra)&, const T&>) {
                        send(i, combine(best, merge.extra(x)));
                    } else {
                        send(i, merge.extra(best, x));
                    }
                }
            }
        } else {
            // 親辺の左右を独立に畳む。左に前方積、右に後方積を置く。
            const int l = mode == Mode::Ordered ? p : count;
            const int r = mode == Mode::Ordered ? p + !root : d;
            if constexpr (Up) {
                T left = id, right = id;
                for (int i = 0; i < l; ++i) {
                    T x = read_child(i);
                    left = i == 0 ? std::move(x) : combine(left, x);
                    folds[child(i)] = left;
                }
                for (int i = d - 1; i >= r; --i) {
                    T x = read_child(i);
                    right = i == d - 1 ? std::move(x) : combine(x, right);
                    folds[child(i)] = right;
                }
                bottom_up_dp[v] = add_vertex(!l ? right : r == d ? left : combine(left, right), v);
            } else {
                int i = l - 1;
                T before = id, after = id;
                if (root) {
                    // 一番右の子を先に処理して、単位元との演算を省く。
                    send(i, folds[child(i - 1)]);
                    after = values[child(i)];
                    --i;
                } else {
                    T x = incoming();
                    before = l ? combine(folds[child(l - 1)], x) : x;
                    if (r < d) {
                        const T& right = folds[child(r)];
                        ans[v] = add_vertex(combine(before, right), v);
                        if (l) after = combine(x, right);
                    } else {
                        ans[v] = add_vertex(before, v);
                        after = std::move(x);
                    }
                }
                for (; i > 0; --i) {
                    send(i, combine(folds[child(i - 1)], after));
                    after = combine(values[child(i)], after);
                }
                if (l) send(0, after);
                for (int j = r; j + 1 < d; ++j) {
                    send(j, combine(before, folds[child(j + 1)]));
                    before = combine(before, values[child(j)]);
                }
                if (r < d) send(d - 1, before);
            }
        }
    }
};

template <class V, class Tree, class Merge, class AddEdge, class AddRoot, class T, class Root = int>
auto make_rerooting_dp(Tree& g, Merge merge, AddEdge edge, AddRoot vertex, T id, Root root = 0) {
    return RerootingDP<Tree, T, Merge, AddEdge, AddRoot, V>(
        g, std::move(merge), std::move(edge), std::move(vertex), std::move(id), root);
}

#endif // RerootingDP_HPP
