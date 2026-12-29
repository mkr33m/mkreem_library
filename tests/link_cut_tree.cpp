#include "../DataStructure/LinkCutTree.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { std::cerr << __LINE__ << ": " #expr "\n"; std::abort(); } } while (false)

using I = long long;
I add(I x, I y) { return x + y; }
I zero() { return 0; }
I negate_value(I x) { return -x; }
struct Affine { I a, b; };
Affine compose(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }
Affine id() { return {1, 0}; }
I map_sum(Affine f, I x, int len) { return f.a * x + f.b * len; }
using Sums = LinkCutTree<I, add, zero, Affine, map_sum, compose, id, true, negate_value>;

char letter(I x) { return char('a' + (x % 26 + 26) % 26); }
std::string concat(const std::string& x, const std::string& y) { return x + y; }
std::string empty_word() { return {}; }
std::string remap(Affine f, std::string s) {
    for (char& c : s) c = letter(f.a * (c - 'a') + f.b);
    return s;
}
using Words = LinkCutTree<std::string, concat, empty_word, Affine, remap, compose, id>;

struct Forest {
    int n;
    std::vector<std::vector<int>> edge;
    explicit Forest(int n) : n(n), edge(n, std::vector<int>(n)) {}

    std::vector<int> parents(int r) const {
        std::vector<int> p(n, -2), q{r};
        p[r] = -1;
        for (int i = 0; i < int(q.size()); ++i) {
            int x = q[i];
            for (int y = 0; y < n; ++y) if (edge[x][y] && p[y] == -2) {
                p[y] = x;
                q.push_back(y);
            }
        }
        return p;
    }
    static std::vector<int> path(const std::vector<int>& p, int v) {
        std::vector<int> a;
        if (p[v] != -2) {
            for (; v != -1; v = p[v]) a.push_back(v);
            std::reverse(a.begin(), a.end());
        }
        return a;
    }
};

void random_test(int n) {
    std::mt19937 rng(94367 + n);
    auto pick = [&](int limit) { return int(rng() % limit); };
    Forest forest(n);
    std::vector<I> a(n);
    std::vector<std::string> labels(n);
    for (int x = 0; x < n; ++x) {
        a[x] = x - 9;
        labels[x] = letter(a[x]);
    }
    Sums sums(a);
    Words words(labels);
    LinkCutTree<> tree(n);
    CHECK(tree.size() == n && sums.size() == n && words.size() == n);
    for (int step = 0; step < 6000; ++step) {
        int u = pick(n), v = pick(n), type = pick(14);
        auto p = forest.parents(u);
        auto path = Forest::path(p, v);
        bool joined = !path.empty();
        if (type < 3) {
            if (!joined && step % 2) {
                tree.link_unchecked(u, v);
                sums.link_unchecked(u, v);
                words.link_unchecked(u, v);
            } else {
                CHECK(tree.link(u, v) == !joined);
                CHECK(sums.link(u, v) == !joined);
                CHECK(words.link(u, v) == !joined);
            }
            if (!joined) forest.edge[u][v] = forest.edge[v][u] = 1;
        } else if (type < 5) {
            if (type == 3 && joined && u != v) u = p[v];
            bool exists = forest.edge[u][v];
            CHECK(tree.cut(u, v) == exists);
            CHECK(sums.cut(u, v) == exists);
            CHECK(words.cut(u, v) == exists);
            forest.edge[u][v] = forest.edge[v][u] = 0;
        } else if (type == 5) {
            a[u] = pick(101) - 50;
            sums.set(u, a[u]);
            words.set(u, std::string(1, letter(a[u])));
        } else if (type < 8 && joined) {
            Affine f{pick(3) - 1, pick(63) - 31};
            sums.apply(u, v, f);
            words.apply(u, v, f);
            for (int x : path) a[x] = f.a * a[x] + f.b;
        } else if (type < 10 && joined) {
            I sum = 0;
            std::string s;
            for (int x : path) {
                sum += a[x];
                s += letter(a[x]);
            }
            int a_root = sums.root(u), b_root = words.root(u);
            CHECK(sums.path_prod(u, v) == sum && words.path_prod(u, v) == s);
            CHECK(sums.root(v) == a_root && words.root(v) == b_root);
            CHECK(sums.prod(u, v) == sum);
            CHECK(words.prod(u, v) == s);
            std::reverse(s.begin(), s.end());
            CHECK(words.prod(v, u) == s);
        } else if (type == 10) {
            I component = 0, subtree = 0;
            for (int x = 0; x < n; ++x) if (p[x] != -2) {
                component += a[x];
                for (int y = x; y != -1; y = p[y]) if (y == v) subtree += a[x];
            }
            CHECK(sums.component_prod(u) == component);
            if (joined && u != v) {
                int r = sums.root(v);
                CHECK(sums.edge_side_prod(p[v], v) == subtree);
                CHECK(sums.edge_side_prod(v, p[v]) == component - subtree);
                CHECK(sums.root(u) == r);
            }
            if (joined) CHECK(sums.subtree_prod(u, v) == subtree);
        } else if (type == 11 && joined) {
            int w = pick(n), lca = -1;
            auto other = Forest::path(p, w);
            for (int i = 0; i < int(std::min(path.size(), other.size())); ++i) {
                if (path[i] != other[i]) break;
                lca = path[i];
            }
            tree.make_root(u);
            CHECK(tree.root(v) == u);
            CHECK(tree.depth(v) == int(path.size()) - 1);
            CHECK(tree.parent(v) == p[v]);
            CHECK(tree.lca(v, w) == lca);
        } else {
            CHECK(tree.connected(u, v) == joined);
            CHECK(tree.dist(u, v) == int(path.size()) - 1);
            int k = pick(int(path.size()) + 2) - 1;
            CHECK(tree.jump(u, v, k) == (0 <= k && k < int(path.size()) ? path[k] : -1));
            CHECK(sums.get(u) == a[u]);
            CHECK(words.get(u) == std::string(1, letter(a[u])));
        }
    }
}

