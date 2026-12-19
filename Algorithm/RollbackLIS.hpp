#ifndef MKREEM_ROLLBACK_LIS_HPP
#define MKREEM_ROLLBACK_LIS_HPP

#include "LIS.hpp"
#include <optional>

template<class T, bool Strict = true, class Compare = std::less<>>
class RollbackLIS {
    struct Change {
        int pos;
        std::optional<T> old;
    };
    Compare comp_;
    std::vector<T> tails_;
    std::vector<Change> history_;

public:
    explicit RollbackLIS(Compare comp = {}) : comp_(std::move(comp)) {}

    void reserve(int n) {
        assert(n >= 0);
        tails_.reserve(n);
        history_.reserve(n);
    }
    int length() const { return int(tails_.size()); }
    int size() const { return int(history_.size()); }
    bool empty() const { return history_.empty(); }
    const std::vector<T>& tails() const { return tails_; }

    // 追加した値を末尾とする長さを返す。変更された 1 箇所だけを記録する。
    int push(const T& x) {
        assert(size() < std::numeric_limits<int>::max());
        int p = lis_detail::position<Strict>(tails_, x, comp_);
        if (p == length()) {
            history_.push_back({p, std::nullopt});
            tails_.push_back(x);
        } else {
            history_.push_back({p, T(tails_[p])});
            tails_[p] = x;
        }
        return p + 1;
    }

    void pop() {
        assert(!empty());
        auto& h = history_.back();
        if (h.old) tails_[h.pos] = std::move(*h.old);
        else tails_.pop_back();
        history_.pop_back();
    }

    // 同じ履歴の祖先にだけ戻せる。pop() の後で別の枝を復元する機能はない。
    int snapshot() const { return size(); }
    void rollback(int mark) {
        assert(0 <= mark && mark <= size());
        while (size() > mark) pop();
    }
    void clear() {
        tails_.clear();
        history_.clear();
    }
};

#endif // MKREEM_ROLLBACK_LIS_HPP
