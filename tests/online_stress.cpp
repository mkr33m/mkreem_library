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
void conversion_limits() {
    std::vector<std::pair<int, int>> edges;
    for (int i = 1; i < 128; ++i) edges.emplace_back(i-1, i);
    LinkCutTreeGroup<I, add, zero, negate_value> tree(std::vector<I>(128, 1), edges);
    LinkCutTreeSum<I> zeros(128, edges);
    zeros.set(2, 50);
    CHECK(zeros.path_prod(0, 127) == 50);
    CHECK(zeros.cut(30, 31));
    zeros.link_unchecked(0, 31);
    CHECK(zeros.root(127) == 31 && zeros.path_prod(30, 127) == 50);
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
unsigned merge_u(unsigned a, unsigned b) { return a ^ b; }
int main() {
    std::mt19937 rnd(814379);
    int count = 0;
    for (int round = 0; round < 240; ++round) {
        int n = round < 220 ? 128+int(rnd()%480) : 2400;
        int spine = (round%3==0 ? n-20 : round%3==1 ? n/4 : 1);
        std::vector<std::pair<int,int>> edges;
        std::vector<I> a(n);
        for (int i=1; i<n; ++i) {
            a[i]=int(rnd()%211)-150;
            edges.emplace_back(i, i<spine ? i-1 : int(rnd()%i));
        }
        std::shuffle(edges.begin(), edges.end(), rnd);
        LinkCutTreeGroup<I,add,zero,negate_value> g(a,edges);
        LinkCutTreeSum<I> t(a,edges);
        Sums ref(a,edges);
        ref.make_root(0);
        g.make_root(0);
        t.make_root(0);
        for(int k=0;k<300;++k){
            int j=int(rnd()%(n-1));
            auto [u,v]=edges[j];
            if (rnd()&1) std::swap(u,v);
            CHECK(ref.cut(u,v) && g.cut(u,v) && t.cut(u,v));
            if (k % 53 == 0) {
                auto cp=g;
                CHECK(!cp.connected(u,v) && cp.root(u)==u && cp.root(v)==v);
                CHECK(cp.component_prod(v)==ref.component_prod(v));
            }
            int x=int(rnd()%n),y=ref.connected(u,x) ? v:u;
            if ((rnd()&3)==0) {
                int z=int(rnd()%n);
                if(!ref.connected(x,z)) y=z;
            }
            if (rnd()&1) std::swap(x,y);
            edges[j]={x,y};
            ref.link_unchecked(x,y);
            t.link_unchecked(x,y);
            g.link_unchecked(x,y);
            int s=int(rnd()%n),z=int(rnd()%n);
            CHECK(t.root(z)==ref.root(z) && g.root(s)==ref.root(s));
            t.set(z,k);g.set(z,k);ref.set(z,k);
            CHECK(t.path_prod(z,s)==ref.path_prod(z,s));
            auto [p,q]=edges[rnd()%(n-1)];
            CHECK(g.edge_side_prod(p,q)==ref.edge_side_prod(p,q));
            CHECK(g.edge_side_prod(q,p)==ref.edge_side_prod(q,p));
            if (k%13==0) {
                t.make_root(z);g.make_root(z);ref.make_root(z);
            }
            ++count;
        }
    }
    std::vector<std::pair<int,int>> es;
    for(int i=1;i<1300;++i) es.emplace_back(i,i<541?i-1:0);
    LinkCutTree<unsigned,merge_u,zero,void,nullptr,nullptr,nullptr,true> t(1300,es);
    t.set(540,7);
    CHECK(t.path_prod(540,3)==7);
    LinkCutTreeGroup<I,add,zero,negate_value> g(1300,es);
    g.set(540,-515);
    CHECK(g.edge_side_prod(13,14)==-515);
    std::cout << "OK " << count << " random online edge exchanges plus depth limits and conversion of identity" << std::endl;
}