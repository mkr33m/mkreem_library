#ifndef SWAG_HPP
#define SWAG_HPP

#include <cassert>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

// op(x, y) は x の後ろに y を連結した積。可換性や逆元は不要。
namespace swag_detail {
template<class S, auto op, bool Left>
struct Stack {
    struct Entry { S value, product; };
    std::vector<Entry> a;

    static S extend(const S& product, const S& value) {
        if constexpr (Left) return op(value, product);
        else return op(product, value);
    }
    void push(S value) {
        S product = a.empty() ? value : extend(a.back().product, value);
        a.push_back({std::move(value), std::move(product)});
    }
    const S& product() const { return a.back().product; }

    // 反対側が空のときだけ呼ぶ。底を捨てて半分を移し、残った側の積を再構築する。
    void pop_bottom(Stack<S, op, !Left>& other) {
        const std::size_t n = a.size(), m = n / 2, k = n - m;
        if (m == 0) {
            a.pop_back();
            return;
        }
        other.a.reserve(k - 1);
        // 一括で前詰めできない型は、積を移動先に直接作ってムーブを省く。
        constexpr bool bulk = std::is_trivially_copyable_v<Entry>;
        const std::size_t dst = bulk ? k : 0;
        // 中央から両端に向かって、独立な 2 本の累積積を同時に作る。
        a[dst].product = S(a[k].value);
        for (std::size_t i = 1; i < m; ++i) {
            other.push(std::move(a[k - i].value));
            a[dst + i].product = extend(a[dst + i - 1].product, a[k + i].value);
        }
        // a[0] は削除対象。奇数個のときだけ a[1] がまだ移っていない。
        if (n % 2) other.push(std::move(a[1].value));
        if constexpr (bulk) {
            a.erase(a.begin(), a.begin() + k);
        } else {
            // 移送元の value はすべて読み終わってから上書きする。
            for (std::size_t i = 0; i < m; ++i) a[i].value = std::move(a[k + i].value);
            a.erase(a.begin() + m, a.end());
        }
    }
};
} // namespace swag_detail

// 末尾への追加・先頭の削除が償却 O(1)、全体の積が O(1)。
template<class S, auto op, auto e>
class SWAG {
    // 後ろ側は個別の累積積が不要なので、全体の積だけを別に保持する。
    struct Value { S x; };
    std::vector<Value> right_;
    S suffix_ = e();
    swag_detail::Stack<S, op, true> left_;

public:
    bool empty() const { return left_.a.empty() && right_.empty(); }
    std::size_t size() const { return left_.a.size() + right_.size(); }
    void reserve(std::size_t n) { left_.a.reserve(n); right_.reserve(n); }
    void clear() { left_.a.clear(); right_.clear(); suffix_ = e(); }
    void push(S x) {
        suffix_ = right_.empty() ? x : op(suffix_, x);
        right_.push_back({std::move(x)});
    }
    void pop() {
        assert(!empty());
        if (!left_.a.empty()) {
            left_.a.pop_back();
            return;
        }
        left_.a.reserve(right_.size() - 1);
        for (std::size_t i = right_.size(); i > 1; --i)
            left_.push(std::move(right_[i - 1].x));
        right_.clear();
    }
    void push_back(S x) { push(std::move(x)); }
    void pop_front() { pop(); }
    const S& front() const {
        assert(!empty());
        return left_.a.empty() ? right_.front().x : left_.a.back().value;
    }
    const S& back() const {
        assert(!empty());
        return right_.empty() ? left_.a.front().value : right_.back().x;
    }
    S prod() const {
        if (left_.a.empty()) return right_.empty() ? e() : suffix_;
        if (right_.empty()) return left_.product();
        return op(left_.product(), suffix_);
    }
    S all_prod() const { return prod(); }
};

// 両端への追加・削除が償却 O(1)、全体の積が O(1)。
template<class S, auto op, auto e>
class DequeAggregation {
    swag_detail::Stack<S, op, true> left_;
    swag_detail::Stack<S, op, false> right_;

public:
    bool empty() const { return left_.a.empty() && right_.a.empty(); }
    std::size_t size() const { return left_.a.size() + right_.a.size(); }
    void reserve(std::size_t n) { left_.a.reserve(n); right_.a.reserve(n); }
    void clear() { left_.a.clear(); right_.a.clear(); }
    void push_front(S x) { left_.push(std::move(x)); }
    void push_back(S x) { right_.push(std::move(x)); }
    void pop_front() {
        assert(!empty());
        if (left_.a.empty()) right_.pop_bottom(left_);
        else left_.a.pop_back();
    }
    void pop_back() {
        assert(!empty());
        if (right_.a.empty()) left_.pop_bottom(right_);
        else right_.a.pop_back();
    }
    const S& front() const {
        assert(!empty());
        return left_.a.empty() ? right_.a.front().value : left_.a.back().value;
    }
    const S& back() const {
        assert(!empty());
        return right_.a.empty() ? left_.a.front().value : right_.a.back().value;
    }
    S prod() const {
        if (left_.a.empty()) return right_.a.empty() ? e() : right_.product();
        if (right_.a.empty()) return left_.product();
        return op(left_.product(), right_.product());
    }
    S all_prod() const { return prod(); }
};

#endif // SWAG_HPP
