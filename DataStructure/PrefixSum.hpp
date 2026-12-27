#ifndef MKREEM_PREFIX_SUM_HPP
#define MKREEM_PREFIX_SUM_HPP

#include "detail/Periodic.hpp"
#include <limits>
#include <vector>

// 通常版は累積和を1本だけ保持。重み付き版のみ添字との積を追加する。
template<class T = long long, bool Weighted = false>
class PrefixSum {
    using U = range1d_detail::Value<T>;
    std::vector<U> s, moment;

public:
    PrefixSum() : s(1), moment(Weighted ? 1 : 0) {}
    template<class V>
    explicit PrefixSum(const std::vector<V>& a) { build(a); }

    template<class V>
    void build(const std::vector<V>& a) {
        assert(a.size() <= std::size_t((std::numeric_limits<int>::max)()));
        s.resize(a.size() + 1);
        if constexpr (Weighted) moment.resize(s.size());
        U acc{}, w{};
        for (std::size_t i = 0; i < a.size(); ++i) {
            U v = U(a[i]);
            acc += v;
            s[i + 1] = acc;
            if constexpr (Weighted) {
                w += U(i) * v;
                moment[i + 1] = w;
            }
        }
    }

    int size() const { return int(s.size() - 1); }
    bool empty() const { return s.size() == 1; }
    T total() const { return T(s.back()); }
    T prefix(int r) const {
        assert(0 <= r && r <= size());
        return T(s[r]);
    }
    T sum(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        return T(s[r] - s[l]);
    }
    T sum_clipped(long long l, long long r) const {
        assert(l <= r);
        return sum(int(std::clamp<long long>(l, 0, size())), int(std::clamp<long long>(r, 0, size())));
    }
    T sum_periodic(long long l, long long r) const {
        U ans{};
        range1d_detail::periodic(size(), l, r, [&](int a, int b, unsigned long long count) {
            ans += (s[b] - s[a]) * U(count);
        });
        return T(ans);
    }

    // a[i] の係数は first + (i-l)*step。
    T weighted_sum(int l, int r, T first = T(1), T step = T(1)) const {
        static_assert(Weighted, "Use WeightedPrefixSum<T> for weighted_sum");
        assert(0 <= l && l <= r && r <= size());
        U d = s[r] - s[l];
        return T(U(first) * d + U(step) * (moment[r] - moment[l] - U(l) * d));
    }

    // 非負列で prefix(i+1) >= x となる最小添字。なければ size()。
    int prefix_lower_bound(T x) const {
        auto begin = s.begin() + 1;
        return int(std::lower_bound(begin, s.end(), x,
            [](const U& a, const T& b) { return T(a) < b; }) - begin);
    }
};
template<class T> PrefixSum(const std::vector<T>&) -> PrefixSum<T>;
PrefixSum(const std::vector<bool>&) -> PrefixSum<int>;
template<class T = long long> using WeightedPrefixSum = PrefixSum<T, true>;

template<class T = long long>
class PrefixXor {
    std::vector<T> s;

public:
    PrefixXor() : s(1) {}
    explicit PrefixXor(const std::vector<T>& a) : s(a.size() + 1) {
        assert(a.size() <= std::size_t((std::numeric_limits<int>::max)()));
        for (std::size_t i = 0; i < a.size(); ++i) s[i + 1] = s[i] ^ a[i];
    }
    int size() const { return int(s.size() - 1); }
    T prod(int l, int r) const {
        assert(0 <= l && l <= r && r <= size());
        return s[r] ^ s[l];
    }
};

#endif // MKREEM_PREFIX_SUM_HPP
