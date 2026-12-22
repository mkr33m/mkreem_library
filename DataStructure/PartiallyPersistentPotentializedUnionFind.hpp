#ifndef PartiallyPersistentPotentializedUnionFind_HPP
#define PartiallyPersistentPotentializedUnionFind_HPP

#include "Potentialized_UnionFind.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

// 時刻 0 は初期状態。更新は最新版に対してのみ行い、成功・重複・矛盾ともに 1 時刻進む。
// 根が子になるのは高々 1 回なので、親辺には結合時刻を 1 個記録すればよい。
template <class Group>
class PartiallyPersistentPotentializedUnionFind {
public:
    using S = typename Group::S;
    using MergeResult = PotentialMergeResult;

private:
    struct SizeChange {
        std::size_t time;
        int size;
    };
    std::vector<int> parent_or_size_;
    std::vector<S> edge_; // p(parent)^{-1} p(child)
    std::vector<std::size_t> linked_at_; // 0 は現在も根
    std::vector<std::vector<SizeChange>> sizes_;
    std::vector<std::size_t> merged_at_;
    std::size_t time_ = 0;

    bool has_parent(int v, std::size_t t) const {
        return linked_at_[v] != 0 && linked_at_[v] <= t;
    }

    template <bool Check>
    MergeResult join(int u, int v, const S& delta) {
        auto [a, wu] = find(u);
        auto [b, wv] = find(v);
        ++time_;
        if (a == b) {
            if constexpr (Check) {
                if (!(Group::op(Group::inv(wv), wu) == delta)) return MergeResult::contradiction;
            }
            return MergeResult::already_satisfied;
        }
        bool reverse = parent_or_size_[a] < parent_or_size_[b];
        if (reverse) std::swap(a, b);
        edge_[a] = potentialized_uf_detail::link_weight<Group>(wu, wv, delta, reverse);
        parent_or_size_[b] += parent_or_size_[a];
        parent_or_size_[a] = b;
        linked_at_[a] = time_;
        sizes_[b].push_back({time_, -parent_or_size_[b]});
        merged_at_.push_back(time_);
        return MergeResult::merged;
    }

public:
    explicit PartiallyPersistentPotentializedUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        if (n < 0) throw std::length_error("PartiallyPersistentPotentializedUnionFind: negative size");
        parent_or_size_.assign(n, -1);
        edge_.assign(n, Group::e());
        linked_at_.assign(n, 0);
        sizes_.clear();
        sizes_.resize(n);
        merged_at_.clear();
        time_ = 0;
    }

    std::size_t time() const { return time_; }

    int root(int v, std::size_t t) const {
        assert(t <= time_);
        while (has_parent(v, t)) v = parent_or_size_[v];
        return v;
    }
    int root(int v) const { return root(v, time_); }
    int leader(int v, std::size_t t) const { return root(v, t); }
    int leader(int v) const { return root(v); }

    std::pair<int, S> find(int v, std::size_t t) const {
        assert(t <= time_);
        if (!has_parent(v, t)) return {v, Group::e()};
        S w = edge_[v];
        v = parent_or_size_[v];
        while (has_parent(v, t)) {
            w = Group::op(edge_[v], w);
            v = parent_or_size_[v];
        }
        return {v, std::move(w)};
    }
    std::pair<int, S> find(int v) const { return find(v, time_); }

    bool same(int u, int v, std::size_t t) const { return root(u, t) == root(v, t); }
    bool same(int u, int v) const { return same(u, v, time_); }

    int size(int v, std::size_t t) const {
        const auto& h = sizes_[root(v, t)];
        auto it = std::upper_bound(h.begin(), h.end(), t,
            [](std::size_t x, const SizeChange& y) { return x < y.time; });
        return it == h.begin() ? 1 : (it - 1)->size;
    }
    int size(int v) const { return -parent_or_size_[root(v)]; }

    int component_count(std::size_t t) const {
        assert(t <= time_);
        auto it = std::upper_bound(merged_at_.begin(), merged_at_.end(), t);
        return int(parent_or_size_.size()) - int(it - merged_at_.begin());
    }
    int component_count() const { return int(parent_or_size_.size() - merged_at_.size()); }

    S weight_at(int v, std::size_t t) const { return find(v, t).second; }
    S weight(int v) const { return weight_at(v, time_); }
    S potential(int v, std::size_t t) const { return weight_at(v, t); }
    S potential(int v) const { return weight(v); }

    S diff(int u, int v, std::size_t t) const {
        auto [a, wu] = find(u, t);
        auto [b, wv] = find(v, t);
        assert(a == b);
        return Group::op(Group::inv(wv), wu);
    }
    S diff(int u, int v) const { return diff(u, v, time_); }
    S weight(int u, int v) const { return diff(u, v); }

    std::optional<S> try_diff(int u, int v, std::size_t t) const {
        auto [a, wu] = find(u, t);
        auto [b, wv] = find(v, t);
        if (a != b) return std::nullopt;
        return Group::op(Group::inv(wv), wu);
    }
    std::optional<S> try_diff(int u, int v) const { return try_diff(u, v, time_); }

    // 根へ向かうほど結合時刻が大きい。古い辺から辿り、初めて合流する時刻を得る。
    std::optional<std::size_t> first_connected(int u, int v) const {
        std::size_t t = 0;
        while (u != v) {
            if (linked_at_[u] == 0 && linked_at_[v] == 0) return std::nullopt;
            if (linked_at_[u] == 0 ||
                (linked_at_[v] != 0 && linked_at_[v] < linked_at_[u])) std::swap(u, v);
            t = linked_at_[u];
            u = parent_or_size_[u];
        }
        return t;
    }

    bool consistent(int u, int v, const S& delta, std::size_t t) const {
        auto d = try_diff(u, v, t);
        return !d || *d == delta;
    }
    bool consistent(int u, int v, const S& delta) const {
        return consistent(u, v, delta, time_);
    }
    bool merge(int u, int v, const S& delta) {
        return join<false>(u, v, delta) == MergeResult::merged;
    }
    MergeResult try_merge(int u, int v, const S& delta) {
        return join<true>(u, v, delta);
    }
    bool add_constraint(int u, int v, const S& delta) {
        return try_merge(u, v, delta) != MergeResult::contradiction;
    }
};

#endif // PartiallyPersistentPotentializedUnionFind_HPP
