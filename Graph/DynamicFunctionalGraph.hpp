#ifndef DynamicFunctionalGraph_HPP
#define DynamicFunctionalGraph_HPP

#include "../Algorithm/Doubling.hpp"
#include <array>

// A rooted link-cut forest with one omitted edge per directed cycle.
// All paths are oriented toward the represented root, so no evert is needed.
// A const query may change the preferred paths, but never the represented graph.
template<class S = void, auto op = nullptr, auto e = nullptr>
class DynamicFunctionalGraph {
    using K = std::uint64_t;
    static constexpr bool weighted = !std::is_void_v<S>;
    using Value = std::conditional_t<weighted, S, int>;

    struct Empty {
        explicit Empty(int) {}
    };
    struct Aggregate {
        Value value, product;
        explicit Aggregate(const Value& x) : value(x), product(x) {}
    };
    using Base = std::conditional_t<weighted, Aggregate, Empty>;
    struct Node : Base {
        int ch[2] = {-1, -1};
        // Auxiliary parent, or path parent at the top of an auxiliary tree.
        int parent, first, len = 1, next;
        Node(int v, int u, const Value& x) : Base(x), parent(u), first(v), next(u) {}
    };
    mutable std::vector<Node> t;

    // A predicate could otherwise change the very path being searched via a
    // logically const query. Copies of the graph have independent search state.
    struct SearchState {
        bool active = false;
        SearchState() = default;
        SearchState(const SearchState&) {}
        SearchState& operator=(const SearchState&) { return *this; }
    };
    mutable SearchState search;
    void require_idle() const {
        if (search.active) throw std::logic_error("DynamicFunctionalGraph: reentrant predicate");
    }

    void check(int v, bool sink = false) const {
        if (v < -int(sink) || v >= size()) throw std::out_of_range("DynamicFunctionalGraph vertex");
    }
    int length(int v) const { return v == -1 ? 0 : t[v].len; }
    void pull(int v) const {
        auto& a = t[v];
        int l = a.ch[0], r = a.ch[1];
        a.first = l == -1 ? v : t[l].first;
        a.len = length(l) + 1 + length(r);
        if constexpr (weighted) {
            // Inorder goes away from the root. The orbit goes right to left.
            if (r == -1) {
                if (l == -1) a.product = a.value;
                else a.product = op(a.value, t[l].product);
            } else {
                if (l == -1) a.product = op(t[r].product, a.value);
                else a.product = op(op(t[r].product, a.value), t[l].product);
            }
        }
    }
    bool auxiliary_root(int x) const {
        int p = t[x].parent;
        return p == -1 || (t[p].ch[0] != x && t[p].ch[1] != x);
    }
    void rotate(int x) const {
        int p = t[x].parent, g = t[p].parent;
        int side = t[p].ch[1] == x;
        if (!auxiliary_root(p)) t[g].ch[t[g].ch[1] == p] = x;
        int middle = t[x].ch[side ^ 1];
        t[p].ch[side] = middle;
        if (middle != -1) t[middle].parent = p;
        t[x].ch[side ^ 1] = p;
        t[x].parent = g;
        t[p].parent = x;
        pull(p);
    }
    void splay(int x) const {
        if (auxiliary_root(x)) return;
        do {
            int p = t[x].parent;
            if (!auxiliary_root(p)) {
                int g = t[p].parent;
                bool same = (t[p].ch[1] == x) == (t[g].ch[1] == p);
                // In a zig-zig step the intermediate aggregate is never read.
                rotate(same ? p : x);
            }
            rotate(x);
        } while (!auxiliary_root(x));
        pull(x);
    }
    // Expose root ... x. After expose(u), the return value is LCA(u,x)
    // if both vertices belong to the same represented tree.
    int expose(int x) const {
        require_idle();
        int last = -1;
        for (int y = x; y != -1; y = t[y].parent) {
            splay(y);
            if (t[y].ch[1] != last) {
                t[y].ch[1] = last;
                pull(y);
            }
            last = y;
        }
        splay(x);
        return last;
    }
    int root(int v) const {
        expose(v);
        return t[v].first;
    }
    // Select by distance from the right end. Splaying the result also
    // exposes exactly the skipped prefix in its right child.
    int select_up(int v, int k) const {
        while (true) {
            int r = t[v].ch[1], n = length(r);
            if (k == n) break;
            if (k < n) v = r;
            else { k -= n + 1; v = t[v].ch[0]; }
        }
        splay(v);
        return v;
    }
    int balance(const std::vector<int>& path, int l, int r, int parent) {
        if (l == r) return -1;
        int m = l + (r - l) / 2, x = path[m];
        t[x].parent = parent;
        t[x].ch[0] = balance(path, l, m, x);
        t[x].ch[1] = balance(path, m + 1, r, x);
        pull(x);
        return x;
    }
    void initialize() {
        int n = size();
        std::vector<int> degree(n), order;
        order.reserve(n);
        for (const auto& a : t) if (a.next != -1) ++degree[a.next];
        for (int v = 0; v < n; ++v) if (!degree[v]) order.push_back(v);
        for (std::size_t i = 0; i < order.size(); ++i) {
            int u = t[order[i]].next;
            if (u != -1 && --degree[u] == 0) order.push_back(u);
        }
        // Cut one edge v -> next[v] per cycle and finish the leaf-first order.
        for (int v = 0; v < n; ++v) if (degree[v]) {
            t[v].parent = -1;
            int u = v;
            do {
                u = t[u].next;
                degree[u] = 0;
                order.push_back(u);
            } while (u != v);
        }
        // Start with balanced heavy paths even on a single very long chain.
        std::vector<int> heavy(n, -1);
        for (int v : order) {
            int p = t[v].parent;
            if (p == -1) continue;
            t[p].len += t[v].len;
            if (heavy[p] == -1 || t[heavy[p]].len < t[v].len) heavy[p] = v;
        }
        order.clear();
        for (int v = 0; v < n; ++v) {
            int p = t[v].parent;
            if (p == -1 || heavy[p] != v) order.push_back(v);
        }
        for (int v : order) {
            degree.clear();
            for (int u = v; u != -1; u = heavy[u]) degree.push_back(u);
            balance(degree, 0, static_cast<int>(degree.size()), t[v].parent);
        }
    }