// 長い補助木の上部に遅延が残ったまま内部の頂点を splay する。
void nested_updates() {
    constexpr int n = 4096;
    std::vector<I> a(n);
    for (int i = 0; i < n; ++i) a[i] = i;
    Sums tree(a);
    for (int i = 1; i < n; ++i) tree.link_unchecked(i, i - 1);
    std::mt19937 rng(713);
    for (int i = 0; i < 3000; ++i) {
        int u = int(rng() % n), v = int(rng() % n);
        if (i % 3 == 0) { u = n - 1; v = 0; }
        Affine f{int(rng() % 3) - 1, int(rng() % 2001) - 1000};
        tree.apply(u, v, f);
        for (int x = std::min(u, v); x <= std::max(u, v); ++x) a[x] = f.a * a[x] + f.b;
        if (i % 3 == 2) {
            int x = int(rng() % n);
            CHECK(tree.get(x) == a[x]);
            I sum = 0;
            for (int j = x; j < n; ++j) sum += a[j];
            CHECK(tree.subtree_prod(0, x) == sum);
            CHECK(tree.prod(n - 1, x) == sum);
        }
    }
    for (int i = 0; i < n; ++i) CHECK(tree.get(i) == a[i]);
}

void initial_forest() {
    std::vector<std::pair<int, int>> edges{{1, 0}, {2, 1}, {3, 1}, {4, 5}};
    LinkCutTree<> topology(7, edges);
    CHECK(topology.dist(0, 3) == 2 && !topology.connected(0, 6));
    Sums t({1, 2, 3, 4, 5, 6, 7}, edges);
    CHECK(t.component_prod(1) == 10 && t.component_prod(5) == 11);
    CHECK(t.component_prod(6) == 7);
    t.make_root(2);
    t.apply(2, 3, {1, 4});
    CHECK(t.path_prod(0, 3) == 15);
    CHECK(t.edge_side_prod(1, 2) == 7 && t.root(0) == 2);
    try {
        edges.emplace_back(2, 3);
        LinkCutTree<> invalid(7, edges);
        CHECK(false);
    } catch (const std::invalid_argument&) {}
}

void path_queries() {
    std::mt19937 rng(2267);
    for (int n : {31, 63, 64, 65, 129, 500}) {
        std::vector<std::string> text(n);
        std::vector<std::pair<int, int>> edges;
        for (int v = 0; v < n; ++v) {
            text[v] = letter(v);
            if (v) edges.emplace_back(v-1, v);
        }
        LinkCutTree<std::string, concat, empty_word> tree(text, edges);
        LinkCutTreeSum<I> sum(n, edges);
        for (int k = 0; k < 2000; ++k) {
            int u = int(rng() % n), v = int(rng() % n);
            if (k % 7 == 0) tree.make_root(u);
            if (k % 3 == 0) {
                text[u] = letter(k);
                tree.set(u, text[u]);
                sum.set(u, text[u][0]);
            }
            std::string answer;
            I total = 0;
            for (int z = u; ; z += u < v ? 1 : -1) {
                answer += text[z];
                total += sum.get(z);
                if (z == v) break;
            }
            CHECK(tree.path_prod(u, v) == answer);
            CHECK(sum.path_prod(v, u) == total);
            if (k % 5 == 0) CHECK(tree.prod(u, v) == answer);
            if (k % 11 == 0) CHECK(sum.prod(v, u) == total);
        }
    }
}


