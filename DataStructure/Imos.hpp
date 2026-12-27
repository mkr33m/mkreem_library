#ifndef MKREEM_IMOS_HPP
#define MKREEM_IMOS_HPP

#include "detail/Periodic.hpp"
#include <vector>

template<class T = long long>
class Imos {
    using U = range1d_detail::Value<T>;
    int n;
    std::vector<U> diff, slope;

    static void update(std::vector<U>& d, int l, int r, U x) {
        d[l] += x;
        d[r] -= x;
    }

public:
    explicit Imos(int n = 0) : n(range1d_detail::checked_size(n)), diff(std::size_t(n) + 1) {}
    int size() const { return n; }
    void clear() {
        std::fill(diff.begin(), diff.end(), U{});
        slope.clear();
    }
    void add(int l, int r, T x) {
        assert(0 <= l && l <= r && r <= n);
        if (l != r) update(diff, l, r, U(x));
    }
    void add_clipped(long long l, long long r, T x) {
        assert(l <= r);
        add(int(std::clamp<long long>(l, 0, n)), int(std::clamp<long long>(r, 0, n)), x);
    }
    void add_periodic(long long l, long long r, T x) {
        range1d_detail::periodic(n, l, r, [&](int a, int b, unsigned long long count) {
            update(diff, a, b, U(x) * U(count));
        });
    }

    // [l,r) に first, first+step, ... を足す。傾きの記録は初回のみ確保。
    void add_arithmetic(int l, int r, T first, T step) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        if (slope.empty()) slope.resize(diff.size());
        update(diff, l, r, U(first) - U(l) * U(step));
        update(slope, l, r, U(step));
    }

    // 差分を残すので、構築後の追加や再構築も可能。
    std::vector<T> build() const {
        std::vector<T> out(n);
        U a{}, b{};
        if (slope.empty()) {
            for (int i = 0; i < n; ++i) {
                a += diff[i];
                out[i] = T(a);
            }
        } else {
            for (int i = 0; i < n; ++i) {
                a += diff[i];
                b += slope[i];
                out[i] = T(a + U(i) * b);
            }
        }
        return out;
    }
};

#endif // MKREEM_IMOS_HPP
