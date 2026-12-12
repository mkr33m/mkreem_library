#ifndef RollingHash_HPP
#define RollingHash_HPP

#include <string>
#include "detail/rolling_hash_core.hpp"
#include "detail/grid_transform.hpp"

template<class T, int K = 1, bool Reverse = true>
class BasicRollingHash
    : public rolling_hash_detail::RangeQueries<BasicRollingHash<T, K, Reverse>, T, K> {
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Word = rolling_hash_detail::Word;
    using Input = rolling_hash_detail::Input<T>;
    using Value = BasicHashValue<K, T>;
    using Ctx = RollingHashContext<K>;

    Ctx ctx_;
    std::vector<H> forward_{H{}}, backward_;
    // バイトは長さ 1 のハッシュから復元できる。整数列だけ比較用の原値を持つ。
    std::vector<T> symbols_;

    void extend(Input s) {
        const int n = size();
        const int m = rolling_hash_detail::length(s.size());
        if (m > INT_MAX - n) throw std::length_error("rolling hash append");
        ctx_.prepare(n + m, Reverse);
        const H b = ctx_.base();
        const auto& p = ctx_.powers();
        H f = forward_.back(), g{};
        if constexpr (Reverse) g = backward_.back();
        for (int i = 0; i < m; ++i) {
            const H x = A::template encode<T>(s[i], b);
            f = A::add(A::mul(f, b), x);
            forward_.push_back(f);
            if constexpr (Reverse) {
                g = A::add(g, A::mul(p[n + i], x));
                backward_.push_back(g);
            }
            if constexpr (!std::is_same_v<T, char>) symbols_.push_back(s[i]);
        }
    }
    Value needle(const BasicRollingHash& s) const { return s.value(); }
    Value needle(Input s) const { return value_of(s); }
    Value needle(Value v) const { return v; }

    template<class Visit>
    void scan(Value pattern, int start, Visit visit) const {
        ctx_.check(pattern.base);
        rolling_hash_detail::check_range(0, start, size());
        if (pattern.len > static_cast<Word>(size() - start)) return;
        const H factor = ctx_.powers()[pattern.len];
        const H* p = forward_.data();
        for (std::size_t i = start; i + pattern.len < forward_.size(); ++i) {
            if (A::sub(p[i + pattern.len], A::mul(p[i], factor)) == pattern.hash &&
                !visit(static_cast<int>(i))) break;
        }
    }
    static Word sum_length(Word a, Word b) {
        if (a > std::numeric_limits<Word>::max() - b) throw std::length_error("rolling hash concat");
        return a + b;
    }

public:
    static constexpr Word MOD = rolling_hash_detail::mod;
    static H mul(H a, H b) { return A::mul(a, b); }

    BasicRollingHash() : BasicRollingHash(Ctx{}) {}
    explicit BasicRollingHash(Ctx ctx) : ctx_(std::move(ctx)) {
        if constexpr (Reverse) backward_.push_back(H{});
    }
    explicit BasicRollingHash(Input s, Ctx ctx = {}) : BasicRollingHash(std::move(ctx)) {
        reserve(rolling_hash_detail::length(s.size()));
        extend(s);
    }
    const Ctx& context() const { return ctx_; }
    int size() const { return static_cast<int>(forward_.size() - 1); }
    T at(int i) const {
        assert(0 <= i && i < size());
        if constexpr (std::is_same_v<T, char>) return static_cast<char>(A::component(get(i, i + 1), 0));
        else return symbols_[i];
    }
    T operator[](int i) const { return at(i); }
    H all_hash() const { return forward_.back(); }
    H get(int l, int r) const {
        rolling_hash_detail::check_range(l, r, size());
        return A::sub(forward_[r], A::mul(forward_[l], ctx_.powers()[r - l]));
    }
    H get_reversed(int l, int r) const {
        static_assert(Reverse, "reverse queries need a bidirectional RollingHash");
        rolling_hash_detail::check_range(l, r, size());
        return A::mul(A::sub(backward_[r], backward_[l]), ctx_.inverse_powers()[l]);
    }
    int LCP(const BasicRollingHash& b, int l, int r, int s, int t) const {
        return this->lcp(b, l, r, s, t);
    }
    void reserve(int n) {
        assert(n >= 0);
        forward_.reserve(static_cast<std::size_t>(n) + 1);
        if constexpr (Reverse) backward_.reserve(static_cast<std::size_t>(n) + 1);
        if constexpr (!std::is_same_v<T, char>) symbols_.reserve(n);
        ctx_.prepare(n, Reverse);
    }
    void clear() {
        forward_.resize(1);
        if constexpr (Reverse) backward_.resize(1);
        symbols_.clear();
    }
    void append(Input s) { extend(s); }
    void push_back(T x) {
        const int n = size();
        if (n == INT_MAX) throw std::length_error("rolling hash push_back");
        ctx_.prepare(n + 1, Reverse);
        const H b = ctx_.base(), h = A::template encode<T>(x, b);
        forward_.push_back(A::add(A::mul(forward_.back(), b), h));
        if constexpr (Reverse) backward_.push_back(A::add(backward_.back(), A::mul(ctx_.powers()[n], h)));
        if constexpr (!std::is_same_v<T, char>) symbols_.push_back(x);
    }
    void pop_back() {
        assert(!this->empty());
        forward_.pop_back();
        if constexpr (Reverse) backward_.pop_back();
        if constexpr (!std::is_same_v<T, char>) symbols_.pop_back();
    }
    static H hash_of(Input s, const Ctx& ctx = {}) {
        H h{};
        const H b = ctx.base();
        for (T x : s) h = A::add(A::mul(h, b), A::template encode<T>(x, b));
        return h;
    }
    Value value_of(Input s) const { return {hash_of(s, ctx_), s.size(), ctx_.base()}; }

    H connect(H front_hash, H back_hash, int back_len) const {
        assert(back_len >= 0);
        return A::add(A::mul(front_hash, ctx_.power(back_len)), back_hash);
    }
    Value concat(Value a, Value b) const {
        ctx_.check(a.base);
        ctx_.check(b.base);
        return {A::add(A::mul(a.hash, ctx_.power(b.len)), b.hash), sum_length(a.len, b.len), a.base};
    }
    Value repeat(Value block, Word times) const {
        ctx_.check(block.base);
        if (times && block.len > std::numeric_limits<Word>::max() / times)
            throw std::length_error("rolling hash repeat");
        Value ans{H{}, block.len * times, block.base};
        H shift = ctx_.power(block.len);
        while (times) {
            if (times & 1) ans.hash = A::add(A::mul(ans.hash, shift), block.hash);
            block.hash = A::add(A::mul(block.hash, shift), block.hash);
            shift = A::mul(shift, shift);
            times >>= 1;
        }
        return ans;
    }
    Value remove_prefix(Value a, Value head) const {
        ctx_.check(a.base);
        ctx_.check(head.base);
        assert(head.len <= a.len);
        a.len -= head.len;
        a.hash = A::sub(a.hash, A::mul(head.hash, ctx_.power(a.len)));
        return a;
    }
    Value remove_suffix(Value a, Value tail) const {
        ctx_.check(a.base);
        ctx_.check(tail.base);
        assert(tail.len <= a.len);
        a.len -= tail.len;
        a.hash = A::mul(A::sub(a.hash, tail.hash), ctx_.inverse_power(tail.len));
        return a;
    }
    // 既知の同じ長さのブロックを、元列なしで置き換える。
    Value replace(Value a, Word pos, Value old_block, Value new_block) const {
        ctx_.check(a.base);
        ctx_.check(old_block.base);
        ctx_.check(new_block.base);
        assert(pos <= a.len && old_block.len <= a.len - pos && old_block.len == new_block.len);
        const H delta = A::sub(new_block.hash, old_block.hash);
        a.hash = A::add(a.hash, A::mul(delta, ctx_.power(a.len - pos - old_block.len)));
        return a;
    }
    Value replace(int l, int r, Value block) const {
        rolling_hash_detail::check_range(l, r, size());
        return concat(concat(this->value(0, l), block), this->value(r, size()));
    }
    Value rotate_hash(int l, int r, long long k) const {
        rolling_hash_detail::check_range(l, r, size());
        const int mid = l + grid_detail::wrap_index(k, r - l);
        return concat(this->value(mid, r), this->value(l, mid));
    }
    Value rotate_hash(long long k) const { return rotate_hash(0, size(), k); }

    template<class Pattern>
    int find(const Pattern& pattern, int start = 0) const {
        int result = -1;
        scan(needle(pattern), start, [&](int i) { result = i; return false; });
        return result;
    }
    template<class Pattern>
    bool contains(const Pattern& pattern) const { return find(pattern) != -1; }
    template<class Pattern>
    std::size_t count(const Pattern& pattern) const {
        std::size_t result = 0;
        scan(needle(pattern), 0, [&](int) { ++result; return true; });
        return result;
    }
    template<class Pattern>
    std::vector<int> find_all(const Pattern& pattern) const {
        std::vector<int> result;
        scan(needle(pattern), 0, [&](int i) { result.push_back(i); return true; });
        return result;
    }
};

