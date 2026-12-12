#ifndef DequeRollingHash_HPP
#define DequeRollingHash_HPP

#include <deque>
#include "detail/rolling_hash_core.hpp"

template<class T = char, int K = 1>
class BasicDequeRollingHash {
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Ctx = RollingHashContext<K>;
    Ctx ctx_;
    std::deque<T> data_;
    // 両端の更新には B^n だけで十分。
    H forward_{}, backward_{}, power_ = A::fill(1);

    void push(T x, H& f, H& g) {
        const H h = A::template encode<T>(x, ctx_.base());
        f = A::add(A::mul(f, ctx_.base()), h);
        g = A::add(g, A::mul(h, power_));
        power_ = A::mul(power_, ctx_.base());
    }
    void pop(T x, H& f, H& g) {
        const H h = A::template encode<T>(x, ctx_.base());
        power_ = A::mul(power_, ctx_.inverse_base());
        f = A::mul(A::sub(f, h), ctx_.inverse_base());
        g = A::sub(g, A::mul(h, power_));
    }

public:
    using hash_type = H;
    using Context = Ctx;
    using HashValue = BasicHashValue<K, T>;

    explicit BasicDequeRollingHash(Ctx ctx = {}) : ctx_(std::move(ctx)) {}
    explicit BasicDequeRollingHash(rolling_hash_detail::Input<T> s, Ctx ctx = {})
        : BasicDequeRollingHash(std::move(ctx)) {
        for (T x : s) push_back(x);
    }
    const Ctx& context() const { return ctx_; }
    H base() const { return ctx_.base(); }
    bool empty() const { return data_.empty(); }
    int size() const { return static_cast<int>(data_.size()); }
    T front() const { assert(!empty()); return data_.front(); }
    T back() const { assert(!empty()); return data_.back(); }
    H all_hash() const { return forward_; }
    H reversed_hash() const { return backward_; }
    HashValue value() const { return {forward_, data_.size(), base()}; }
    bool is_palindrome() const { return forward_ == backward_; }
    void push_back(T x) {
        if (size() == INT_MAX) throw std::length_error("rolling hash deque");
        data_.push_back(x);
        push(x, forward_, backward_);
    }
    void push_front(T x) {
        if (size() == INT_MAX) throw std::length_error("rolling hash deque");
        data_.push_front(x);
        push(x, backward_, forward_);
    }
    void pop_back() {
        pop(back(), forward_, backward_);
        data_.pop_back();
    }
    void pop_front() {
        pop(front(), backward_, forward_);
        data_.pop_front();
    }
    void clear() {
        data_.clear();
        forward_ = backward_ = H{};
        power_ = A::fill(1);
    }
};

using DequeRollingHash = BasicDequeRollingHash<>;
using DoubleDequeRollingHash = BasicDequeRollingHash<char, 2>;

#endif // DequeRollingHash_HPP
