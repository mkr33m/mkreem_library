#ifndef quotient_range_HPP
#define quotient_range_HPP

#include "math.hpp"
#include "../Others/INT128.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// 新しい列挙 API はすべて半開区間。従来の quotient_range だけは閉区間。
struct QuotientBlock {
    long long q, l, r;

    long long size() const { return r - l; }

    __int128_t sum_i() const {
        return (__int128_t(l) + r - 1) * size() / 2;
    }

    __int128_t sum_i2() const {
        // 遠く離れた短い区間でも両端の三乗を作らない。
        // sum (l+j)^2 = d*l*(r-1) + d*(d-1)*(2d-1)/6.
        using U = __uint128_t;
        const U d = size(), max_value = (U(1) << 127) - 1;
        if (!d) return 0;
        U a = d, b = d - 1, c = 2 * d - 1;
        (a % 2 == 0 ? a : b) /= 2;
        (a % 3 == 0 ? a : b % 3 == 0 ? b : c) /= 3;
        const U x = U(l) * (r - 1);
        if (x > max_value / d || a * b > (max_value - x * d) / c)
            throw std::overflow_error("QuotientBlock::sum_i2");
        return static_cast<__int128_t>(d * x + a * b * c);
    }

    __int128_t sum_mod(long long n) const;
};

// ceil(n/i) = floor((n-1)/i)+1 (n>0)。異なる丸め方の商も同時に扱える。
struct QuotientTerm {
    long long n;
    bool round_up = false;
};

inline QuotientTerm floor_term(long long n) { return {n, false}; }
inline QuotientTerm ceil_term(long long n) { return {n, true}; }

namespace quotient_view_detail {
// n <= 2^52 なら整数商は厳密、非整数商は整数境界から 1/i 以上離れ、
// binary64 の最近接丸め誤差は 1/(2i) 以下。高速近似除算では使わない。
inline constexpr bool use_double(long long n) {
#if defined(__FAST_MATH__)
    (void)n;
    return false;
#else
    return std::numeric_limits<double>::is_iec559 &&
           std::numeric_limits<double>::digits >= 53 && n <= (1LL << 52);
#endif
}

// 分母は floor(sqrt(n)) + 1 以下。倍精度を使うときは int に収まる。
inline long long divide_small(long long n, long long i) {
    if (use_double(n)) return static_cast<long long>(double(n) / static_cast<int>(i));
    return n / i;
}

inline long long end_after(long long n) {
    if (n == LLONG_MAX) throw std::overflow_error("quotient range endpoint");
    return n + 1;
}
} // namespace quotient_view_detail

class QuotientRange {
    using I = long long;
    I base, first, last;
    bool shift, backward = false;

public:
    class iterator {
        QuotientBlock cur{};
        I n = 0, root = 0, limit = 0;
        bool add = false, rev = false;

        // 小さい添字側は単点。大きい添字側では隣の商との差が必ず 1。
        void forward(I i, I q) {
            using quotient_view_detail::divide_small;
            if (i <= root) {
                cur = {divide_small(n, i) + add, i, i + 1};
            } else {
                const I right = q ? std::min(divide_small(n, q), limit - 1) + 1 : limit;
                cur = {q + add, i, right};
            }
        }

        void backward(I i, I q) {
            using quotient_view_detail::divide_small;
            if (i <= root) {
                cur = {divide_small(n, i) + add, i, i + 1};
            } else {
                cur = {q + add, std::max(limit, divide_small(n, q + 1) + 1), i + 1};
            }
        }

    public:
        using value_type = QuotientBlock;
        using difference_type = std::ptrdiff_t;
        using reference = const value_type&;
        using pointer = const value_type*;
        using iterator_category = std::input_iterator_tag;

        iterator() = default;
        explicit iterator(const QuotientRange& v)
            : n(v.base), root(math::sqrt_floor(n)), limit(v.backward ? v.first : v.last),
              add(v.shift), rev(v.backward) {
            if (v.first == v.last) return;
            const I i = rev ? v.last - 1 : v.first;
            const I q = i <= root ? 0 : n / i;
            if (rev) backward(i, q);
            else forward(i, q);
        }