// 直径の両端を少し残して張り替え、端の枝を含む経路と部分木を検査する。
// 遅延作用つきは通常の補助木を使うので、同じ操作列の比較相手になる。
void changing_paths() {
    std::mt19937 rng(13579);
    for (int n : {127, 128, 261, 1025, 8193}) {
        int m = n - 8;
        std::vector<int> p(m);
        std::vector<std::pair<int, int>> edges;
        std::vector<I> a(n);
        std::vector<std::string> s(n);
        for (int i = 0; i < n; ++i) {
            a[i] = i - 29;
            s[i] = letter(i);
            if (i < m) p[i] = i;
            if (i) edges.emplace_back(i, i == m ? 0 : (i == m+3 ? m-1 : i-1));
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        auto test = [&](auto& t, auto& ref, auto value, auto group) {
            for (int i = 0; i < m; ++i) p[i] = i;
            for (int i = 0; i < 512; ++i) {
                int k = i == 0 ? m/2 : i%16 == 1 ? 1 : i%16 == 2 ? m-1 : 1 + int(rng() % (m-1));
                int u = p[k-1], v = p[k];
                if (i & 4) std::swap(u, v);
                CHECK(t.cut(u, v) && ref.cut(u, v));
                if (!i || (i & 1)) std::reverse(p.begin(), p.begin()+k);
                if (!i || (i & 2)) std::reverse(p.begin()+k, p.end());
                u = p[k-1]; v = p[k];
                if (i & 8) std::swap(u, v);
                t.link_unchecked(u, v);
                ref.link_unchecked(u, v);
                int x = i%13 ? int(rng() % n) : n-1, y = int(rng() % n);
                t.set(x, value(i)); ref.set(x, value(i));
                CHECK(t.get(x) == ref.get(x));
                CHECK(t.root(x) == ref.root(x));
                if constexpr (decltype(group)::value) {
                    int h = 1 + int(rng() % (m-1));
                    x = h%5 ? p[h-1] : m+6;
                    y = h%5 ? p[h] : m+7;
                    CHECK(t.edge_side_prod(x, y) == ref.edge_side_prod(x, y));
                    CHECK(t.edge_side_prod(y, x) == ref.edge_side_prod(y, x));
                    CHECK(t.component_prod(v) == ref.component_prod(v));
                } else {
                    CHECK(t.path_prod(x, y) == ref.path_prod(x, y));
                    CHECK(t.prod(p.back(), p.front()) == ref.prod(p.back(), p.front()));
                }
            }
            int k = m/2, u = p[k-1], v = p[k], w = p[k/2];
            CHECK(t.cut(u, v) && ref.cut(u, v));
            t.link_unchecked(v, w); ref.link_unchecked(v, w); // 経路の内部に接続する
            for (int i = 0; i < 64; ++i) {
                int x = int(rng() % n), y = int(rng() % n);
                CHECK(t.path_prod(x, y) == ref.path_prod(x, y));
                CHECK(t.root(x) == u && t.parent(y) == ref.parent(y));
            }
            CHECK(t.cut(w, v) && !t.connected(u, v));
            CHECK(t.link(v, u) && !t.link(v, u));
            CHECK(t.root(v) == w && t.dist(p.front(), p.back()) == m-1);
            CHECK(!t.cut(p.front(), p.back()) && t.root(v) == p.front());
        };
        LinkCutTreeSum<I> sum(a, edges);
        Sums ref(a, edges);
        test(sum, ref, [](int i) { return I(7-i); }, std::false_type{});
        LinkCutTreeGroup<I, add, zero, negate_value> group(a, edges);
        Sums check(a, edges);
        test(group, check, [](int i) { return I(10*i-301); }, std::true_type{});
        if (n < 1000) {
            LinkCutTree<std::string, concat, empty_word> words(s, edges);
            Words slow(s, edges);
            test(words, slow, [](int i) { return std::string(1, letter(7-i)); }, std::false_type{});
        }
    }
}


void changing_branches() {
    constexpr int n = 512;
    std::vector<std::pair<int, int>> edges;
    std::vector<I> a(n);
    for (int v = 1; v < n; ++v) {
        edges.emplace_back(v, (v-1)/2);
        a[v] = v - 200;
    }
    LinkCutTreeGroup<I, add, zero, negate_value> tree(a, edges);
    LinkCutTreeSum<I> paths(a, edges);
    Sums ref(a, edges);
    std::mt19937 rng(4567);
    for (int i = 0; i < 1800; ++i) {
        // 葉と小さな部分木を付け替える。切断と再連結の引数を両方入れ替える。
        int k = n/4 + int(rng() % (n/4));
        auto [u, v] = edges[k-1];
        int x = k, y = int(rng() % (n/4));
        edges[k-1] = {x, y};
        if (i & 1) std::swap(u, v);
        if (i & 2) std::swap(x, y);
        CHECK(tree.cut(u, v) && paths.cut(u, v) && ref.cut(u, v));
        tree.link_unchecked(x, y); paths.link_unchecked(x, y); ref.link_unchecked(x, y);
        CHECK(tree.root(k) == ref.root(k) && paths.root(k) == ref.root(k));
        int t = int(rng() % n), w = int(rng() % n);
        tree.set(t, i-300); paths.set(t, i-300); ref.set(t, i-300);
        CHECK(paths.path_prod(t, w) == ref.path_prod(t, w));
        CHECK(tree.edge_side_prod(x, y) == ref.edge_side_prod(x, y));
        CHECK(tree.edge_side_prod(y, x) == ref.edge_side_prod(y, x));
    }
    // 切断後に連結せず問い合わせる場合と、コピーした森の独立性。
    auto copy = tree;
    CHECK(copy.cut(0, 1));
    CHECK(copy.root(0) == 0 && copy.root(1) == 1 && !copy.connected(0, 1));
    CHECK(tree.connected(0, 1) && tree.parent(1) == ref.parent(1));
    edges.back() = edges.front();
    try {
        LinkCutTreeSum<I> cycle(a, edges);
        CHECK(false);
    } catch (const std::invalid_argument&) {}
}

void stretch_ends() {
    // 長い枝の途中から別の枝へ端点を移す。
    constexpr int n = 300;
    std::vector<I> a(n);
    std::vector<std::pair<int, int>> edges;
    for (int i = 1; i < n; ++i) {
        a[i] = i-120;
        edges.emplace_back(i, i == 297 ? 4 : i-1);
    }
    LinkCutTreeGroup<I, add, zero, negate_value> group(a, edges);
    LinkCutTreeSum<I> sum(a, edges);
    Sums ref(a, edges);
    CHECK(ref.cut(150, 151));
    ref.link_unchecked(296, 299);
    CHECK(sum.cut(151, 150) && group.cut(151, 150));
    sum.link_unchecked(296, 299);
    group.link_unchecked(296, 299);
    for (int i = 0; i < n; ++i) {
        sum.set(i, -i); group.set(i, -i); ref.set(i, -i);
        CHECK(sum.path_prod(i, n-1-i) == ref.path_prod(i, n-1-i));
        CHECK(group.edge_side_prod(296, 299) == ref.edge_side_prod(296, 299));
        CHECK(group.edge_side_prod(299, 296) == ref.edge_side_prod(299, 296));
        CHECK(group.root(i) == ref.root(i) && sum.root(i) == ref.root(i));
    }
    CHECK(sum.cut(297, 4) && group.cut(297, 4));
    CHECK(!sum.connected(0, 299) && !group.connected(0, 299));
}
bool either(bool a, bool b) { return a || b; }
bool no() { return false; }
void conversion_limits() {
    std::vector<std::pair<int, int>> edges;
    for (int i = 1; i < 128; ++i) edges.emplace_back(i-1, i);
    LinkCutTreeGroup<I, add, zero, negate_value> tree(std::vector<I>(128, 1), edges);
    LinkCutTree<bool, either, no> flags(std::vector<bool>(128), edges);
    flags.set(19, true);
    flags.cut_unchecked(25, 26);
    flags.link_unchecked(0, 26);
    CHECK(flags.path_prod(25, 127) && !flags.path_prod(18, 127));
    LinkCutTreeSum<I> zeros(128, edges);
    zeros.set(2, 50);
    CHECK(zeros.path_prod(0, 127) == 50);
    CHECK(zeros.cut(30, 31));
    zeros.link_unchecked(0, 31);
    CHECK(zeros.root(127) == 31 && zeros.path_prod(30, 127) == 50);
    auto not_edge = zeros;
    CHECK(!not_edge.cut(30, 31));
    CHECK(not_edge.path_prod(30, 127) == 50);
    zeros.cut_unchecked(0, 31);
    CHECK(!zeros.connected(0, 31));
    CHECK(zeros.root(30) == 0 && zeros.root(127) == 31);
    CHECK(tree.connected(3, 127) && !tree.link(1, 121));
    CHECK(tree.subtree_prod(0, 0) == 128 && tree.root(10) == 0);
    CHECK(tree.subtree_prod(15, 16) == 112 && tree.root(10) == 15);
    CHECK(tree.cut(2, 3));
    auto split = tree;
    CHECK(split.get(1) == 1);
    split.set(1, 20);
    CHECK(split.component_prod(1) == 22 && split.root(1) == 2 && split.root(8) == 3);
    tree.link_unchecked(1, 3);
    CHECK(tree.cut(63, 64));
    tree.link_unchecked(0, 64); // 端の枝を再度取り込むための領域を超える
    CHECK(tree.root(0) == 64 && tree.edge_side_prod(0, 64) == 64);
    CHECK(tree.path_prod(63, 127) == 127 && tree.dist(63, 127) == 126);
    CHECK(tree.component_prod(63) == 128);
}
void dirty_branches() {
    constexpr int n = 128;
    std::mt19937 rng(37113);
    Forest f(n);
    std::vector<I> a(n);
    std::vector<std::pair<int, int>> edges;
    for (int v = 1; v < n; ++v) {
        int p = (v-1)/3;
        edges.emplace_back(v, p);
        f.edge[v][p] = f.edge[p][v] = 1;
    }
    LinkCutTreeGroup<I, add, zero, negate_value> tree(a, edges);
    Sums ref(a, edges);
    for (int t = 1; t <= 2048; ++t) {
        auto& edge = edges[rng() % edges.size()];
        auto [u, v] = edge;
        if (t & 1) std::swap(u, v);
        for (int z : {u, v, int(rng()%n), int(rng()%n)}) {
            a[z] = int(rng()%2001)-1000;
            tree.set(z, a[z]);
            ref.set(z, a[z]);
        }
        // 切断した両側から任意の頂点を選ぶ。再連結まで tree には問い合わせない。
        f.edge[u][v] = f.edge[v][u] = 0;
        auto p = f.parents(u);
        std::vector<int> side[2];
        I sum[2]{};
        for (int z = 0; z < n; ++z) {
            int b = p[z] == -2;
            side[b].push_back(z);
            sum[b] += a[z];
        }
        int x = side[0][rng()%side[0].size()], y = side[1][rng()%side[1].size()];
        edge = {x, y};
        f.edge[x][y] = f.edge[y][x] = 1;
        CHECK(tree.cut(u, v) && ref.cut(u, v));
        if (t & 2) std::swap(x, y);
        tree.link_unchecked(x, y);
        ref.link_unchecked(x, y);
        CHECK(tree.root(0) == ref.root(0) && tree.component_prod(0) == sum[0]+sum[1]);
        // 更新をためた後、一部だけ、または全ての辺を両向きに集計する。
        if (t % 7 == 0) {
            CHECK(tree.edge_side_prod(edge.first, edge.second) == sum[1]);
            CHECK(tree.edge_side_prod(edge.second, edge.first) == sum[0]);
        }
        if (t % 64 == 0) for (auto [i, j] : edges) {
            CHECK(tree.edge_side_prod(i, j) == ref.edge_side_prod(i, j));
            CHECK(tree.edge_side_prod(j, i) == ref.edge_side_prod(j, i));
        }
    }
}
void long_dirty_chain() {
    constexpr int n = 20000;
    std::vector<std::pair<int, int>> edges;
    for (int i = 1; i < n; ++i) edges.emplace_back(0, i);
    LinkCutTreeGroup<I, add, zero, negate_value> tree(std::vector<I>(n, 1), edges);
    // 星から順に葉をつないで、未集計の辺が長く続く鎖にする。
    for (int i = 2; i < n; ++i) {
        tree.cut_unchecked(0, i);
        tree.link_unchecked(i, i-1);
    }
    tree.set(n-1, 5);
    CHECK(tree.edge_side_prod(0, 1) == n+3);
    CHECK(tree.edge_side_prod(1, 0) == 1);
    auto copy = tree;
    // 集計が済んだ後の深い位置での更新は、親列の上限に達し、補助木へ移る。
    tree.set(n-1, -2);
    CHECK(tree.edge_side_prod(0, 1) == n-4);
    CHECK(tree.get(n-1) == -2 && tree.component_prod(0) == n-3);
    // 再連結中に上限に達した場合も、切断済みの状態から操作を完了する。
    copy.cut_unchecked(0, 1);
    copy.link_unchecked(0, n-1);
    CHECK(copy.root(0) == 1 && copy.edge_side_prod(n-1, 0) == 1);
    CHECK(copy.path_prod(0, 1) == n+4);
}
void double_trim(int d) {
    constexpr int n = 190;
    Forest f(n);
    std::vector<I> a(n);
    std::vector<std::string> s(n);
    std::vector<std::pair<int, int>> edges;
    for (int i = 0; i < n; ++i) {
        s[i] = letter(a[i] = i - 40);
        if (!i) continue;
        int j = i == 160 ? 16 : i == 175 ? 159-d : i-1;
        edges.emplace_back(i, j);
        f.edge[i][j] = f.edge[j][i] = 1;
    }
    LinkCutTreeGroup<I, add, zero, negate_value> g(a, edges);
    LinkCutTree<std::string, concat, empty_word> w(s, edges);
    auto step = [&](int u, int v, int x, int y) {
        CHECK(g.cut(u, v));
        w.cut_unchecked(u, v);
        g.link_unchecked(x, y);
        w.link_unchecked(x, y);
        f.edge[u][v] = f.edge[v][u] = 0;
        auto p = f.parents(y);
        int r = p[u] != -2 ? u : v;
        for (int i : {0, x, y, 159}) {
            g.set(i, a[i] += 37);
            w.set(i, s[i] = letter(a[i]));
        }
        I side[2]{};
        for (int i = 0; i < n; ++i) side[p[i] != -2] += a[i];
        CHECK(g.edge_side_prod(x, y) == side[1]);
        CHECK(g.edge_side_prod(y, x) == side[0]);
        f.edge[x][y] = f.edge[y][x] = 1;
        for (int i : {0, 79, 174}) {
            int j = i == 0 ? 159 : i == 79 ? 80 : 189;
            std::string ans;
            for (int z : Forest::path(f.parents(i), j)) ans += s[z];
            CHECK(w.path_prod(i, j) == ans);
            std::reverse(ans.begin(), ans.end());
            CHECK(w.path_prod(j, i) == ans);
        }
        CHECK(g.root(0) == r && w.root(0) == r);
    };
    // 左右を同時に縮める。右が 17 頂点なら左を処理した後に通常の補助木へ移る。
    step(79, 80, 174, 189);
    step(174, 189, 80, 79);
    step(80, 79, 0, 159);
}
int main() {
    dirty_branches();
    long_dirty_chain();
    double_trim(16);
    double_trim(17);
    conversion_limits();
    stretch_ends();
    changing_branches();
    changing_paths();
    path_queries();
    initial_forest();
    nested_updates();
    CHECK(LinkCutTree<>(0).size() == 0);
    CHECK(Sums(std::vector<I>{}).size() == 0);
    for (int n : {1, 2, 9, 31}) random_test(n);
    constexpr int n = 200000;
    Sums chain(std::vector<I>(n, 1000000000));
    for (int i = 1; i < n; ++i) CHECK(chain.link(i, i - 1));
    CHECK(chain.dist(0, n - 1) == n - 1);
    chain.apply(0, n - 1, {-1, 7});
    chain.apply(n - 1, 0, {-1, 2});
    constexpr I value = 1000000000 - 5;
    CHECK(chain.jump(n - 1, 0, n / 2) == n / 2 - 1);
    CHECK(chain.subtree_prod(0, n / 2) == value * (n / 2));
    CHECK(chain.cut(n / 2, n / 2 - 1));
    CHECK(!chain.connected(0, n - 1));
    CHECK(chain.component_prod(0) == value * (n / 2));
    CHECK(chain.prod(n - 1, n / 2) == value * (n / 2));

    LinkCutTreeSum<I> path(n);
    for (int i = 1; i < n; ++i) path.link_unchecked(i, i - 1);
    path.set(0, 3);
    path.set(n - 1, 7);
    CHECK(path.prod(0, n - 1) == 10);
    CHECK(!path.link(0, n - 1) && path.root(n - 1) == 0);
    CHECK(!path.cut(0, n - 1) && path.dist(n - 1, 0) == n - 1);
    CHECK(path.get(n - 1) == 7 && path.prod(n - 1, n - 1) == 7);
}
