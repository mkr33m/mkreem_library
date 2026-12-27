#include "../Graph/HeavyLightLazy.hpp"
#include "../DataStructure/TopkSumStructure.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using ll = long long;
using Text = std::string;
std::mt19937 rng(120913);
int pick(int n) { return int(rng() % n); }

Text concat(const Text& a, const Text& b) { return a + b; }
Text unit() { return {}; }
Text paint(char c, const Text&, int n) { return Text(n, c); }
char compose(char f, char) { return f; }
using PaintTree = HeavyLightLazyMonoid<Text, concat, unit, char, paint, compose>;

// 長さを含まない mapping と非可換な合成順序も確認する。
Text translate(const Text& f, Text a) {
    for (auto& c : a) c = f[c - 'a'];
    return a;
}
using TranslateTree = HeavyLightLazyMonoid<Text, concat, unit, Text, translate, translate>;

void check_tree(int n, bool directed, bool build, bool edges, int shape) {
    std::vector<int> ids(n), par(n, -1), depth(n), eid(n, -1), sizes(n, 1);
    std::iota(ids.begin(), ids.end(), 0);
    std::shuffle(ids.begin(), ids.end(), rng);
    const int root = ids.front();
    Tree<int> tree(n, root);
    for (int i = 1; i < n; ++i) {
        int v = ids[i], p = ids[shape == 0 ? 0 : shape == 1 ? i - 1 : pick(i)];
        par[v] = p;
        depth[v] = depth[p] + 1;
    }
    for (int i = n - 1; i; --i) sizes[par[ids[i]]] += sizes[ids[i]];
    std::shuffle(ids.begin() + 1, ids.end(), rng);
    std::vector<std::vector<int>> children(n);
    std::vector<ll> a(n - int(edges));
    std::vector<Text> labels(a.size());
    for (int i = 1; i < n; ++i) {
        const int v = ids[i], p = par[v], w = pick(101) - 50;
        eid[v] = i - 1;
        children[p].push_back(v);
        if (edges) a[i - 1] = w;
        if (directed) tree.add_directed_edge(p, v, w);
        else if (pick(2)) tree.add_edge(p, v, w);
        else tree.add_edge(v, p, w);
    }
    if (build) tree.build();
    auto mode = edges ? HeavyLightTarget::Edge : HeavyLightTarget::Vertex;
    HeavyLightLazy<ll> hld(tree, mode);
    EulerTourIndex original(tree);
    for (int i = 0; i < int(a.size()); ++i) {
        assert(hld.get(i) == a[i]);
        labels[i] = Text(1, 'a' + pick(4));
    }
    PaintTree paint_tree(tree, labels, mode);
    TranslateTree translate_tree(tree, labels, mode);
    std::vector<Text> translated = labels;
    std::vector<int> order;
    auto dfs = [&](auto self, int v, bool heavy) -> void {
        order.push_back(v);
        int h = -1;
        if (heavy) {
            for (int w : children[v]) if (h == -1 || sizes[h] < sizes[w]) h = w;
            if (h != -1) self(self, h, true);
        }
        for (int w : children[v]) if (w != h) self(self, w, heavy);
    };
    dfs(dfs, root, false);
    for (int i = 0; i < n; ++i) assert(original.vertex_at(i) == order[i]);
    order.clear();
    dfs(dfs, root, true);
    for (int i = 0; i < n; ++i) {
        int v = order[i];
        assert(hld.vertex_at(i) == v && hld.chain_vertex_at(i) == v);
        assert(hld.in(v) == i && hld.chain_pos(v) == i && hld.out(v) == i + sizes[v]);
        if (v != root) assert(hld.edge_pos(eid[v]) == i);
    }

    auto index = [&](int v) { return edges ? eid[v] : v; };
    auto collect = [&](int u, int v, bool path) {
        std::vector<int> left, right;
        if (path) {
            while (u != v) {
                if (depth[u] >= depth[v]) { left.push_back(index(u)); u = par[u]; }
                else { right.push_back(index(v)); v = par[v]; }
            }
            if (!edges) left.push_back(u);
            left.insert(left.end(), right.rbegin(), right.rend());
        } else {
            int l = int(std::find(order.begin(), order.end(), u) - order.begin());
            for (int i = l + int(edges); i < l + sizes[u]; ++i) left.push_back(index(order[i]));
        }
        return left;
    };

    for (int q = 0; q < 240; ++q) {
        const int u = pick(n), v = pick(n), x = pick(51) - 25;
        bool path = pick(2);
        const auto active = collect(u, v, path);
        switch (pick(6)) {
            case 0:
                if (path) hld.add_path(u, v, x);
                else hld.add_subtree(u, x);
                for (int i : active) a[i] += x;
                break;
            case 1:
                if (path) hld.assign_path(u, v, x);
                else hld.assign_subtree(u, x);
                for (int i : active) a[i] = x;
                break;
            case 2: {
                const char c = 'a' + pick(4);
                const Text table = pick(2) ? "bcad" : "ddba";
                if (path) {
                    paint_tree.apply_path(u, v, c);
                    translate_tree.apply_path(u, v, table);
                } else {
                    paint_tree.apply_subtree(u, c);
                    translate_tree.apply_subtree(u, table);
                }
                for (int i : active) {
                    labels[i] = Text(1, c);
                    translated[i] = translate(table, translated[i]);
                }
                break;
            }
            case 3:
                if (!a.empty()) {
                    int i = pick(int(a.size()));
                    hld.set(i, x);
                    a[i] = x;
                    assert(hld.get(i) == x && paint_tree.get(i) == labels[i]);
                }
                break;
            default: {
                ll s = 0, mn = LLONG_MAX, mx = LLONG_MIN;
                Text str, tr;
                for (int i : active) {
                    s += a[i];
                    mn = std::min(mn, a[i]);
                    mx = std::max(mx, a[i]);
                    str += labels[i];
                    tr += translated[i];
                }
                if (path) {
                    assert(hld.sum_path(u, v) == s);
                    assert(hld.min_path(u, v) == mn && hld.max_path(u, v) == mx);
                    assert(paint_tree.prod_path(u, v) == str);
                    assert(translate_tree.prod_path(u, v) == tr);
                } else {
                    assert(hld.sum_subtree(u) == s);
                    assert(hld.min_subtree(u) == mn && hld.max_subtree(u) == mx);
                    assert(paint_tree.prod_subtree(u) == str);
                    assert(translate_tree.prod_subtree(u) == tr);
                }
            }
        }
    }
}