    // The first path includes its root. The omitted edge then takes us
    // directly to the start of a full cycle (or to the terminal state).
    template<bool WithProduct>
    auto walk(int v, K k) const {
        check(v, true);
        if constexpr (!WithProduct) {
            if (v == -1 || k == 0) return v;
            if (k == 1) return t[v].next;
        } else {
            if (v == -1 || k == 0) return std::pair<int, Value>(v, e());
            if (k == 1) return std::pair<int, Value>(t[v].next, t[v].value);
        }
        expose(v);
        K n = t[v].len;
        if (k < n) {
            int w = select_up(v, static_cast<int>(k));
            if constexpr (!WithProduct) return w;
            else return std::pair<int, Value>(w, t[t[w].ch[1]].product);
        }
        k -= n;
        int b = t[t[v].first].next;
        if constexpr (!WithProduct) {
            if (b == -1 || k == 0) return b;
            expose(b);
            return select_up(b, static_cast<int>(k % t[b].len));
        } else {
            Value ans = t[v].product;
            if (b != -1 && k != 0) {
                expose(b);
                K c = t[b].len, q = k / c;
                if (q) {
                    Value power = t[b].product;
                    while (true) {
                        if (q & 1) ans = op(ans, power);
                        q >>= 1;
                        if (!q) break;
                        power = op(power, power);
                    }
                }
                if (k % c) {
                    b = select_up(b, static_cast<int>(k % c));
                    ans = op(ans, t[t[b].ch[1]].product);
                }
            }
            return std::pair<int, Value>(b, std::move(ans));
        }
    }