        reference operator*() const { return cur; }
        pointer operator->() const { return &cur; }
        iterator& operator++() {
            if (rev) {
                if (cur.l == limit) cur = {};
                else {
                    const I i = cur.l - 1;
                    backward(i, i <= root ? 0 : cur.q - add + 1);
                }
            } else {
                if (cur.r == limit) cur = {};
                else {
                    const I i = cur.r;
                    // n/root は root+2 の場合もあるため境界で商を切り替える。
                    const I q = i == root + 1 ? root - (n - root * root < root)
                                              : cur.q - add - 1;
                    forward(i, q);
                }
            }
            return *this;
        }
        iterator operator++(int) { auto old = *this; ++*this; return old; }
        bool operator==(const iterator& other) const { return cur.l == other.cur.l; }
        bool operator!=(const iterator& other) const { return !(*this == other); }
    };

    QuotientRange(QuotientTerm term, I l, I r)
        : base(term.n), first(l), last(r), shift(term.round_up && term.n > 0) {
        assert(base >= 0 && 1 <= l && l <= r);
        base -= shift;
    }
    QuotientRange(I n, I l, I r) : QuotientRange(floor_term(n), l, r) {}
    explicit QuotientRange(I n) : QuotientRange(n, 1, quotient_view_detail::end_after(n)) {}

    iterator begin() const { return iterator(*this); }
    iterator end() const { return {}; }
    QuotientRange reversed() const {
        auto copy = *this;
        copy.backward = !backward;
        return copy;
    }
};

inline QuotientRange floor_ranges(long long n, long long l, long long r) {
    return QuotientRange(n, l, r);
}
inline QuotientRange floor_ranges(long long n) { return QuotientRange(n); }
inline QuotientRange ceil_ranges(long long n, long long l, long long r) {
    return QuotientRange(ceil_term(n), l, r);
}
inline QuotientRange ceil_ranges(long long n) {
    return ceil_ranges(n, 1, quotient_view_detail::end_after(n));
}

// K 本の列挙をマージする。境界に達した列だけを次の区間へ進める。
template<std::size_t K, bool Difference = false>
class JointQuotientRange {
    static_assert(K > 0 && (!Difference || K == 2));
    using I = long long;
    std::array<QuotientTerm, K> terms;
    I first, last;
    bool backward = false;

public:
    class iterator {
    public:
        using value_type = std::array<I, (Difference ? 1 : K) + 2>;
        using difference_type = std::ptrdiff_t;
        using reference = const value_type&;
        using pointer = const value_type*;
        using iterator_category = std::input_iterator_tag;

    private:
        static constexpr std::size_t left = Difference ? 1 : K;
        std::array<QuotientRange::iterator, K> parts{};
        value_type cur{};
        bool rev = false;

        void read() {
            I l = parts[0]->l, r = parts[0]->r;
            for (std::size_t i = 0; i < K; ++i) {
                l = std::max(l, parts[i]->l);
                r = std::min(r, parts[i]->r);
                if constexpr (!Difference) cur[i] = parts[i]->q;
            }
            if constexpr (Difference) cur[0] = parts[0]->q - parts[1]->q;
            cur[left] = l;
            cur[left + 1] = r;
        }

    public:
        iterator() = default;
        explicit iterator(const JointQuotientRange& v) : rev(v.backward) {
            for (std::size_t i = 0; i < K; ++i) {
                QuotientRange range(v.terms[i], v.first, v.last);
                parts[i] = (rev ? range.reversed() : range).begin();
            }
            read();
        }

        reference operator*() const { return cur; }
        pointer operator->() const { return &cur; }
        iterator& operator++() {
            for (auto& part : parts)
                if (rev ? part->l == cur[left] : part->r == cur[left + 1]) ++part;
            read();
            return *this;
        }
        iterator operator++(int) { auto old = *this; ++*this; return old; }
        bool operator==(const iterator& other) const { return cur[left] == other.cur[left]; }
        bool operator!=(const iterator& other) const { return !(*this == other); }
    };

    JointQuotientRange(std::array<QuotientTerm, K> src, I l, I r)
        : terms(src), first(l), last(r) {}
    iterator begin() const { return iterator(*this); }
    iterator end() const { return {}; }
    JointQuotientRange reversed() const {
        auto copy = *this;
        copy.backward = !backward;
        return copy;
    }
};

namespace quotient_view_detail {
inline QuotientTerm term(QuotientTerm x) { return x; }
inline QuotientTerm term(long long x) { return floor_term(x); }
} // namespace quotient_view_detail

