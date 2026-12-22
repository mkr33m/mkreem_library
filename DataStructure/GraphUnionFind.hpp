#ifndef GraphUnionFind_HPP
#define GraphUnionFind_HPP

#include "UnionFind.hpp"
#include <limits>
#include <stdexcept>
#include <vector>

// 無向多重グラフ。自己ループ・多重辺も 1 本ずつ数える。
class GraphUnionFind : private UnionFind {
    // 成分の閉路階数 = 辺数 - (頂点数 - 1)。成分間の辺を張るときは足すだけでよい。
    std::vector<long long> rank_;
    long long edges_ = 0;
    int trees_ = 0;

public:
    using UnionFind::vertex_count;
    using UnionFind::component_count;
    using UnionFind::connected;
    using UnionFind::is_root;
    using UnionFind::root;
    using UnionFind::leader;
    using UnionFind::same;
    using UnionFind::size;
    using UnionFind::roots;
    using UnionFind::component_ids;
    using UnionFind::groups;

    explicit GraphUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        UnionFind::reset(n);
        rank_.assign(n, 0);
        edges_ = 0;
        trees_ = n;
    }
    void reset() { reset(vertex_count()); }

    // 異なる成分を結んだときだけ true。同じ成分でも辺は追加される。
    bool add_edge(int u, int v) {
        if (edges_ == std::numeric_limits<long long>::max())
            throw std::overflow_error("GraphUnionFind: too many edges");
        auto [a, b] = UnionFind::merge_info(u, v);
        ++edges_;
        if (b == -1) {
            trees_ -= rank_[a] == 0;
            ++rank_[a];
            return false;
        }
        // 木同士なら木が 2 個から 1 個に、木と非木なら 1 個から 0 個になる。
        trees_ -= rank_[a] == 0 || rank_[b] == 0;
        rank_[a] += rank_[b];
        return true;
    }

    long long edge_count() const { return edges_; }
    long long edge_count(int v) {
        int r = root(v);
        return rank_[r] + (size(r) - 1);
    }
    long long cycle_rank() const { return edges_ - (vertex_count() - component_count()); }
    long long cycle_rank(int v) { return rank_[root(v)]; }
    int tree_component_count() const { return trees_; }
    bool is_forest() const { return trees_ == component_count(); }
    bool is_tree(int v) { return cycle_rank(v) == 0; }
    bool is_unicyclic(int v) { return cycle_rank(v) == 1; }
};

#endif // GraphUnionFind_HPP
