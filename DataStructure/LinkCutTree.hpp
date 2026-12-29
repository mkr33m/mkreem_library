#ifndef LinkCutTree_HPP
#define LinkCutTree_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../Others/Monoid.hpp"

namespace link_cut_tree_detail {
template<class T, bool Enabled>
struct Aggregate {
    T value, forward;
    explicit Aggregate(const T& x) : value(x), forward(x) {}
};
template<class T>
struct Aggregate<T, false> {
    explicit Aggregate(const T&) {}
};
template<class T, bool Enabled>
struct Reverse {
    T backward;
    explicit Reverse(const T& x) : backward(x) {}
};
template<class T>
struct Reverse<T, false> {
    explicit Reverse(const T&) {}
};
template<class T, auto e, bool Enabled>
struct Branches {
    T side = e(), off_path = e();
};
template<class T, auto e>
struct Branches<T, e, false> {};
template<class F, auto id>
struct Lazy {
    F tag = id();
    bool pending = false;
};
template<auto id>
struct Lazy<void, id> {};
} // namespace link_cut_tree_detail

// 動的な森。頂点の積は u から v の順で両端を含む。
// 作用は経路上の各頂点に一様に適用し、composition(f, g) は g の後に f。
// Abel 群のときに限り inverse を指定して部分木の積も管理できる。
template<class S = void, auto op = nullptr, auto e = nullptr,
         class F = void, auto mapping = nullptr, auto composition = nullptr,
         auto id = nullptr, bool Commutative = false, auto inverse = nullptr>
class LinkCutTree {
    static constexpr bool weighted = !std::is_void_v<S>;
    static constexpr bool ordered = weighted && !Commutative;
    static constexpr bool lazy = !std::is_void_v<F>;
    static constexpr bool group = !std::is_same_v<decltype(inverse), std::nullptr_t>;
    static_assert(!group || (weighted && Commutative), "subtree products need an Abelian group");
    static_assert(!lazy || weighted, "path updates need vertex values");

    struct Empty {};
    using Value = std::conditional_t<weighted, S, Empty>;
    using Action = std::conditional_t<lazy, F, Empty>;
    using Aggregate = link_cut_tree_detail::Aggregate<Value, weighted>;
    using Reverse = link_cut_tree_detail::Reverse<Value, ordered>;
    using Branches = link_cut_tree_detail::Branches<Value, e, group>;
    using Lazy = link_cut_tree_detail::Lazy<F, id>;

    struct Node : Aggregate, Reverse, Branches, Lazy {
        // 正の親は補助木内、負の親は補助木間の辺。len の符号が反転フラグ。
        int ch[2] = {}, p = 0, len = 1;
        explicit Node(const Value& x) : Aggregate(x), Reverse(x) {}
    };
    std::vector<Node> t; // 0 は空、頂点 v の内部番号は v + 1

    static Value identity() {
        if constexpr (weighted) return e();
        else return {};
    }
    static std::size_t storage(std::size_t n) {
        if (n > std::size_t(std::numeric_limits<int>::max()))
            throw std::length_error("LinkCutTree size");
        return n + 1;
    }
    int index(int v) const {
        assert(0 <= v && v < size());
        return v + 1;
    }
    int length(int x) const {
        int n = t[x].len;
        return n < 0 ? -n : n;
    }
    void pull(int x) {
        auto& a = t[x];
        int l = a.ch[0], r = a.ch[1];
        a.len = length(l) + 1 + length(r);
        if constexpr (weighted) {
            a.forward = op(op(t[l].forward, a.value), t[r].forward);
            if constexpr (ordered)
                a.backward = op(op(t[r].backward, a.value), t[l].backward);
            if constexpr (group)
                a.off_path = op(op(t[l].off_path, a.side), t[r].off_path);
        }
    }
    Value total(int x) const { return op(t[x].forward, t[x].off_path); }