template<class T, std::size_t K>
JointQuotientRange<K> joint_quotient_ranges(const std::array<T, K>& a, long long l, long long r) {
    std::array<QuotientTerm, K> terms{};
    for (std::size_t j = 0; j < K; ++j) terms[j] = quotient_view_detail::term(a[j]);
    return {terms, l, r};
}

template<class T, std::size_t K>
JointQuotientRange<K> joint_quotient_ranges(const std::array<T, K>& a) {
    long long last = 0;
    for (auto x : a) last = std::max(last, quotient_view_detail::term(x).n);
    return joint_quotient_ranges(a, 1, quotient_view_detail::end_after(last));
}

template<class A, class B>
JointQuotientRange<2> joint_quotient_ranges(A a, B b, long long l, long long r) {
    return {{quotient_view_detail::term(a), quotient_view_detail::term(b)}, l, r};
}

template<class A, class B>
JointQuotientRange<2> joint_quotient_ranges(A a, B b) {
    return joint_quotient_ranges(std::array{quotient_view_detail::term(a),
                                            quotient_view_detail::term(b)});
}

// 閉区間 [a,b] にある i の倍数の個数。両商が同時に変わると隣の個数と一致し得る。
inline JointQuotientRange<2, true> multiple_count_ranges(long long a, long long b,
                                                        long long l, long long r) {
    assert(1 <= a && a <= b);
    return {{floor_term(b), floor_term(a - 1)}, l, r};
}

inline auto multiple_count_ranges(long long a, long long b) {
    return multiple_count_ranges(a, b, 1, quotient_view_detail::end_after(b));
}

// 入力ごとに左端の値、変化点の差分、右端の打ち消しを通知する。
template<class Range, class Emit>
void for_each_quotient_event(const Range& values, long long l, long long r, Emit emit) {
    for (auto x : values) {
        long long prev = 0;
        for (auto [q, first, last] : floor_ranges(x, l, r)) {
            if (q != prev) emit(first, q - prev);
            prev = q;
        }
        if (prev) emit(r, -prev);
    }
}

template<class Range>
std::vector<std::pair<long long, __int128_t>>
quotient_events(const Range& values, long long l, long long r) {
    std::vector<std::pair<long long, __int128_t>> events;
    for_each_quotient_event(values, l, r, [&](long long i, long long delta) {
        events.emplace_back(i, delta);
    });
    std::sort(events.begin(), events.end());
    std::size_t k = 0;
    for (auto [i, delta] : events) {
        if (k && events[k - 1].first == i) events[k - 1].second += delta;
        else events[k++] = {i, delta};
        if (!events[k - 1].second) --k;
    }
    events.resize(k);
    return events;
}

template<class Range>
auto quotient_events(const Range& values) {
    long long last = 0;
    for (long long x : values) last = std::max(last, x);
    return quotient_events(values, 1, quotient_view_detail::end_after(last));
}

// 従来の API は (商, 左端, 右端) の閉区間を左端の昇順に返す。
template <class T>
void quotient_range(T n, std::vector<std::tuple<T, T, T>>& out) {
    if (n <= 0) {
        out.clear();
        return;
    }
    const T s = math::sqrt_floor(n);
    // s + floor(n/(s+1))。s*(s+1) は型の上限を超え得る。
    const T count = s + s - (n - s * s < s);
    if constexpr (sizeof(T) >= sizeof(std::size_t)) {
        if (count > static_cast<T>(out.max_size()))
            throw std::length_error("quotient_range");
    }
    out.resize(static_cast<std::size_t>(count));
    auto* front = out.data();
    auto* back = front + out.size();
    *front++ = std::make_tuple(n, T(1), T(1));
    T prev = n;
    // n/i は先頭側の商であると同時に末尾側の区間の境界でもある。
    for (std::size_t j = 1; j < static_cast<std::size_t>(s); ++j) {
        const T i = static_cast<T>(j + 1);
        const T q = n / i;
        *front++ = std::make_tuple(q, i, i);
        *--back = std::make_tuple(T(j), T(q + 1), prev);
        prev = q;
    }
    if (front != back) *front = std::make_tuple(s, T(s + 1), prev);
}

template <class T>
std::vector<std::tuple<T, T, T>> quotient_range(T n) {
    std::vector<std::tuple<T, T, T>> out;
    quotient_range(n, out);
    return out;
}

