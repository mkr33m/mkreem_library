#ifndef PartiallyPersistentUnionFind_HPP
#define PartiallyPersistentUnionFind_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

// 0 が初期時刻。最新版だけを更新し、重複した併合でも時刻を 1 進める。
class PartiallyPersistentUnionFind {
    struct SizeChange {
        std::size_t time;
        int size;
    };
    std::vector<int> parent_or_size_, slot_;
    std::vector<std::size_t> linked_at_, merged_at_;
    std::vector<std::vector<SizeChange>> sizes_;
    std::size_t time_ = 0;

    // 1 回目に残る根は必ず 1 + 1 = 2 頂点。時刻の番号だけを負数で保持し、
    // 同じ根が 2 回目に成長して初めて専用の履歴を作る。
    void record(int r, int size) {
        int& slot = slot_[r];
        if (slot == 0) {
            slot = -int(merged_at_.size());
        } else if (slot < 0) {
            sizes_.push_back({{merged_at_[-slot - 1], 2}, {time_, size}});
            slot = int(sizes_.size());
        } else {
            sizes_[slot - 1].push_back({time_, size});
        }
    }

public:
    explicit PartiallyPersistentUnionFind(int n = 0) { reset(n); }

    void reset(int n) {
        if (n < 0) throw std::length_error("PartiallyPersistentUnionFind: negative size");
        parent_or_size_.assign(n, -1);
        slot_.assign(n, 0);
        linked_at_.assign(n, 0);
        merged_at_.clear();
        sizes_.clear();
        time_ = 0;
    }
    void reset() { reset(vertex_count()); }
    int vertex_count() const { return int(parent_or_size_.size()); }
    std::size_t time() const { return time_; }

    int root(int v) const {
        assert(0 <= v && v < vertex_count());
        while (parent_or_size_[v] >= 0) v = parent_or_size_[v];
        return v;
    }
    int root(int v, std::size_t t) const {
        assert(0 <= v && v < vertex_count() && t <= time_);
        while (linked_at_[v] && linked_at_[v] <= t) v = parent_or_size_[v];
        return v;
    }
    int leader(int v) const { return root(v); }
    int leader(int v, std::size_t t) const { return root(v, t); }
    bool same(int u, int v) const { return root(u) == root(v); }
    bool same(int u, int v, std::size_t t) const { return root(u, t) == root(v, t); }
    int size(int v) const { return -parent_or_size_[root(v)]; }
    int size(int v, std::size_t t) const {
        int slot = slot_[root(v, t)];
        if (slot == 0) return 1;
        if (slot < 0) return 1 + int(merged_at_[-slot - 1] <= t);
        const auto& h = sizes_[slot - 1];
        if (t >= h.back().time) return h.back().size;
        // 末尾を除き、時刻 t 以下の最後の記録を探す。奇数長では中央を
        // 両側の候補に含め、比較結果によらず探索幅を切り上げ半分にする。
        const auto* p = h.data();
        std::size_t len = h.size() - 1;
        while (len > 1) {
            std::size_t half = len / 2;
            p = p[half].time <= t ? p + half : p;
            len -= half;
        }
        return p->time <= t ? p->size : 1;
    }

    int component_count() const { return vertex_count() - int(merged_at_.size()); }
    int component_count(std::size_t t) const {
        assert(t <= time_);
        auto end = std::upper_bound(merged_at_.begin(), merged_at_.end(), t);
        return vertex_count() - int(end - merged_at_.begin());
    }
    bool connected() const { return component_count() <= 1; }
    bool connected(std::size_t t) const {
        assert(t <= time_);
        return connected() && (merged_at_.empty() || merged_at_.back() <= t);
    }

    // 親への辺の時刻は根に向かって増加する。古い辺から進めば二分探索不要。
    std::optional<std::size_t> first_connected(int u, int v) const {
        assert(0 <= u && u < vertex_count() && 0 <= v && v < vertex_count());
        std::size_t t = 0;
        while (u != v) {
            auto a = linked_at_[u], b = linked_at_[v];
            if (a == 0 && b == 0) return std::nullopt;
            if (a == 0 || (b && b < a)) {
                t = b;
                v = parent_or_size_[v];
            } else {
                t = a;
                u = parent_or_size_[u];
            }
        }
        return t;
    }

    std::pair<int, int> merge_info(int u, int v) {
        if (time_ == std::numeric_limits<std::size_t>::max())
            throw std::length_error("PartiallyPersistentUnionFind: too many operations");
        int a = root(u), b = root(v);
        ++time_;
        if (a == b) return {a, -1};
        if (parent_or_size_[a] > parent_or_size_[b]) std::swap(a, b);
        merged_at_.push_back(time_);
        parent_or_size_[a] += parent_or_size_[b];
        parent_or_size_[b] = a;
        linked_at_[b] = time_;
        record(a, -parent_or_size_[a]);
        return {a, b};
    }
    int merge(int u, int v) { return merge_info(u, v).first; }
    bool unite(int u, int v) { return merge_info(u, v).second != -1; }
};

#endif // PartiallyPersistentUnionFind_HPP
