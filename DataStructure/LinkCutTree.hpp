#ifndef LinkCutTree_HPP
#define LinkCutTree_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <memory>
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
        // 正の親は補助木内、負の親は補助木間の辺。len の最上位ビットが反転フラグ。
        int ch[2] = {}, p = 0;
        unsigned len = 1;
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
    static constexpr unsigned reversed = 1u << std::numeric_limits<int>::digits;
    int length(int x) const { return int(t[x].len & ~reversed); }
    void pull(int x) {
        auto& a = t[x];
        int l = a.ch[0], r = a.ch[1];
        a.len = length(l) + 1 + length(r);
        if constexpr (weighted) {
            if constexpr (ordered) {
                // 関数合成などでは空の子との演算も高価。
                if (!l) {
                    a.forward = r ? op(a.value, t[r].forward) : a.value;
                    a.backward = r ? op(t[r].backward, a.value) : a.value;
                } else if (!r) {
                    a.forward = op(t[l].forward, a.value);
                    a.backward = op(a.value, t[l].backward);
                } else {
                    a.forward = op(op(t[l].forward, a.value), t[r].forward);
                    a.backward = op(op(t[r].backward, a.value), t[l].backward);
                }
            } else a.forward = op(op(t[l].forward, a.value), t[r].forward);
            if constexpr (group)
                a.off_path = op(op(t[l].off_path, a.side), t[r].off_path);
        }
    }
    auto total(int x) const {
        if constexpr (group) return op(t[x].forward, t[x].off_path);
        else return Empty{};
    }

    void flip(int x) {
        if (!x) return;
        auto& a = t[x];
        std::swap(a.ch[0], a.ch[1]);
        a.len ^= reversed;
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
        if (length(x) == 1) {
            a.forward = a.value;
            if constexpr (ordered) a.backward = a.value;
            return;
        }
        a.forward = mapped(f, a.forward, length(x));
        if constexpr (ordered) a.backward = mapped(f, a.backward, length(x));
        if (a.pending) a.tag = composition(f, a.tag);
        else { a.tag = f; a.pending = true; }
    }
    void push(int x) {
        auto& a = t[x];
        if (a.len & reversed) {
            flip(a.ch[0]);
            flip(a.ch[1]);
            a.len ^= reversed;
        }
        if constexpr (lazy) {
            if (a.pending) {
                apply_node(a.ch[0], a.tag);
                apply_node(a.ch[1], a.tag);
                a.pending = false;
            }
        }
    }

    // 回転の前後で補助木全体の列は変わらない。
    void inherit(int x, int root) {
        t[x].len = t[root].len;
        if constexpr (weighted) t[x].forward = t[root].forward;
        if constexpr (ordered) t[x].backward = t[root].backward;
        if constexpr (group) t[x].off_path = t[root].off_path;
    }
    // x を p の上に回す。さらに上への接続は二重回転でも一度だけ行う。
    void lift(int x, int p, int d) {
        int b = t[x].ch[d ^ 1];
        t[p].ch[d] = b;
        t[b].p = p; // 番兵の親は読み出さない。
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
                if constexpr (Finish) inherit(x, p);
                lift(x, p, t[p].ch[1] == x);
                t[x].p = g;
                break;
            }
            int h = t[g].p;
#if defined(__GNUC__) || defined(__clang__)
            if (h > 0) __builtin_prefetch(&t[h], 1);