inline long long quotient_count(long long n) {
    const long long s = math::sqrt_floor(n);
    return s + s - (n - s * s < s);
}

inline bool contains_quotient(long long n, long long q) {
    // i = floor(n/q) とすると、floor(n/i) = q ⇔ n - qi < i。
    return q > 0 && q <= n && n % q < n / q;
}

class QuotientTable {
    long long n_, s_, size_;
    std::vector<long long> bounds_;

    // 1 <= i <= s_+1。n/i は商と区間の終端の双方に使える。
    long long boundary(long long i) const {
        return bounds_.empty() ? n_ / i : bounds_[i - 1];
    }

public:
    explicit QuotientTable(long long n)
        : n_(n), s_(math::sqrt_floor(n)), size_(s_ + s_ - (n - s_ * s_ < s_)) {}

    long long size() const { return size_; }

    // 添字 i の小さい側は全て幅 1。残りの幅は隣接する境界の差で求まる。
    void cache() {
        if (!bounds_.empty() || n_ == 0) return;
        bounds_.resize(s_ + 1);
        for (long long i = 1; i <= s_; ++i)
            bounds_[i - 1] = quotient_view_detail::divide_small(n_, i);
        bounds_[s_] = size_ - s_;
    }

    // 商の昇順、0-indexed。
    long long operator[](long long k) const {
        if (k < 0 || k >= size_) throw std::out_of_range("QuotientTable");
        return k < s_ ? k + 1 : boundary(size_ - k);
    }

    long long index(long long q) const {
        if (q <= 0 || q > n_) return -1;
        if (q <= s_) return q - 1;
        const long long i = n_ / q;
        return n_ % q < i ? size_ - i : -1;
    }

    bool contains(long long q) const { return index(q) >= 0; }

    long long lower_bound(long long x) const {
        if (x <= 1) return 0;
        return x <= s_ ? x - 1 : size_ - n_ / x;
    }

    long long upper_bound(long long x) const {
        return x >= n_ ? size_ : lower_bound(x + 1);
    }

    std::pair<long long, long long> interval(long long q) const {
        if (q <= 0 || q > n_) return {1, 1};
        if (q > s_) {
            const long long i = n_ / q;
            if (n_ % q >= i) return {1, 1};
            return {i, i + 1};
        }
        if (q == 1 && n_ == LLONG_MAX)
            throw std::overflow_error("quotient_interval: n+1");
        return {boundary(q + 1) + 1, boundary(q) + 1};
    }

    long long freq(long long q) const {
        if (q <= 0 || q > n_) return 0;
        if (q > s_) return contains_quotient(n_, q);
        return boundary(q) - boundary(q + 1);
    }

    // 区間は左端の昇順。対応する商は (*this)[size()-1-k]。
    long long width(long long k) const {
        if (k < 0 || k >= size_) throw std::out_of_range("QuotientTable::width");
        if (k < s_) return 1;
        const long long q = size_ - k;
        return boundary(q) - boundary(q + 1);
    }
};

inline std::vector<long long> quotient_values(long long n) {
    const QuotientTable qt(n);
    std::vector<long long> values;
    values.reserve(qt.size());
    for (long long k = 0; k < qt.size(); ++k) values.push_back(qt[k]);
    return values;
}

inline std::pair<long long, long long> quotient_interval(long long n, long long q) {
    return QuotientTable(n).interval(q);
}

inline long long kth_quotient(long long n, long long k) {
    return QuotientTable(n)[k];
}

inline long long quotient_index(long long n, long long q) {
    return QuotientTable(n).index(q);
}

template <class T>
class QuotientArray {
    QuotientTable table_;
    std::vector<T> data_;

    long long checked_index(long long q) const {
        const long long k = table_.index(q);
        if (k < 0) throw std::out_of_range("QuotientArray");
        return k;
    }

public:
    explicit QuotientArray(long long n) : table_(n), data_(table_.size()) {}
    QuotientArray(long long n, const T& init) : table_(n), data_(table_.size(), init) {}

    long long size() const { return table_.size(); }
    const QuotientTable& table() const { return table_; }
    void fill(const T& value) { std::fill(data_.begin(), data_.end(), value); }

