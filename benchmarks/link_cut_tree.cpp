// g++ -std=c++17 -O3 -DNDEBUG benchmarks/link_cut_tree.cpp -o bench && ./bench
#include "../DataStructure/LinkCutTree.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
// 比較用の経路和専用実装。各 splay 前に祖先をスタックに積んで反転を伝播する。
class Reference {
    struct Node {
        int ch[2] = {}, p = 0;
        bool rev = false;
        long long value = 0, sum = 0;
    };
    std::vector<Node> t;
    std::vector<int> stack;
    bool top(int x) const {
        int p = t[x].p;
        return t[p].ch[0] != x && t[p].ch[1] != x;
    }
    void pull(int x) {
        auto& a = t[x];
        a.sum = t[a.ch[0]].sum + a.value + t[a.ch[1]].sum;
    }
    void flip(int x) {
        if (!x) return;
        std::swap(t[x].ch[0], t[x].ch[1]);
        t[x].rev ^= true;
    }
    void rotate(int x) {
        int p = t[x].p, g = t[p].p, d = t[p].ch[1] == x, b = t[x].ch[!d];
        if (!top(p)) t[g].ch[t[g].ch[1] == p] = x;
        t[x].p = g;
        t[p].ch[d] = b;
        if (b) t[b].p = p;
        t[x].ch[!d] = p;
        t[p].p = x;
        pull(p);
        pull(x);
    }
    void splay(int x) {
        int n = 0;
        for (int y = x;; y = t[y].p) {
            stack[n++] = y;
            if (top(y)) break;
        }
        while (n) {
            auto& a = t[stack[--n]];
            if (a.rev) {
                flip(a.ch[0]);
                flip(a.ch[1]);
                a.rev = false;
            }
        }
        while (!top(x)) {
            int p = t[x].p, g = t[p].p;
            if (!top(p)) rotate((t[p].ch[0] == x) == (t[g].ch[0] == p) ? p : x);
            rotate(x);
        }
    }
    void expose(int x) {
        int last = 0;
        for (int y = x; y; y = t[y].p) {
            splay(y);
            t[y].ch[1] = last;
            pull(y);
            last = y;
        }
        splay(x);
    }
    void reroot(int x) { expose(x); flip(x); }
public:
    explicit Reference(const std::vector<long long>& a) : t(a.size() + 1), stack(a.size()) {
        for (std::size_t i = 1; i < t.size(); ++i) t[i].value = t[i].sum = a[i - 1];
    }
    void link_unchecked(int u, int v) { reroot(u + 1); t[u + 1].p = v + 1; }
    bool cut(int u, int v) {
        reroot(++u);
        expose(++v);
        if (t[v].ch[0] != u || t[u].ch[1]) return false;
        t[v].ch[0] = t[u].p = 0;
        pull(v);
        return true;
    }
    void set(int v, long long x) {
        expose(++v);
        t[v].value = x;
        pull(v);
    }
    long long prod(int u, int v) { reroot(u + 1); expose(v + 1); return t[v + 1].sum; }
};

struct Query { int type, u, v, w; };
using Clock = std::chrono::steady_clock;

template<class Tree>
double run(const std::vector<long long>& a, const std::vector<int>& parent,
           const std::vector<Query>& queries, std::uint64_t& checksum) {
    Tree tree(a);
    for (int i = 1; i < int(a.size()); ++i) tree.link_unchecked(i, parent[i]);
    std::uint64_t h = 0;
    const auto start = Clock::now();
    for (auto [type, u, v, w] : queries) {
        if (type == 0) {
            if (!tree.cut(u, v)) throw std::runtime_error("cut failed");
            tree.link_unchecked(u, w);
        } else if (type == 1) tree.set(u, w);
        else h = h * 1000003 + tree.prod(u, v);
    }
    checksum = h;
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
} // namespace

int main() {
    constexpr int n = 100000, q = 200000, core = n * 3 / 4;
    const char* names[] = {"random", "chain", "star"};
    for (int shape = 0; shape < 3; ++shape) {
        std::mt19937 rng(329601);
        auto pick = [&](int m) { return int(rng() % m); };
        std::vector<long long> a(n);
        for (auto& v : a) v = pick(1000000000);
        std::vector<int> parent(n);
        for (int i = 1; i < n; ++i) {
            int p = pick(std::min(i, core));
            parent[i] = i >= core || !shape ? p : shape == 1 ? i - 1 : 0;
        }
        auto current = parent;
        std::vector<Query> queries;
        for (int i = 0; i < q; ++i) {
            int type = pick(4);
            if (type == 0) {
                int u = core + pick(n - core), w = pick(core);
                queries.push_back({0, u, current[u], w});
                current[u] = w;
            } else queries.push_back({type, pick(n), pick(n), pick(1000000000)});
        }
        std::vector<double> times[2];
        std::uint64_t expected = 0;
        for (int i = 0; i < 6; ++i) {
            int k = (i ^ (i / 2)) & 1;
            std::uint64_t h;
            double ms = k ? run<LinkCutTreeSum<long long>>(a, parent, queries, h)
                          : run<Reference>(a, parent, queries, h);
            if (i && h != expected) throw std::runtime_error("checksum mismatch");
            expected = h;
            times[k].push_back(ms);
        }
        for (auto& sample : times) std::sort(sample.begin(), sample.end());
        std::cout << names[shape] << " reference=" << times[0][1] << " ms, library="
                  << times[1][1] << " ms, checksum=" << expected << '\n';
    }
}