#endif
            push(g);
            push(p);
            push(x);
            if constexpr (lazy) inherit(x, g);
            else if constexpr (Finish) {
                if (h <= 0) inherit(x, g);
            }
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
            }
            p = t[x].p = h;
        } while (p > 0);
    }

    void detach_right(int y) {
        int r = t[y].ch[1];
        if (r) {
            t[r].p = -y;
            if constexpr (group) t[y].side = op(t[y].side, total(r));
            t[y].ch[1] = 0;
        }
    }

    // 根から x を 1 本にまとめる。直前に expose(u) した同じ木なら LCA を返す。
    template<bool KeepRight = false>
    int expose(int x) {
        if (!t[x].p && (KeepRight || !t[x].ch[1])) {
            push(x);
            return x;
        }
        splay<group>(x);
        [[maybe_unused]] auto branch = total(x);
        if constexpr (!KeepRight) detach_right(x);
        int last = x, p = 0;
        // 接続する補助木の根はすべて push 済みで、右の辺だけでつながる。
        // 最後の splay(x) の zig-zig を 2 頂点ずつその場で行い、再走査を省く。
        for (int y = -t[x].p; y; ) {
            splay<group>(y);
            int next = -t[y].p;
            if constexpr (group) {
                auto whole = total(y);
                t[y].side = op(t[y].side, inverse(branch));
                branch = std::move(whole);
            }
            detach_right(y);
            if (p) {
                lift(p, y, 1);
                lift(x, p, 1);
                p = 0;
            } else p = y;
            last = y;
            y = next;
        }
        if (p) lift(x, p, 1);
        t[x].p = 0;
        pull(x);
        return last;
    }
    // 補助木の端点なら x の splay を省略できる。符号が端の向きを表す。
    int end_block(int x, int stop) const {
        bool first = !t[x].ch[0], last = !t[x].ch[1];
        for (int k = 0; k < 8 && (first || last); ++k) {
            int p = t[x].p;
            if (p == -stop && first) return x;
            if (p == stop) {
                if (!stop || t[stop].ch[0] == x) return last ? -x : 0;
                return first ? x : 0;
            }
            if (p <= 0) break;
            if (t[p].len & reversed) std::swap(first, last);
            first &= t[p].ch[0] == x;
            last &= t[p].ch[1] == x;
            x = p;
        }
        return 0;
    }
    void reroot(int x) {
        if (!t[x].p && !t[x].ch[0]) return;
        expose(x);
        flip(x);
    }
    // 仮想辺をまたぐ位置だけ負にして、短い親列を記録する。
    static constexpr int limit = 48;
    int trace(int x, int* a) const {
        int k = 0;
        do {
            a[k++] = x;
            x = t[x < 0 ? -x : x].p;
        } while (x && k < limit);
        return x ? 0 : k;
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
    void build_forest(const std::vector<std::pair<int, int>>& edges) {
        struct Adj { int degree = 0, neighbors = 0; };
        std::vector<Adj> a(t.size());
        for (auto [u, v] : edges) {
            int x = index(u), y = index(v);
            ++a[x].degree;
            ++a[y].degree;
            a[x].neighbors ^= y;
            a[y].neighbors ^= x;
        }
        std::vector<int> leaves;
        leaves.reserve(size());
        for (int i = 0; i < size(); ++i)
            if (a[i+1].degree == 1) leaves.push_back(i+1);
        std::size_t left = edges.size();
        for (std::size_t i = 0; i < leaves.size(); ++i) {
            int x = leaves[i];
            if (!a[x].degree) continue;
            int y = a[x].neighbors;
            t[x].p = -y;
            if constexpr (group) {
                t[y].side = op(t[y].side, total(x));
                t[y].off_path = t[y].side;
            }
            --left;
            a[y].neighbors ^= x;
            if (--a[y].degree == 1) leaves.push_back(y);
        }
        if (left) throw std::invalid_argument("LinkCutTree: cycle");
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
    // 各木を葉から剥がす。全辺が仮想辺なので値の伝播も一度ずつでよい。
    LinkCutTree(const std::vector<Value>& values, const std::vector<std::pair<int, int>>& edges)
        : LinkCutTree(values) { build_forest(edges); }
    LinkCutTree(int n, const std::vector<std::pair<int, int>>& edges)
        : LinkCutTree(n) { build_forest(edges); }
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
        int c = end_block(x, 0);
        if (!c) reroot(x);
        else if (c > 0) x = c;
        else { x = -c; flip(x); }
        if constexpr (group) {
            int a[limit];
            if (int k = trace(-y, a)) {
                Value extra = total(x);
                t[x].p = -y;
                for (int i = 0; i < k; ++i) {
                    int z = a[i];
                    if (z < 0) {
                        z = -z;
                        t[z].side = op(t[z].side, extra);
                    }
                    t[z].off_path = op(t[z].off_path, extra);
                }
                return;
            }
            expose(y);
        }
        attach(x, y);
    }
    // 辺がなければ false。成功時は u, v が各成分の根になる。
    bool cut(int u, int v) {
        int x = index(u), y = index(v);
        if (x == y) return false;
        expose<true>(x);
        int c = end_block(y, x);
        if (c < 0) {
            t[-c].p = t[x].ch[0] = 0;
            flip(-c);
            pull(x);
            return true;
        }
        if (c > 0) {
            if (t[c].p == x) t[x].ch[1] = 0;
            else {
                if constexpr (group) t[x].side = op(t[x].side, inverse(total(c)));
                detach_right(x);
            }
            t[c].p = 0;
            pull(x);
            flip(x);
            return true;
        }
        if (t[x].ch[1]) { detach_right(x); pull(x); }
        flip(x);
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
        // 補助木が浅ければ、構造を変えずに積を上書きする。
        // 仮想辺に積を持つ群や、遅延作用のある場合は従来通り伝播する。
        if constexpr (!lazy && !group) {
            t[x].value = value;
            int y = x;
            for (int k = 0; k < 48; ++k) {
                if constexpr (ordered) {
                    push(y);
                    pull(y);
                } else {
                    auto& a = t[y];
                    a.forward = op(op(t[a.ch[0]].forward, a.value), t[a.ch[1]].forward);
                }
                y = t[y].p;
                if (y <= 0) return;
            }
        }
        if constexpr (group && !lazy) {
            int a[limit];
            if (int k = trace(x, a)) {
                Value minus = inverse(t[x].value);
                auto change = [&](Value& v) { v = op(op(v, minus), value); };
                t[x].value = value;
                int i = 0;
                while (i < k && a[i] > 0) change(t[a[i++]].forward);
                for (; i < k; ++i) {
                    int z = a[i];
                    if (z < 0) { z = -z; change(t[z].side); }
                    change(t[z].off_path);
                }
                return;
            }
        }
        if constexpr (group) expose(x);
        else splay<false>(x);
        t[x].value = value;
        pull(x);
    }
    Value prod(int u, int v) {
        static_assert(weighted);
        return t[checked_path(u, v)].forward;
    }
    // 根を維持する経路積。LCA の手前で上昇を止め、両側の積を接続する。
    Value path_prod(int u, int v) {
        static_assert(weighted);
        int x = index(u), y = index(v);
        if constexpr (!lazy) {
            // 両端から補助木の親と仮想辺をたどり、共通の末尾を取り除く。
            // 長い場合は通常の expose に移り、直接探索を定数回に抑える。
            constexpr int cap = 64;
            int a[cap], b[cap];
            int i = 0, j = 0, l = x, r = y;
            auto up = [&](int z) { return t[z].p > 0 ? t[z].p : -t[z].p; };
            while (l && r && i < cap) {
                a[i++] = l;
                b[j++] = r;
                l = up(l);
                r = up(r);
            }
            while (l && i < cap) { a[i++] = l; l = up(l); }
            while (r && j < cap) { b[j++] = r; r = up(r); }
            if (!l && !r) {
                assert(a[i-1] == b[j-1]);
                do { --i; --j; } while (i && j && a[i-1] == b[j-1]);
                int w = a[i];
                // d は経路を w 側に延ばす子の向き。仮想辺の下では左端から入り、
                // 補助木内では各節点の反転フラグに従う。
                auto walk = [&](int* s, int k, bool back) -> Value {
                    Value acc = e();
                    bool d = k && ((t[w].ch[0] == s[k-1]) ^ bool(t[w].len & reversed));
                    while (k) {
                        int z = s[--k];
                        if (t[z].p < 0) d = false;
                        int r = t[z].ch[d];
                        d ^= bool(t[z].len & reversed);
                        if (k && s[k-1] == r) continue;
                        if (r) {
                            const Value* q = std::addressof(t[r].forward);
                            if constexpr (ordered) if (d == back) q = std::addressof(t[r].backward);
                            acc = back ? op(acc, *q) : op(*q, acc);
                        }
                        acc = back ? op(acc, t[z].value) : op(t[z].value, acc);
                    }
                    return acc;
                };
                return op(op(walk(a, i, false), t[w].value), walk(b, j, true));
            }
        }
        expose(x);
        splay(y);
        auto prefix = [&](int z) -> Value {
            int r = t[z].ch[1];
            if (!r) return t[z].value;
            if constexpr (ordered) return op(t[r].backward, t[z].value);
            else return op(t[r].forward, t[z].value);
        };
        if (!t[y].p) {
            assert(x == y || t[x].p);
            return prefix(y);
        }
        [[maybe_unused]] auto branch = total(y);
        detach_right(y);
        int p = 0;
        for (int z = -t[y].p; ; ) {
            splay(z);
            int next = -t[z].p;
            if (!next) {
                assert(x == z || t[x].p);
                if (p) lift(y, p, 1);
                // LCA では x 側の優先辺を残す。y 側の成分全体の積は変わらない。
                t[y].p = -z;
                pull(y);
                return op(prefix(z), t[y].forward);
            }
            if constexpr (group) {
                auto whole = total(z);
                t[z].side = op(t[z].side, inverse(branch));
                branch = std::move(whole);
            }
            detach_right(z);
            if (p) {
                lift(p, z, 1);
                lift(y, p, 1);
                p = 0;
            } else p = z;
            z = next;
        }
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
    // p と v は隣接。辺を除いた v 側の積を根を変えずに返す。
    Value edge_side_prod(int p, int v) {
        static_assert(group);
        int x = index(p), y = index(v);
        if constexpr (!lazy) {
            int a = x, b = y, u = 0, c = 0, budget = 64;
            // 隣接点なら片方の補助木の祖先、または仮想辺の親に他方がある。
            while (budget > 0) {
                --budget;
                int i = t[a].p, j = t[b].p;
                if (i == y || i == -y) { u = y; c = a; break; }
                if (j == x || j == -x) { u = x; c = b; break; }
                if (i <= 0 && j <= 0) break;
                if (i > 0) a = i;
                if (j > 0) b = j;
            }
            if (u) {
#ifndef NDEBUG
                // 反転を考慮し、c の補助木の u 寄りの端点がもう一方の頂点か検査する。
                bool side = t[c].p > 0 && ((t[u].ch[0] == c) ^ bool(t[u].len & reversed));
                int tip = c;
                while (t[tip].ch[side]) {
                    int next = t[tip].ch[side];
                    side ^= bool(t[tip].len & reversed);
                    tip = next;
                }
                assert(tip == (u == x ? y : x));
#endif
                int z = u;
                Value part = total(c);
                bool left = false;
                if (t[c].p > 0) {
                    left = t[u].ch[0] == c;
                    while (budget && t[z].p > 0) {
                        --budget;
                        int r = t[z].p;
                        left ^= bool(t[r].len & reversed);
                        if (t[r].ch[left] == z)
                            part = op(op(part, inverse(total(z))), total(r));
                        z = r;
                    }
                    // 補助木が根まで届けば、仮想辺を上る必要はない。
                    if (budget && !t[z].p) return u == x ? part : op(total(z), inverse(part));
                    if (budget && left) part = op(total(z), inverse(part));
                }
                if (budget && ((u == x) != left)) return part;
                while (budget && t[z].p) {
                    --budget;
                    int r = t[z].p;
                    z = r < 0 ? -r : r;
                }
                if (budget && !t[z].p) return op(total(z), inverse(part));
            }
        }
        expose(y);
        splay(x);
        if (t[x].p) {
            assert(t[x].p == -y && !t[x].ch[0]);
            return op(total(y), inverse(total(x)));
        }
        assert(t[x].ch[1] == y && !t[y].ch[0]);
        return total(y);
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