    void flip(int x) {
        if (!x) return;
        auto& a = t[x];
        std::swap(a.ch[0], a.ch[1]);
        a.len = -a.len;
        if constexpr (ordered) std::swap(a.forward, a.backward);
    }
    static Value mapped(const Action& f, const Value& x, int len) {
        if constexpr (std::is_invocable_v<decltype(mapping), const Action&, const Value&, int>)
            return mapping(f, x, len);
        else return mapping(f, x);
    }
    void apply_node(int x, const Action& f) {
        if (!x) return;
        auto& a = t[x];
        a.value = mapped(f, a.value, 1);
        a.forward = mapped(f, a.forward, length(x));
        if constexpr (ordered) a.backward = mapped(f, a.backward, length(x));
        if (a.pending) a.tag = composition(f, a.tag);
        else { a.tag = f; a.pending = true; }
    }
    void push(int x) {
        auto& a = t[x];
        if (a.len < 0) {
            flip(a.ch[0]);
            flip(a.ch[1]);
            a.len = -a.len;
        }
        if constexpr (lazy) {
            if (a.pending) {
                apply_node(a.ch[0], a.tag);
                apply_node(a.ch[1], a.tag);
                a.pending = false;
            }
        }
    }

    // x を p の上に回す。さらに上への接続は二重回転でも一度だけ行う。
    void lift(int x, int p, int d) {
        int b = t[x].ch[d ^ 1];
        t[p].ch[d] = b;
        if (b) t[b].p = p;
        t[x].ch[d ^ 1] = p;
        t[p].p = x;
        pull(p);
    }
    // 上位の未伝播の作用・反転は回転する部分木全体にかかるため、
    // 各回転に参加する最大 3 頂点だけを上から push すればよい。
    template<bool Finish = true>
    void splay(int x) {
        int p = t[x].p;
        if (p <= 0) {
            push(x);
            return;
        }
        do {
            int g = t[p].p;
            if (g <= 0) {
                push(p);
                push(x);
                lift(x, p, t[p].ch[1] == x);
                t[x].p = g;
                break;
            }
            int h = t[g].p;
            push(g);
            push(p);
            push(x);
            int d = t[p].ch[1] == x, b = t[g].ch[1] == p;
            if (d == b) {
                lift(p, g, b);
                lift(x, p, d);
            } else {
                lift(x, p, d);
                lift(x, g, b);
            }
            if (h > 0) {
                t[h].ch[t[h].ch[1] == g] = x;
                // 次の push で mapping が読む長さと積を確定させる。
                if constexpr (lazy) pull(x);
            }
            p = t[x].p = h;
        } while (p > 0);
        if constexpr (Finish) pull(x);
    }

    // 根から x を 1 本にまとめる。直前に expose(u) した同じ木なら LCA を返す。
    int expose(int x) {
        int last = 0;
        for (int y = x; y; ) {
            auto& a = t[y];
            if (a.p <= 0 && !a.ch[1] && !last) {
                push(y);
            } else {
                splay<false>(y);
                int r = a.ch[1];
                if (r) {
                    t[r].p = -y;
                    if constexpr (group) a.side = op(a.side, total(r));
                }
                if (last) {
                    t[last].p = y;
                    if constexpr (group) a.side = op(a.side, inverse(total(last)));
                }
                a.ch[1] = last;
                pull(y);
            }
            last = y;
            y = -a.p;
        }
        if (last != x) splay(x);
        return last;
    }
    void reroot(int x) {
        if (!t[x].p && !t[x].ch[0]) return;
        expose(x);
        flip(x);
    }
    void attach(int x, int y) {
        t[x].p = -y;
        if constexpr (group) {
            t[y].side = op(t[y].side, total(x));
            pull(y);
        }
    }
    bool path(int x, int y) {
        reroot(x);
        expose(y);
        return x == y || t[x].p != 0;
    }
    int checked_path(int u, int v) {
        int x = index(u), y = index(v);
        [[maybe_unused]] bool ok = path(x, y);
        assert(ok);
        return y;
    }
    int select(int x, int k) {
        for (;;) {
            push(x);
            int l = length(t[x].ch[0]);
            if (k == l) break;
            if (k > l) {
                k -= l + 1;
                x = t[x].ch[1];
            } else x = t[x].ch[0];
        }
        splay(x);
        return x - 1;
    }

public:
    explicit LinkCutTree(int n = 0) : t(storage(n), Node(identity())) { t[0].len = 0; }
    explicit LinkCutTree(const std::vector<Value>& values) {
        static_assert(weighted);
        t.reserve(storage(values.size()));
        t.emplace_back(identity());
        t[0].len = 0;
        for (const auto& x : values) t.emplace_back(x);
    }
    int size() const { return int(t.size() - 1); }

