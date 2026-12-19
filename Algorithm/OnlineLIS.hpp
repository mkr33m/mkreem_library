#ifndef MKREEM_ONLINE_LIS_HPP
#define MKREEM_ONLINE_LIS_HPP

#include "LIS.hpp"

// 末尾への追加だけを扱う。clear() 後も確保した領域を再利用する。
template<class T, bool Strict = true, class Compare = std::less<>>
class OnlineLIS {
    Compare comp_;
    std::vector<T> tails_;
    int size_ = 0;

public:
    explicit OnlineLIS(Compare comp = {}) : comp_(std::move(comp)) {}

    void reserve(int n) { assert(n >= 0); tails_.reserve(n); }
    int length() const { return int(tails_.size()); }
    int size() const { return size_; }
    bool empty() const { return size_ == 0; }
    const std::vector<T>& tails() const { return tails_; }

    // 戻り値は今追加した値を末尾とする長さ。全体は length() で取得する。
    int push(const T& x) {
        assert(size_ < std::numeric_limits<int>::max());
        int k = lis_detail::push<Strict>(tails_, x, comp_);
        ++size_;
        return k;
    }

    template<class It>
    void append(It first, It last) {
        while (first != last) push(*first++);
    }

    void clear() {
        tails_.clear();
        size_ = 0;
    }
};

#endif // MKREEM_ONLINE_LIS_HPP
