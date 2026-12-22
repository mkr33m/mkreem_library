#ifndef UnionFind_HPP
#define UnionFind_HPP

#include <cassert>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

class UnionFind {
    // 根なら -成分サイズ、それ以外なら親の頂点番号。
    std::vector<int> parent_or_size_;
    int component_count_ = 0;

    static int checked_count(int n) {
        if (n < 0) throw std::length_error("UnionFind: negative vertex count");
        return n;
    }

public:
    UnionFind() = default;
    UnionFind(int n) : parent_or_size_(checked_count(n), -1), component_count_(n) {}

    int vertex_count() const { return static_cast<int>(parent_or_size_.size()); }
    int component_count() const { return component_count_; }
    bool connected() const { return component_count_ <= 1; }

    void reset(int n) {
        parent_or_size_.assign(checked_count(n), -1);
        component_count_ = n;
    }
    void reset() { reset(vertex_count()); }

    int add_vertex() {
        const int v = vertex_count();
        if (v == std::numeric_limits<int>::max())
            throw std::length_error("UnionFind: too many vertices");
        parent_or_size_.push_back(-1);
        ++component_count_;
        return v;
    }

    bool is_root(int v) const {
        assert(0 <= v && v < vertex_count());
        return parent_or_size_[v] < 0;
    }

    int root(int v) {
        assert(0 <= v && v < vertex_count());
        int p = parent_or_size_[v];
        if (p < 0) return v;
        int r = parent_or_size_[p];
        if (r < 0) return p;
        // 深さ 2 以上。既に根を指す辺には書き込まない。
        while (parent_or_size_[r] >= 0) r = parent_or_size_[r];
        while (p != r) {
            parent_or_size_[v] = r;
            v = p;
            p = parent_or_size_[v];
        }
        return r;
    }

    int leader(int v) { return root(v); }
    bool same(int u, int v) { return root(u) == root(v); }
    int size(int v) { return -parent_or_size_[root(v)]; }

    // {残る根, 吸収された根}。すでに同じ成分なら第 2 要素は -1。
    std::pair<int, int> merge_info(int u, int v) {
        int a = root(u), b = root(v);
        if (a == b) return {a, -1};
        if (parent_or_size_[a] > parent_or_size_[b]) std::swap(a, b);
        parent_or_size_[a] += parent_or_size_[b];
        parent_or_size_[b] = a;
        --component_count_;
        return {a, b};
    }

    int merge(int u, int v) { return merge_info(u, v).first; }
    bool unite(int u, int v) { return merge_info(u, v).second != -1; }

    std::vector<int> roots() const {
        std::vector<int> res;
        res.reserve(component_count_);
        for (int v = 0; v < vertex_count(); ++v)
            if (is_root(v)) res.push_back(v);
        return res;
    }

    // 代表元の昇順で 0, 1, ... と番号を振る。groups()[id[v]] が v の成分。
    std::vector<int> component_ids() {
        std::vector<int> id(vertex_count());
        if (connected()) return id;
        int next = 0;
        for (int v = 0; v < vertex_count(); ++v)
            if (is_root(v)) id[v] = next++;
        for (int v = 0; v < vertex_count(); ++v)
            if (!is_root(v)) id[v] = id[root(v)];
        return id;
    }

    std::vector<std::vector<int>> groups() {
        std::vector<std::vector<int>> res(component_count_);
        if (component_count_ == vertex_count()) {
            for (int v = 0; v < vertex_count(); ++v) res[v].push_back(v);
            return res;
        }
        if (component_count_ == 1) {
            res[0].resize(vertex_count());
            std::iota(res[0].begin(), res[0].end(), 0);
            return res;
        }
        // 一時的に全頂点分の vector を作らず、各成分の領域を一度だけ確保する。
        std::vector<int> id(vertex_count());
        int next = 0;
        for (int v = 0; v < vertex_count(); ++v) {
            if (is_root(v)) {
                res[next].reserve(-parent_or_size_[v]);
                id[v] = next++;
            }
        }
        for (int v = 0; v < vertex_count(); ++v) res[id[root(v)]].push_back(v);
        return res;
    }
};

#endif // UnionFind_HPP
