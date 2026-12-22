#ifndef PersistentUnionFind_HPP
#define PersistentUnionFind_HPP

#include <cassert>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

// 完全永続。任意の版を起点に、変更した 2 頂点への経路だけを複製する。
class PersistentUnionFind {
    static constexpr int bits = 3;
    static constexpr int width = 1 << bits;
    // ページ単位で拡張し、節点数が増えても過去版の全節点をコピーしない。
    static constexpr int page_bits = 13;
    static constexpr int page_size = 1 << page_bits;

    // 内部節点では子の番号、葉では負のサイズまたは親番号。未生成部分は全て -1。
    struct Node { int data[width]; };
    struct Version { int top, components; };
    int n_ = 0, shift_ = 0, used_ = 0;
    std::vector<Version> versions_;
    std::vector<std::vector<Node>> pages_;

    const Node& node(int i) const {
        return pages_[i >> page_bits][i & (page_size - 1)];
    }
    Node& node(int i) {
        return pages_[i >> page_bits][i & (page_size - 1)];
    }

    int clone(int from) {
        if (used_ == std::numeric_limits<int>::max())
            throw std::length_error("PersistentUnionFind: too many nodes");
        if ((used_ & (page_size - 1)) == 0) pages_.emplace_back(page_size);
        int id = used_++;
        if (from < 0) {
            for (int& x : node(id).data) x = -1;
        } else {
            node(id) = node(from);
        }
        return id;
    }

    // ここで触るのは新しい版で複製済みの親だけ。
    int copy_child(int p, int d) {
        int child = clone(node(p).data[d]);
        node(p).data[d] = child;
        return child;
    }

    int update(int top, int a, int b, int size) {
        int res = clone(top), p = res, s = shift_;
        while (s > 0 && (a >> s) == (b >> s)) {
            p = copy_child(p, (a >> s) & (width - 1));
            s -= bits;
        }
        int q = p;
        for (; s > 0; s -= bits) {
            p = copy_child(p, (a >> s) & (width - 1));
            q = copy_child(q, (b >> s) & (width - 1));
        }
        node(p).data[a & (width - 1)] = size;
        node(q).data[b & (width - 1)] = a;
        return res;
    }

    // 根と負のサイズを一度の探索で取得。経路圧縮による過去版の変更は行わない。
    std::pair<int, int> find(int top, int v) const {
        assert(0 <= v && v < n_);
        for (;;) {
            int p = top;
            for (int s = shift_; s > 0 && p >= 0; s -= bits)
                p = node(p).data[(v >> s) & (width - 1)];
            if (p < 0) return {v, -1};
            int x = node(p).data[v & (width - 1)];
            if (x < 0) return {v, x};
            v = x;
        }
    }
    Version at(int t) const {
        assert(0 <= t && t < version_count());
        return versions_[t];
    }
    int append(Version state) {
        if (version_count() == std::numeric_limits<int>::max())
            throw std::length_error("PersistentUnionFind: too many versions");
        versions_.push_back(state);
        return version();
    }

public:
    explicit PersistentUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        if (n < 0) throw std::length_error("PersistentUnionFind: negative size");
        n_ = n;
        shift_ = 0;
        for (int hi = n - 1; hi >= width; hi >>= bits) shift_ += bits;
        used_ = 0;
        pages_.clear();
        versions_.assign(1, Version{-1, n});
    }
    void reset() { reset(n_); }
    int vertex_count() const { return n_; }
    int version_count() const { return int(versions_.size()); }
    int version() const { return version_count() - 1; }
    int component_count(int t) const { return at(t).components; }
    int component_count() const { return component_count(version()); }
    bool connected(int t) const { return component_count(t) <= 1; }
    bool connected() const { return connected(version()); }

    int root(int v, int t) const { return find(at(t).top, v).first; }
    int root(int v) const { return root(v, version()); }
    int leader(int v, int t) const { return root(v, t); }
    int leader(int v) const { return root(v); }
    int size(int v, int t) const { return -find(at(t).top, v).second; }
    int size(int v) const { return size(v, version()); }
    bool same(int u, int v, int t) const { return root(u, t) == root(v, t); }
    bool same(int u, int v) const { return same(u, v, version()); }

    // merge の戻り値は代表元ではなく新しい版番号。重複時も版を 1 個追加する。
    int merge(int u, int v, int t) {
        auto base = at(t);
        auto [a, x] = find(base.top, u);
        auto [b, y] = find(base.top, v);
        if (a == b) return append(base);
        if (x > y) std::swap(a, b);
        return append({update(base.top, a, b, x + y), base.components - 1});
    }
    int merge(int u, int v) { return merge(u, v, version()); }
    int fork(int t) { return append(at(t)); }
};

#endif // PersistentUnionFind_HPP
