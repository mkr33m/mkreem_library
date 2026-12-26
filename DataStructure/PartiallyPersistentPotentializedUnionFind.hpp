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
    std::vector<int> parent_or_size_, slot_;
    std::vector<S> edge_; // p(parent)^{-1} p(child)
    std::vector<std::size_t> linked_at_; // 0 は現在も根
    std::vector<std::vector<SizeChange>> sizes_;
    std::vector<std::size_t> merged_at_;
    std::size_t time_ = 0;

    // 初めて残る根は単独頂点同士の結合でサイズ 2 になる。初回は結合の
    // 通し番号を負で持ち、2 回目から専用の履歴を作ってその番号を正で持つ。
    void record_size(int r) {
        int& slot = slot_[r];
        if (slot == 0) {
            slot = -int(merged_at_.size());
        } else if (slot < 0) {
            sizes_.push_back({{merged_at_[-slot - 1], 2}, {time_, -parent_or_size_[r]}});
            slot = int(sizes_.size());
        } else {
            sizes_[slot - 1].push_back({time_, -parent_or_size_[r]});
        }
    }

    // 最新版では親と根の区別が符号だけでつき、結合時刻を読む必要がない。
    bool has_parent(int v) const { return parent_or_size_[v] >= 0; }
    bool has_parent(int v, std::size_t t) const {
        return linked_at_[v] != 0 && linked_at_[v] <= t;
    }

    template <class... Time>
    std::pair<int, S> find_impl(int v, Time... t) const {
        if (!has_parent(v, t...)) return {v, Group::e()};
        S w = edge_[v];
        v = parent_or_size_[v];
        while (has_parent(v, t...)) {
            w = Group::op(edge_[v], w);
            v = parent_or_size_[v];
        }
        return {v, std::move(w)};
    }

    template <class... Time>
    S diff_impl(int u, int v, Time... t) const {
        auto [a, wu] = find(u, t...);
        auto [b, wv] = find(v, t...);
        assert(a == b);
        return Group::op(Group::inv(wv), wu);
    }

    template <class... Time>
    std::optional<S> try_diff_impl(int u, int v, Time... t) const {
        auto [a, wu] = find(u, t...);
        auto [b, wv] = find(v, t...);
        if (a != b) return std::nullopt;
        return Group::op(Group::inv(wv), wu);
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
        merged_at_.push_back(time_);
        record_size(b);
        return MergeResult::merged;
    }

public:
    explicit PartiallyPersistentPotentializedUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        if (n < 0) throw std::length_error("PartiallyPersistentPotentializedUnionFind: negative size");
        parent_or_size_.assign(n, -1);
        slot_.assign(n, 0);
        edge_.assign(n, Group::e());
        linked_at_.assign(n, 0);
        sizes_.clear();
        merged_at_.clear();
        time_ = 0;
    }

    std::size_t time() const { return time_; }

    int root(int v, std::size_t t) const {
        assert(t <= time_);
        while (has_parent(v, t)) v = parent_or_size_[v];
        return v;
    }
    int root(int v) const {
        while (has_parent(v)) v = parent_or_size_[v];
        return v;
    }
    int leader(int v, std::size_t t) const { return root(v, t); }
    int leader(int v) const { return root(v); }

    std::pair<int, S> find(int v, std::size_t t) const {
        assert(t <= time_);
        return find_impl(v, t);
    }
    std::pair<int, S> find(int v) const { return find_impl(v); }

    bool same(int u, int v, std::size_t t) const { return root(u, t) == root(v, t); }
    bool same(int u, int v) const { return root(u) == root(v); }

    int size(int v, std::size_t t) const {
        int slot = slot_[root(v, t)];
        if (slot == 0) return 1;
        if (slot < 0) return 1 + int(merged_at_[-slot - 1] <= t);
        const auto& h = sizes_[slot - 1];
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
    S weight(int v) const { return find(v).second; }
    S potential(int v, std::size_t t) const { return weight_at(v, t); }
    S potential(int v) const { return weight(v); }

    S diff(int u, int v, std::size_t t) const { return diff_impl(u, v, t); }
    S diff(int u, int v) const { return diff_impl(u, v); }
    S weight(int u, int v) const { return diff(u, v); }

    std::optional<S> try_diff(int u, int v, std::size_t t) const {
        return try_diff_impl(u, v, t);
    }
    std::optional<S> try_diff(int u, int v) const { return try_diff_impl(u, v); }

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
        auto d = try_diff(u, v);
        return !d || *d == delta;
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