    // Consume at most 'take' source values on an exposed path, stopping
    // immediately before the first false prefix. Never evaluate beyond limit.
    template<class Pred>
    int consume(int v, int take, Pred& pred, K& used, Value& acc) const {
        if (!take) return v;
        int after = t[t[v].first].next;
        if (take < t[v].len) {
            after = select_up(v, take);
            v = t[after].ch[1];
        }
        Value candidate = op(acc, t[v].product);
        if (pred(candidate)) {
            used += take;
            acc = std::move(candidate);
            return after;
        }
        while (true) {
            int r = t[v].ch[1];
            if (r != -1) {
                candidate = op(acc, t[r].product);
                if (!pred(candidate)) { v = r; continue; }
                used += t[r].len;
                acc = std::move(candidate);
            }
            candidate = op(acc, t[v].value);
            if (!pred(candidate)) {
                splay(v);
                return v;
            }
            ++used;
            acc = std::move(candidate);
            v = t[v].ch[0];
        }
    }

public:
    DynamicFunctionalGraph() = default;
    explicit DynamicFunctionalGraph(const std::vector<int>& p) { build(p); }
    DynamicFunctionalGraph(const std::vector<int>& p, const std::vector<Value>& values) {
        build(p, values);
    }
    void build(const std::vector<int>& p) {
        static_assert(!weighted, "the monoid version needs values");
        require_idle();
        doubling_detail::validate(p);
        t.clear();
        t.reserve(p.size());
        for (int v = 0; v < static_cast<int>(p.size()); ++v) t.emplace_back(v, p[v], 0);
        initialize();
    }
    void build(const std::vector<int>& p, const std::vector<Value>& values) {
        static_assert(weighted, "specify a monoid for vertex values");
        require_idle();
        doubling_detail::validate(p);
        doubling_detail::require(p.size() == values.size(), "DynamicFunctionalGraph: size mismatch");
        t.clear();
        t.reserve(p.size());
        for (int v = 0; v < static_cast<int>(p.size()); ++v) t.emplace_back(v, p[v], values[v]);
        initialize();
    }
    int size() const { return static_cast<int>(t.size()); }
    int next_vertex(int v) const { check(v, true); return v == -1 ? -1 : t[v].next; }
    void set_next(int v, int u) {
        check(v);
        check(u, true);
        if (t[v].next == u) return;
        int r = root(v);
        if (r != v) {
            int b = t[r].next, cut = t[v].ch[0];
            t[cut].parent = -1;
            t[v].ch[0] = -1;
            pull(v);
            // If the removed edge was on the cycle, its formerly omitted
            // edge now joins the two trees and is no longer omitted.
            if (b != -1 && root(b) == v) {
                splay(r);
                t[r].parent = b;
            }
        }
        // v is now a root. An edge to its own component closes a new
        // cycle and stays out of the forest. All other real edges are linked.
        t[v].next = u;
        if (u != -1 && u != v && root(u) != v) {
            splay(v);
            t[v].parent = u;
        }
    }
    void set_value(int v, const Value& x) {
        static_assert(weighted, "specify a monoid for vertex values");
        check(v);
        require_idle();
        splay(v);
        t[v].value = x;
        pull(v);
    }
    template<class I>
    int to(int v, I k) const { return walk<false>(v, doubling_detail::count(k)); }
    template<class I>
    auto jump(int v, I k) const { return walk<weighted>(v, doubling_detail::count(k)); }
    template<class I>
    Value prod(int v, I k) const {
        static_assert(weighted, "prod requires a monoid");
        return jump(v, k).second;
    }
    template<class L, class R>
    Value prod(int v, L left, R right) const {
        K l = doubling_detail::count(left), r = doubling_detail::count(right);
        doubling_detail::require(l <= r, "DynamicFunctionalGraph: invalid interval");
        if (l == r) { check(v, true); return e(); }
        return prod(to(v, l), r - l);
    }
    template<class I>
    std::vector<int> get_path(int v, I steps) const {
        check(v, true);
        K k = doubling_detail::count(steps);
        std::vector<int> path;
        while (v != -1) {
            path.push_back(v);
            if (!k) break;
            --k;
            v = t[v].next;
        }
        return path;
    }
    bool same_component(int u, int v) const {
        check(u);
        check(v);
        int r = root(u);
        return root(v) == r;
    }
    int dist(int u, int v) const {
        check(u);
        check(v);
        if (u == v) return 0;
        int r = root(u), a = t[u].len;
        int w = expose(v);
        if (t[v].first != r) return -1;
        int d = t[v].len;
        if (w == v) return a - d;
        int b = t[r].next;
        if (b == -1 || expose(b) != v) return -1;
        return a + (t[b].len - d);
    }
    bool reachable(int u, int v) const { return dist(u, v) != -1; }
    int cycle_size(int v) const {
        check(v);
        int b = t[root(v)].next;
        if (b == -1) return 0;
        expose(b);
        return t[b].len;
    }
    int cycle_entry(int v) const {
        check(v);
        int b = t[root(v)].next;
        return b == -1 ? -1 : expose(b);
    }
    bool is_on_cycle(int v) const { return cycle_entry(v) == v; }
    int dist_to_cycle(int v) const {
        check(v);
        int b = t[root(v)].next;
        if (b == -1) return -1;
        int depth = t[v].len - 1, entry = expose(b);
        splay(entry);
        return depth - length(t[entry].ch[0]);
    }
    int orbit_size(int v) const {
        check(v);
        int b = t[root(v)].next;
        if (b == -1) return t[v].len;
        int depth = t[v].len - 1, entry = expose(b), c = t[b].len;
        splay(entry);
        return depth - length(t[entry].ch[0]) + c;
    }
    std::vector<int> get_orbit(int v) const { return get_path(v, orbit_size(v) - 1); }
    int first_meeting(int u, int v) const {
        check(u);
        check(v);
        if (u == v) return 0;
        int r = root(u), du = t[u].len - 1;
        int w = expose(v);
        if (t[v].first != r) return -1;
        int dv = t[v].len - 1;
        if (du == dv) {
            splay(w);
            return du - length(t[w].ch[0]);
        }
        int b = t[r].next;
        if (b == -1) return -1; // -1 is not a meeting vertex.
        int ev = expose(b);
        if ((du - dv) % t[b].len != 0) return -1;
        splay(ev);
        int v_tail = dv - length(t[ev].ch[0]);
        int eu = expose(u); // splay(ev) did not change the preferred path to b.
        splay(eu);
        return std::max(v_tail, du - length(t[eu].ch[0]));
    }

