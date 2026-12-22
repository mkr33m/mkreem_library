#ifndef RollbackUnionFind_HPP
#define RollbackUnionFind_HPP

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

// 経路圧縮はせず、成功した併合だけを記録する。重複も undo の 1 手に数える。
class RollbackUnionFind {
    struct Change {
        std::size_t time;
        int child, old_size;
    };
    std::vector<int> parent_or_size_;
    std::vector<Change> history_;
    std::size_t time_ = 0;

public:
    explicit RollbackUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        if (n < 0) throw std::length_error("RollbackUnionFind: negative size");
        parent_or_size_.assign(n, -1);
        history_.clear();
        time_ = 0;
    }
    void reset() { reset(vertex_count()); }
    int vertex_count() const { return int(parent_or_size_.size()); }
    int component_count() const { return vertex_count() - int(history_.size()); }
    bool connected() const { return component_count() <= 1; }

    int root(int v) const {
        assert(0 <= v && v < vertex_count());
        while (parent_or_size_[v] >= 0) v = parent_or_size_[v];
        return v;
    }
    int leader(int v) const { return root(v); }
    bool same(int u, int v) const { return root(u) == root(v); }
    int size(int v) const { return -parent_or_size_[root(v)]; }

    std::pair<int, int> merge_info(int u, int v) {
        if (time_ == std::numeric_limits<std::size_t>::max())
            throw std::length_error("RollbackUnionFind: too many operations");
        int a = root(u), b = root(v);
        if (a == b) {
            ++time_;
            return {a, -1};
        }
        if (parent_or_size_[a] > parent_or_size_[b]) std::swap(a, b);
        history_.push_back({time_ + 1, b, parent_or_size_[b]});
        ++time_;
        parent_or_size_[a] += parent_or_size_[b];
        parent_or_size_[b] = a;
        return {a, b};
    }
    int merge(int u, int v) { return merge_info(u, v).first; }
    bool unite(int u, int v) { return merge_info(u, v).second != -1; }

    std::size_t snapshot() const { return time_; }

    // 現在の履歴に残っている時点に限る。捨てた分岐は復元しない。
    void rollback(std::size_t t) {
        assert(t <= time_);
        while (!history_.empty() && history_.back().time > t) {
            const auto& change = history_.back();
            int parent = parent_or_size_[change.child];
            parent_or_size_[parent] -= change.old_size;
            parent_or_size_[change.child] = change.old_size;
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

#endif // RollbackUnionFind_HPP
