#include "../DataStructure/BipartiteUnionFind.hpp"
#include "../DataStructure/PotentializedUnionFindWithData.hpp"
#include <cassert>
#include <numeric>
#include <random>
#include <vector>

void conflicts() {
    TrackingPotentializedUnionFind<PotentialAdditiveGroup<>> uf(6);
    assert(uf.record_constraint(1, 0, 7));
    assert(!uf.add_constraint(1, 0, 9));
    assert(uf.all_consistent());
    assert(!uf.record_constraint(1, 0, 9));
    assert(!uf.record_constraint(1, 0, 7));
    assert(!uf.record_constraint(2, 2, 1));
    assert(!uf.record_constraint(2, 2, 2));
    assert(uf.inconsistent_component_count() == 2);
    assert(!uf.record_constraint(1, 2, 1));
    assert(uf.inconsistent_component_count() == 1);
    assert(uf.merge(3, 4, -3) && uf.merge(3, 5, 0));
    assert(uf.is_consistent(5));
    assert(uf.add_constraint(0, 3, 10));
    assert(!uf.is_consistent(5) && !uf.all_consistent());
    assert(uf.inconsistent_component_count() == 1);
    uf.reset(2);
    assert(uf.all_consistent() && uf.is_consistent(1) && uf.component_count() == 2);
}

void bipartite(std::mt19937& rng) {
    BipartiteUnionFind uf;
    assert(uf.is_bipartite());
    for (int n = 1; n <= 35; ++n) {
        uf.reset(n);
        std::vector<std::vector<int>> g(n);
        for (int t = 0; t < 3 * n; ++t) {
            int u = rng() % n, v = rng() % n;
            g[u].push_back(v);
            g[v].push_back(u);
            bool ok = uf.add_edge(u, v);
            std::vector<int> color(n, -1), id(n);
            std::vector<bool> bad(n, false);
            int cnt = 0;
            for (int s = 0; s < n; ++s) {
                if (color[s] != -1) continue;
                ++cnt;
                color[s] = 0;
                std::vector<int> q{s};
                for (int i = 0; i < int(q.size()); ++i) {
                    int x = q[i];
                    id[x] = s;
                    for (int y : g[x]) {
                        if (color[y] == -1) {
                            color[y] = color[x] ^ 1;
                            q.push_back(y);
                        } else if (color[y] == color[x]) {
                            bad[s] = true;
                        }
                    }
                }
                assert(uf.size(s) == int(q.size()));
            }
            assert(uf.component_count() == cnt && int(uf.groups().size()) == cnt);
            assert(uf.is_bipartite() == (std::count(bad.begin(), bad.end(), true) == 0));
            assert(ok == !bad[id[u]]);
            for (int a = 0; a < n; ++a) {
                int b = rng() % n;
                assert(uf.is_bipartite(a) == !bad[id[a]]);
                assert(uf.same(a, b) == (id[a] == id[b]));
                auto c = uf.color(a);
                if (bad[id[a]]) assert(!c);
                else assert(c == (color[a] ^ color[uf.root(a)]));
                auto equal = uf.same_color(a, b);
                if (bad[id[a]] || id[a] != id[b]) assert(!equal);
                else assert(equal == (color[a] == color[b]));
            }
        }
    }
}

struct Sum {
    using S = long long;
    static S e() { return 0; }
    static S op(S a, S b) { return a + b; }
};

void data(std::mt19937& rng) {
    using UF = PotentializedUnionFindWithData<PotentialAdditiveGroup<>, Sum>;
    UF uf(std::vector<long long>{2, 3, 5});
    assert(uf.merge(0, 1, 4) && uf.component_data(0) == 5);
    assert(!uf.add_constraint(0, 1, 8) && uf.component_data(1) == 5);
    uf.set_component_data(0, 17);
    assert(uf.add_constraint(1, 2, 9) && uf.component_data(2) == 22);
    assert(uf.diff(0, 2) == 13);
    uf.reset(1);
    assert(uf.component_data(0) == 0);
    for (int n = 1; n <= 50; ++n) {
        std::vector<int> id(n);
        std::iota(id.begin(), id.end(), 0);
        std::vector<long long> value(n, 1);
        uf.reset(value);
        for (int t = 0; t < 5 * n; ++t) {
            int a = rng() % n, b = rng() % n, k = int(rng() % 201) - 100;
            if (rng() % 2) {
                value[a] += k;
                uf.apply(a, k);
            } else {
                int before = id[a], after = id[b];
                auto result = uf.try_merge(a, b, a - b);
                assert(result == (before == after ? PotentialMergeResult::already_satisfied
                                                  : PotentialMergeResult::merged));
                for (auto& x : id) if (x == before) x = after;
            }
            long long total = 0;
            for (int v = 0; v < n; ++v) if (id[v] == id[a]) total += value[v];
            assert(uf.component_data(a) == total);
        }
    }
}

int main() {
    std::mt19937 rng(998244353);
    conflicts();
    bipartite(rng);
    data(rng);
}