    void make_root(int v) { reroot(index(v)); }
    int root(int v) {
        int x = index(v);
        expose(x);
        return select(x, 0);
    }
    int depth(int v) {
        int x = index(v);
        expose(x);
        return length(x) - 1;
    }
    int parent(int v) {
        int x = index(v);
        expose(x);
        return t[x].ch[0] ? select(x, length(x) - 2) : -1;
    }
    int lca(int u, int v) {
        int x = index(u), y = index(v);
        if (x == y) return u;
        expose(x);
        int a = expose(y);
        return t[x].p ? a - 1 : -1;
    }
    bool connected(int u, int v) { return lca(u, v) != -1; }

    // u の木を v の下につなぐ。失敗時には根も変えない。
    bool link(int u, int v) {
        int x = index(u), y = index(v);
        if (x == y) return false;
        expose(x);
        expose(y);
        if (t[x].p) return false;
        flip(x);
        attach(x, y);
        return true;
    }
    // u, v が異なる木に属することが既知の場合のみ。
    void link_unchecked(int u, int v) {
        int x = index(u), y = index(v);
        reroot(x);
        if constexpr (group) expose(y);
        attach(x, y);
    }
    // 辺がなければ false。成功時は u, v が各成分の根になる。
    bool cut(int u, int v) {
        int x = index(u), y = index(v);
        if (x == y) return false;
        reroot(x);
        expose(y);
        if (t[y].ch[0] != x || t[x].ch[1]) return false;
        t[x].p = t[y].ch[0] = 0;
        pull(y);
        return true;
    }
    int dist(int u, int v) {
        int x = index(u), y = index(v);
        return path(x, y) ? length(y) - 1 : -1;
    }
    int jump(int u, int v, int k) {
        int x = index(u), y = index(v);
        if (!path(x, y) || k < 0 || k >= length(y)) return -1;
        return select(y, k);
    }

    Value get(int v) {
        static_assert(weighted);
        int x = index(v);
        if constexpr (lazy) splay(x);
        return t[x].value;
    }
    void set(int v, const Value& value) {
        static_assert(weighted);
        int x = index(v);
        if constexpr (group) expose(x);
        else splay<false>(x);
        t[x].value = value;
        pull(x);
    }
    Value prod(int u, int v) {
        static_assert(weighted);
        return t[checked_path(u, v)].forward;
    }
    void apply(int u, int v, const Action& f) {
        static_assert(lazy);
        apply_node(checked_path(u, v), f);
    }
    Value subtree_prod(int r, int v) {
        static_assert(group);
        int x = checked_path(r, v);
        return op(t[x].value, t[x].side);
    }
    Value component_prod(int v) {
        static_assert(group);
        int x = index(v);
        expose(x);
        return total(x);
    }
};

template<class S, auto op, auto e, auto inverse>
using LinkCutTreeGroup = LinkCutTree<S, op, e, void, nullptr, nullptr, nullptr, true, inverse>;

template<class T>
using LinkCutTreeSum = LinkCutTree<T, monoid::Sum<T>::op, monoid::Sum<T>::e,
                                  void, nullptr, nullptr, nullptr, true>;

#endif // LinkCutTree_HPP
