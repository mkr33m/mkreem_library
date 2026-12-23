#ifndef RollbackMo_HPP
#define RollbackMo_HPP

#include "Mo.hpp"

enum class RollbackMode { Add, Delete };

// Add は空集合、Delete は全体集合から始める。同じ右端の回答をまとめて一時変更を戻す。
template<class Change, class Save, class Rollback>
class RollbackMo {
    struct Query { int l, r; };
    int n_, width_ = 0;
    Change change_;
    Save save_;
    Rollback rollback_;
    RollbackMode mode_;
    std::vector<Query> queries_;

    template<bool Batch, bool Reverse>
    void change_range(int l, int r) {
        if (l >= r) return;
        if constexpr (Batch) change_(l, r);
        else mo_detail::apply<8, Reverse>(change_, l, r);
    }

    // 右端が等しいなら、左側の一時変更を積み増せる順に並べる。
    template<bool Add>
    std::vector<int> order(int first, int width) const {
        using mo_detail::U64;
        const int depth = mo_detail::bits(n_);
        const int extra = std::min(depth, mo_detail::bits(width - 1));
        const unsigned mask = (1u << extra) - 1;
        auto key = [&](Query q) {
            const int b = (q.l - first) / width;
            const int y = Add ? q.r : n_ - q.r;
            const unsigned offset = q.l - first - b * width;
            return (((U64(b) << depth) | unsigned(y)) << extra) | (Add ? mask - offset : offset);
        };
        std::vector<int> ids(size());
        mo_detail::sort_ids(ids, depth, [&](int i) { return key(queries_[i]); });
        return ids;
    }

    template<bool Batch, bool Add, class Out>
    void run(Out& output) {
        if (empty()) return;
        int first = n_, last = 0, max_length = 0;
        for (auto q : queries_) {
            first = std::min(first, q.l);
            last = std::max(last, q.l);
            max_length = std::max(max_length, Add ? q.r - q.l : n_ - q.r);
        }
        // 左端の分布が狭い場合や短い区間に適応する。通常の幅を上限とする。
        const double area = std::min(double(n_) * n_, 2.0 * (last - first) * max_length);
        const int width = width_ ? width_ : std::max(1, int(std::sqrt(area / size())));
        const auto ids = order<Add>(first, width);
        int i = 0, left = 0;
        auto current = [&] { return queries_[ids[i]]; };
        auto process = [&] {
            while (i < size()) {
                const int block = (current().l - first) / width;
                const int begin = first + block * width;
                const int end = begin + std::min(width - 1, n_ - begin);
                if constexpr (!Add) {
                    // 以前のブロックで削除した左側を使い回す。
                    change_range<Batch, false>(left, begin);
                    left = begin;
                }
                auto initial = save_();
                int right = Add ? end : n_;
                do {
                    const int r = current().r;
                    if constexpr (Add) {
                        if (right < r) {
                            change_range<Batch, false>(right, r);
                            right = r;
                        }
                    } else {
                        change_range<Batch, true>(r, right);
                        right = r;
                    }
                    auto snapshot = save_();
                    int x = Add ? std::min(end, r) : begin;
                    do {
                        int l = current().l;
                        if constexpr (Add) change_range<Batch, true>(l, x);
                        else change_range<Batch, false>(x, l);
                        x = l;
                        output(ids[i++]);
                    } while (i < size() && current().l <= end && current().r == r);
                    rollback_(std::move(snapshot));
                } while (i < size() && current().l <= end);
                rollback_(std::move(initial));
            }
        };
        if constexpr (Add) process();
        else {
            auto full = save_();
            process();
            rollback_(std::move(full));
        }
    }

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
        queries_.push_back({l, r});
    }

    template<class Out>
    void solve(Out&& output) {
        if (mode_ == RollbackMode::Add) run<false, true>(output);
        else run<false, false>(output);
    }

    template<class Out>
    void solve_batch(Out&& output) {
        if (mode_ == RollbackMode::Add) run<true, true>(output);
        else run<true, false>(output);
    }

    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }
};

#endif // RollbackMo_HPP
