#ifndef RollbackPotentializedUnionFind_HPP
#define RollbackPotentializedUnionFind_HPP

#include "Potentialized_UnionFind.hpp"
#include <cassert>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

// 経路圧縮せず、成功した結合だけを保存する。各更新の試行は成否を問わず 1 手。
template <class Group>
class RollbackPotentializedUnionFind {
public:
    using S = typename Group::S;
    using MergeResult = PotentialMergeResult;

private:
    struct Change {
        std::size_t time;
        int child, old_size;
    };
    std::vector<int> parent_or_size_;
    std::vector<S> edge_; // p(parent)^{-1} p(child)
    std::vector<Change> history_;
    std::size_t time_ = 0;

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
        history_.push_back({time_, a, parent_or_size_[a]});
        parent_or_size_[b] += parent_or_size_[a];
        parent_or_size_[a] = b;
        return MergeResult::merged;
    }

public:
    explicit RollbackPotentializedUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        if (n < 0) throw std::length_error("RollbackPotentializedUnionFind: negative size");
        parent_or_size_.assign(n, -1);
        edge_.assign(n, Group::e());
        history_.clear();
        time_ = 0;
    }

    int root(int v) const {
        while (parent_or_size_[v] >= 0) v = parent_or_size_[v];
        return v;
    }

    std::pair<int, S> find(int v) const {
        if (parent_or_size_[v] < 0) return {v, Group::e()};
        S w = edge_[v];
        v = parent_or_size_[v];
        while (parent_or_size_[v] >= 0) {
            w = Group::op(edge_[v], w);
            v = parent_or_size_[v];
        }
        return {v, std::move(w)};
    }

    int leader(int v) const { return root(v); }
    bool same(int u, int v) const { return root(u) == root(v); }
    int size(int v) const { return -parent_or_size_[root(v)]; }
    int component_count() const { return int(parent_or_size_.size() - history_.size()); }
    S weight(int v) const { return find(v).second; }
    S potential(int v) const { return weight(v); }

    S diff(int u, int v) const {
        auto [a, wu] = find(u);
        auto [b, wv] = find(v);
        assert(a == b);
        return Group::op(Group::inv(wv), wu);
    }
    S weight(int u, int v) const { return diff(u, v); }

    std::optional<S> try_diff(int u, int v) const {
        auto [a, wu] = find(u);
        auto [b, wv] = find(v);
        if (a != b) return std::nullopt;
        return Group::op(Group::inv(wv), wu);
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

    std::size_t snapshot() const { return time_; }

    // 現在の履歴上の時刻 t に戻す。巻き戻しで破棄した分岐には戻れない。
    void rollback(std::size_t t) {
        assert(t <= time_);
        while (!history_.empty() && history_.back().time > t) {
            const auto& change = history_.back();
            int a = change.child, b = parent_or_size_[a];
            parent_or_size_[b] -= change.old_size;
            parent_or_size_[a] = change.old_size;
            // 根の edge_ は参照されず、再結合時に上書きされる。
            history_.pop_back();
        }
        time_ = t;
    }

    bool undo() {
        if (time_ == 0) return false;
        rollback(time_ - 1);
        return true;
    }
};

#endif // RollbackPotentializedUnionFind_HPP