    template<class Pred, class I>
    std::tuple<K, int, Value> max_right_jump(int v, Pred pred, I bound) const {
        static_assert(weighted, "prefix search requires a monoid");
        check(v, true);
        K limit = doubling_detail::count(bound), used = 0;
        Value acc = e();
        require_idle();
        auto test = [&](const Value& x) -> bool {
            struct Guard {
                bool& active;
                ~Guard() { active = false; }
            } guard{search.active};
            search.active = true;
            return pred(x);
        };
        doubling_detail::require(test(acc), "DynamicFunctionalGraph: pred(e()) must be true");
        if (v == -1 || !limit) return {limit, v, std::move(acc)};
        expose(v);
        K n = t[v].len;
        int b = consume(v, static_cast<int>(std::min(n, limit)), test, used, acc);
        if (used == limit || used < n) return {used, b, std::move(acc)};
        if (b == -1) return {limit, -1, std::move(acc)};
        expose(b);
        K c = t[b].len, turns = (limit - used) / c;
        if (turns) {
            // Avoid a heap allocation for small scalar monoids. Other types
            // need not be default constructible, and can be large.
            constexpr bool local = std::is_arithmetic_v<Value>;
            std::conditional_t<local, std::array<Value, 64>, std::vector<Value>> powers;
            int bits = doubling_detail::bit_width(turns);
            if constexpr (!local) powers.reserve(bits);
            auto append = [&](int i, const Value& x) {
                if constexpr (local) powers[i] = x;
                else powers.push_back(x);
            };
            append(0, t[b].product);
            for (int i = 1; i < bits; ++i) append(i, op(powers[i - 1], powers[i - 1]));
            for (int i = bits - 1; i >= 0; --i) {
                K q = K(1) << i;
                if (q > turns) continue;
                Value candidate = op(acc, powers[i]);
                if (test(candidate)) {
                    acc = std::move(candidate);
                    used += q * c;
                    turns -= q;
                }
            }
        }
        int take = static_cast<int>(std::min(c, limit - used));
        int end = consume(b, take, test, used, acc);
        return {used, end, std::move(acc)};
    }
    template<class Pred, class I>
    K max_right(int v, Pred pred, I limit) const {
        return std::get<0>(max_right_jump(v, pred, limit));
    }
    template<class Pred, class I>
    std::optional<K> first_false(int v, Pred pred, I bound) const {
        K limit = doubling_detail::count(bound), k = max_right(v, pred, limit);
        if (k == limit) return std::nullopt;
        return k + 1;
    }
    template<class Pred, class I>
    std::optional<K> min_steps(int v, Pred pred, I bound) const {
        check(v, true);
        K limit = doubling_detail::count(bound);
        if (pred(e())) return K(0);
        return first_false(v, [&](const Value& x) { return !pred(x); }, limit);
    }
};

#endif // DynamicFunctionalGraph_HPP