// 旧 API の暗黙変換、反転後の添字を取る get_rev、追記を行う rebuild を維持。
class RollingHash : public BasicRollingHash<char> {
    using Base = BasicRollingHash<char>;
public:
    using Base::Base;
    RollingHash() = default;
    RollingHash(const std::string& s) : Base(s) {}
    RollingHash(const char* s) : Base(std::string_view(s)) {}

    // 旧コードでメンバ関数ポインタを扱う場合も宣言元を RollingHash に保つ。
    hash_type get(int l, int r) const { return Base::get(l, r); }
    hash_type get_rev(int l, int r) const { return Base::get_rev(l, r); }
    hash_type connect(hash_type a, hash_type b, int n) const { return Base::connect(a, b, n); }
    bool is_palindrome(int l, int r) const { return Base::is_palindrome(l, r); }
    void rebuild(const std::string& s) { append(s); }
    int LCP(const RollingHash& b, int l, int r, int s, int t) const {
        return lcp(b, l, r, s, t);
    }
};

template<int K> using MultiRollingHash = BasicRollingHash<char, K>;
using DoubleRollingHash = MultiRollingHash<2>;
using TripleRollingHash = MultiRollingHash<3>;
using ForwardRollingHash = BasicRollingHash<char, 1, false>;
template<class T, int K = 1> using SequenceRollingHash = BasicRollingHash<T, K>;

#endif // RollingHash_HPP
