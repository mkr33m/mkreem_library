#ifndef BipartiteUnionFind_HPP
#define BipartiteUnionFind_HPP

#include "Potentialized_UnionFind.hpp"

// 無向辺の追加。奇閉路のある成分では色や色の差を返さない。
class BipartiteUnionFind {
    TrackingPotentializedUnionFind<PotentialXorGroup<unsigned char>> uf_;

public:
    explicit BipartiteUnionFind(int n = 0) : uf_(n) {}
    void reset(int n) { uf_.reset(n); }

    // 辺は常に追加する。追加後に両端を含む成分が二部グラフなら true。
    bool add_edge(int u, int v) { return uf_.record_constraint(u, v, 1); }
    bool is_bipartite() const { return uf_.all_consistent(); }
    bool is_bipartite(int v) { return uf_.is_consistent(v); }

    // 代表元の色を 0 とする。成分を結合すると色が反転することがある。
    std::optional<int> color(int v) {
        if (!is_bipartite(v)) return std::nullopt;
        return uf_.potential(v);
    }
    std::optional<bool> same_color(int u, int v) {
        if (!is_bipartite(u)) return std::nullopt;
        auto d = uf_.try_diff(u, v);
        if (!d) return std::nullopt;
        return *d == 0;
    }

    int root(int v) { return uf_.root(v); }
    bool same(int u, int v) { return uf_.same(u, v); }
    int size(int v) { return uf_.size(v); }
    int component_count() const { return uf_.component_count(); }
    std::vector<std::vector<int>> groups() { return uf_.groups(); }
};

#endif // BipartiteUnionFind_HPP