void trees() {
    for (int rep = 0; rep < 280; ++rep)
        check_tree(rep < 8 ? 1 : 2 + pick(70), rep & 1, rep & 2, rep & 4, rep % 5);

    Tree<> single(1);
    bool bad = false;
    try { HeavyLightLazy<int> h(single, std::vector<int>{}, HeavyLightTarget::Vertex); }
    catch (const std::invalid_argument&) { bad = true; }
    assert(bad);

    constexpr int n = 200000;
    Tree<> path(n);
    for (int v = 1; v < n; ++v) path.add_directed_edge(v - 1, v);
    HeavyLightLazy h(path, std::vector<int>(n, 2000000000));
    h.add_path(0, n - 1, -1);
    h.assign_subtree(n / 2, -2000000000);
    assert(h.sum_path(n - 1, 0) == -n / 2);
    assert(h.sum_subtree(n / 2) == -2000000000LL * (n / 2));
}

void topk() {
    CompressedTopkSum<int, ll> none({});
    assert(none.sum_le(0) == 0 && none.abs_sum(1) == 0 && none.median_cost() == 0);
    CompressedTopkSum<ll, __int128> big({LLONG_MIN, LLONG_MAX});
    big.insert(LLONG_MIN);
    big.insert(LLONG_MAX);
    const __int128 distance = (__int128(1) << 64) - 1;
    assert(big.abs_sum(LLONG_MAX) == distance && big.median_cost() == distance);
    assert(big.sum_le(LLONG_MAX) == -1 && big.range_sum(LLONG_MIN, LLONG_MAX) == LLONG_MIN);
    big.clear();
    big.insert(LLONG_MAX, INT_MAX);
    assert(big.count_le(LLONG_MAX) == INT_MAX && big.median_cost() == 0);
    assert(big.abs_sum(LLONG_MIN) == distance * INT_MAX);
    CompressedTopkSum<ll> wrap({LLONG_MIN, LLONG_MIN + 1});
    wrap.insert(LLONG_MIN, 5);
    wrap.insert(LLONG_MIN + 1, 2);
    assert(wrap.abs_sum(LLONG_MIN + 2) == 12 && wrap.median_cost() == 2);

    std::vector<int> candidates;
    for (int i = -30; i <= 30; i += 3) candidates.push_back(i);
    for (int trial = 0; trial < 100; ++trial) {
        CompressedTopkSum<int, ll> data(candidates);
        std::vector<int> a;
        for (int q = 0; q < 400; ++q) {
            if (a.empty() || pick(2)) {
                int x = candidates[pick(int(candidates.size()))], k = pick(5);
                data.insert(x, k);
                a.insert(std::lower_bound(a.begin(), a.end(), x), k, x);
            } else {
                int i = pick(int(a.size()));
                data.erase(a[i]);
                a.erase(a.begin() + i);
            }
            int x = pick(91) - 45, y = pick(91) - 45, n = int(a.size());
            ll lt = 0, le = 0, range = 0, cost = 0, med = 0;
            int clt = 0, cle = 0, cr = 0;
            for (int t : a) {
                if (t < x) { lt += t; ++clt; }
                if (t <= x) { le += t; ++cle; }
                if (x <= t && t < y) { range += t; ++cr; }
                cost += std::abs(t - x);
                med += std::abs(t - a[n / 2]);
            }
            assert(data.count_sum_lt(x) == std::make_pair(clt, lt));
            assert(data.count_sum_le(x) == std::make_pair(cle, le));
            assert(data.count_lt(x) == clt && data.count_le(x) == cle);
            assert(data.sum_lt(x) == lt && data.sum_le(x) == le);
            assert(data.range_freq(x, y) == cr && data.range_sum(x, y) == range);
            assert(data.abs_sum(x) == cost && data.median_cost() == med);
            if (n) assert(data.median() == a[(n - 1) / 2] && data.upper_median() == a[n / 2]);
        }
    }
}
} // namespace

int main() {
    trees();
    topk();
}