    using reference = typename std::vector<T>::reference;
    using const_reference = typename std::vector<T>::const_reference;
    reference operator[](long long q) { return data_[checked_index(q)]; }
    const_reference operator[](long long q) const { return data_[checked_index(q)]; }
    reference at(long long q) { return (*this)[q]; }
    const_reference at(long long q) const { return (*this)[q]; }
    reference by_index(long long k) { return data_.at(k); }
    const_reference by_index(long long k) const { return data_.at(k); }
};

namespace quotient_sum_detail {
    using Wide = __int128_t;

    // 1 <= l <= r <= floor(sqrt(n)) + 1。各除算に前回の商を使わない。
    template<class U, class N, class F>
    inline Wide sum_small(N n, U l, U r, F term) {
        auto eval = [&](U i) { return term(i, static_cast<long long>(n / i)); };
        Wide ans = 0;
        for (; l + 3 < r; l += 4) {
            ans += eval(l);
            ans += eval(l + 1);
            ans += eval(l + 2);
            ans += eval(l + 3);
        }
        for (; l < r; ++l) ans += eval(l);
        return ans;
    }

    template<class F>
    inline Wide small(long long n, long long l, long long r, F term) {
        if (quotient_view_detail::use_double(n)) return sum_small<int>(double(n), l, r, term);
        if (n <= UINT32_MAX) return sum_small<std::uint32_t>(std::uint32_t(n), l, r, term);
        return sum_small<std::uint64_t>(std::uint64_t(n), l, r, term);
    }

    enum class Kind { plain, weighted, squared };

    template<Kind K>
    inline Wide full(long long n) {
        assert(n >= 0);
        const long long s = math::sqrt_floor(n);
        // ij <= n を i <= s と j <= s の和集合に分け、共通の s × s を引く。
        if constexpr (K == Kind::plain) {
            auto term = [](Wide, Wide q) { return q; };
            return 2 * small(n, 1, s + 1, term) - Wide(s) * s;
        } else if constexpr (K == Kind::weighted) {
            auto term = [](Wide i, Wide q) { return i * q + (q * (q + 1) >> 1); };
            return small(n, 1, s + 1, term) - Wide(s) * s * (s + 1) / 2;
        } else {
            // q^2 は 1,3,...,2q-1 の和。
            auto term = [](Wide i, Wide q) { return q * (q + 2 * i - 1); };
            return small(n, 1, s + 1, term) - Wide(s) * s * s;
        }
    }

    template<Kind K>
    inline Wide partial(long long n, long long l, long long r) {
        assert(n >= 0 && 1 <= l && l <= r);
        if (l == r || l > n) return 0;
        if (l == 1 && r > n) return full<K>(n);
        Wide ans = 0;
        for (auto b : floor_ranges(n, l, r)) {
            const Wide q = b.q;
            if constexpr (K == Kind::plain) ans += q * b.size();
            if constexpr (K == Kind::weighted) ans += q * b.sum_i();
            if constexpr (K == Kind::squared) ans += q * q * b.size();
        }
        return ans;
    }

    template<class T>
    inline auto widen(T x) {
        if constexpr (std::numeric_limits<T>::is_integer && sizeof(T) <= sizeof(Wide))
            return Wide(x);
        else
            return x;
    }
} // namespace quotient_sum_detail

template<class T = __int128_t>
inline T sum_quotients(long long n) {
    return T(quotient_sum_detail::full<quotient_sum_detail::Kind::plain>(n));
}

template<class T = __int128_t>
inline T sum_quotients(long long n, long long l, long long r) {
    return T(quotient_sum_detail::partial<quotient_sum_detail::Kind::plain>(n, l, r));
}

template<class T = __int128_t>
inline T sum_ceil_quotients(long long n) {
    assert(n >= 0);
    return T(n == 0 ? 0 : n + sum_quotients(n - 1));
}

template<class T = __int128_t>
inline T sum_ceil_quotients(long long n, long long l, long long r) {
    assert(n >= 0 && 1 <= l && l <= r);
    return T(n == 0 ? 0 : (r - l) + sum_quotients(n - 1, l, r));
}

template<class T = __int128_t>
inline T sum_weighted_quotients(long long n) {
    return T(quotient_sum_detail::full<quotient_sum_detail::Kind::weighted>(n));
}

template<class T = __int128_t>
inline T sum_weighted_quotients(long long n, long long l, long long r) {
    return T(quotient_sum_detail::partial<quotient_sum_detail::Kind::weighted>(n, l, r));
}

