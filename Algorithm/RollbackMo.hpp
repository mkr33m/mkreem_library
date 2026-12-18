#ifndef RollbackMo_HPP
#define RollbackMo_HPP

#include "Mo.hpp"

enum class RollbackMode { Add, Delete };

// Add は空集合、Delete は全体集合から始める。各ブロックと各回答後に状態を戻す。
template<class Change, class Save, class Rollback>
class RollbackMo {
    struct Query { int l, r, id; };
    int n_, width_ = 0;
    Change change_;
    Save save_;
    Rollback rollback_;
    RollbackMode mode_;
    std::vector<Query> queries_;

public:
    RollbackMo(int n, Change change, Save save, Rollback rollback,
               RollbackMode mode = RollbackMode::Add)
        : n_(n), change_(std::move(change)), save_(std::move(save)),
          rollback_(std::move(rollback)), mode_(mode) { assert(n >= 0); }

    void reserve(int q) { assert(q >= 0); queries_.reserve(q); }
    void clear() { queries_.clear(); }
    int size() const { return int(queries_.size()); }
    bool empty() const { return queries_.empty(); }
    void set_block_size(int b) { assert(b >= 0); width_ = b; }

    void add_query(int l, int r) {
        assert(0 <= l && l <= r && r <= n_ && size() < std::numeric_limits<int>::max());
        queries_.push_back({l, r, size()});
    }

    template<class Out>
    void solve(Out&& output) {
        if (empty()) return;
        const int width = width_ ? width_ : std::max(1, int(n_ / std::sqrt(size())));
        const bool add = mode_ == RollbackMode::Add;
        std::vector<mo_detail::Entry> keys;
        keys.reserve(size());
        for (auto q : queries_) {
            auto block = mo_detail::U64(q.l / width);
            keys.push_back({(block << 32) | unsigned(add ? q.r : n_ - q.r), q.id});
        }
        mo_detail::sort_keys(keys);

        int i = 0;
        while (i < size()) {
            const int block = int(keys[i].key >> 32);
            const int begin = block * width;
            const int end = begin + std::min(width, n_ - begin);
            auto initial = save_();
            int right = add ? end : n_;
            if (!add) {
                for (int j = 0; j < begin; ++j) change_(j);
            }
            while (i < size() && int(keys[i].key >> 32) == block) {
                auto q = queries_[keys[i++].id];
                // Add のブロック内クエリは、右側の常設部分が空の間に処理する。
                if (add) {
                    while (right < q.r) change_(right++);
                } else {
                    while (right > q.r) change_(--right);
                }
                auto snapshot = save_();
                if (add) {
                    for (int j = std::min(end, q.r); j > q.l;) change_(--j);
                } else {
                    for (int j = begin; j < q.l; ++j) change_(j);
                }
                output(q.id);
                rollback_(std::move(snapshot));
            }
            rollback_(std::move(initial));
        }
    }

    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }
};

#endif // RollbackMo_HPP