template<class T = __int128_t>
inline T sum_remainders(long long n) {
    return T(__int128_t(n) * n - sum_weighted_quotients(n));
}

template<class T = __int128_t>
inline T sum_remainders(long long n, long long l, long long r) {
    return T(__int128_t(n) * (r - l) - sum_weighted_quotients(n, l, r));
}

template<class T = __int128_t>
inline T sum_squared_quotients(long long n) {
    return T(quotient_sum_detail::full<quotient_sum_detail::Kind::squared>(n));
}

template<class T = __int128_t>
inline T sum_squared_quotients(long long n, long long l, long long r) {
    return T(quotient_sum_detail::partial<quotient_sum_detail::Kind::squared>(n, l, r));
}

// 1 <= i <= a, 1 <= j <= b, ij <= x。長方形の両側で同じ除算を共有する。
inline __int128_t count_product_leq(long long a, long long b, long long x) {
    assert(a >= 0 && b >= 0);
    if (x <= 0) return 0;
    const __int128_t area = __int128_t(a) * b;
    if (area <= x) return area;
    if (a > b) std::swap(a, b);
    const long long s = std::min(a, math::sqrt_floor(x));
    const long long u = std::min(s, x / b), v = std::min(s, x / a);
    // i <= u, j <= v では相手側の上限まで全て有効。u <= v <= s。
    auto term = [](__int128_t, __int128_t q) { return q; };
    return __int128_t(u) * b + __int128_t(v) * a - __int128_t(s) * s
         + quotient_sum_detail::small(x, u + 1, v + 1, term)
         + 2 * quotient_sum_detail::small(x, v + 1, s + 1, term);
}

inline __int128_t count_product_range(long long a, long long b, long long l, long long r) {
    assert(a >= 0 && b >= 0 && l <= r);
    if (l == r || r <= 1) return 0;
    return count_product_leq(a, b, r - 1) - (l <= 1 ? 0 : count_product_leq(a, b, l - 1));
}

inline __int128_t count_equal_quotients(long long a, long long b) {
    assert(a >= 0 && b >= 0);
    if (a == b) return a;
    if (a > b) std::swap(a, b);
    // i <= b-a では差が 1 以上、a < i <= b では小さい側だけが 0。
    if (b - a >= a) return 0;
    long long ans = 0;
    for (auto [qa, qb, l, r] : joint_quotient_ranges(a, b, b - a + 1, a + 1)) {
        if (qa == qb) ans += r - l;
    }
    return ans;
}

// range_weight(l, r) は [l, r) の重みの総和。整数は乗算前に拡張する。
template<class Weight, class F>
inline auto quotient_sum(long long n, long long l, long long r, Weight&& range_weight, F&& func) {
    using quotient_sum_detail::widen;
    using T = decltype(widen(range_weight(l, r)) * widen(func(n)));
    T ans{};
    for (auto b : floor_ranges(n, l, r)) {
        ans += widen(range_weight(b.l, b.r)) * widen(func(b.q));
    }
    return ans;
}

template<class Weight, class F>
inline auto quotient_sum(long long n, Weight&& range_weight, F&& func) {
    return quotient_sum(n, 1, quotient_view_detail::end_after(n), range_weight, func);
}

// sum_{ij <= n} f(i)g(j)。prefix_f(x), prefix_g(x) はそれぞれ 1..x の和。
template<class F, class G, class PF, class PG>
inline auto hyperbola_sum(long long n, F&& f, G&& g, PF&& prefix_f, PG&& prefix_g) {
    assert(n >= 0);
    using quotient_sum_detail::widen;
    using T = decltype(widen(f(n)) * widen(prefix_g(n)) + widen(g(n)) * widen(prefix_f(n)));
    T ans{};
    if (n == 0) return ans;
    const long long s = math::sqrt_floor(n);
    const auto gs = widen(prefix_g(s));
    for (long long i = 1; i <= s; ++i) {
        const long long q = n / i;
        ans += widen(f(i)) * (widen(prefix_g(q)) - gs) + widen(g(i)) * widen(prefix_f(q));
    }
    return ans;
}

inline __int128_t QuotientBlock::sum_mod(long long n) const {
    assert(n >= 0);
    if (l == r) return 0;
    const auto a = n / l;
    if (a == n / (r - 1)) return __int128_t(n) * size() - a * sum_i();
    return sum_remainders(n, l, r);
}

#endif // quotient_range_HPP
