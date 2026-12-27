#ifndef LinearRecurrence_HPP
#define LinearRecurrence_HPP

#include "detail/recurrence.hpp"

// a[n] = c[0] a[n-1] + ... + c[d-1] a[n-d] (n >= d)。初期値は a[0..d)。
template<class T>
T linear_recurrence(const std::vector<T>& initial, const std::vector<T>& coef, std::uint64_t n) {
    if (initial.size() != coef.size()) throw std::invalid_argument("linear recurrence size mismatch");
    return recurrence_detail::nth(initial, coef, n);
}

// 与えられた有限列を生成できる最小次数の係数を返す。この操作のみ体を要求する。
template<class T>
std::vector<T> berlekamp_massey(const std::vector<T>& a) {
    using std::size_t;
    std::vector<T> q{T(1)}, prev{T(1)}, old;
    std::vector<T> rev(a.rbegin(), a.rend());
    T inv(1);
    size_t shift = 1;
    for (size_t i = 0; i < a.size(); ++i, ++shift) {
        const T error = recurrence_detail::dot(q.data(), rev.data() + (a.size() - 1 - i), q.size());
        if (error == T(0)) continue;
        const bool grow = q.size() - 1 <= i / 2;
        if (grow) {
            old = q;
            q.resize(i + 3 - old.size(), T(0));
        }
        const T scale = error * inv;
        for (size_t j = 0; j < prev.size(); ++j) q[j + shift] = q[j + shift] - scale * prev[j];
        if (grow) {
            prev.swap(old);
            inv = T(1) / error;
            shift = 0;
        }
    }
    q.erase(q.begin());
    for (T& v : q) v = T(0) - v;
    return q;
}

template<class T>
class LinearRecurrence {
    using Poly = std::vector<T>;
    using U64 = std::uint64_t;
    Poly a, c;

public:
    LinearRecurrence(Poly initial, Poly coef) : a(std::move(initial)), c(std::move(coef)) {
        if (a.size() != c.size()) throw std::invalid_argument("linear recurrence size mismatch");
    }

    static LinearRecurrence from_sequence(const Poly& sequence) {
        auto coef = berlekamp_massey(sequence);
        Poly init(sequence.begin(), sequence.begin() + coef.size());
        return LinearRecurrence(std::move(init), std::move(coef));
    }

    std::size_t order() const { return c.size(); }
    T nth(U64 n) const { return recurrence_detail::nth(a, c, n); }
    T operator[](U64 n) const { return nth(n); }

    // 同じ係数で初期値だけを変える場合に使い回せる、初期値に対する重み。
    Poly coefficients(U64 n) const { return recurrence_detail::weights(c, n); }

    // S[r] = a[0] + ... + a[r-1] の特性多項式は元のものの (x-1) 倍。
    T prefix_sum(U64 r) const {
        const std::size_t d = order();
        if (r == 0 || d == 0) return T(0);
        if (r <= d) {
            T s(0);
            for (std::size_t i = 0; i < r; ++i) s = s + a[i];
            return s;
        }
        Poly s(d + 1, T(0)), b(d + 1, T(0));
        b[0] = T(1);
        for (std::size_t i = 0; i < d; ++i) {
            s[i + 1] = s[i] + a[i];
            b[i] = b[i] + c[i];
            b[i + 1] = T(0) - c[i];
        }
        return recurrence_detail::nth(s, b, r);
    }

    T sum(U64 l, U64 r) const {
        if (l > r) throw std::invalid_argument("reversed recurrence interval");
        if (l == r) return T(0);
        if (r - l == 1) return nth(l);
        return prefix_sum(r) - prefix_sum(l);
    }

    // a[k] から count 項。x^k の剰余をずらして使い、添字 k+count を計算しない。
    Poly terms(U64 k, std::size_t count) const {
        const std::size_t d = order();
        if (!count || !d) return Poly(count, T(0));
        if (count == 1) return {nth(k)};
        if (k < d && count <= d - k) return Poly(a.begin() + k, a.begin() + k + count);
        if (count > a.max_size() - (d - 1)) throw std::length_error("too many terms");
        if (k < d) {
            auto out = recurrence_detail::expand(a, c, std::size_t(k) + count);
            out.erase(out.begin(), out.begin() + k);
            return out;
        }
        auto w = coefficients(k);
        if constexpr (recurrence_detail::mint<T>) {
            if (d > 96 && count > 96 && d + count <= (1u << 23)) {
                const auto base = recurrence_detail::expand(a, c, d + count - 1);
                std::reverse(w.begin(), w.end());
                const auto v = recurrence_detail::mul(base, w);
                return Poly(v.begin() + (d - 1), v.begin() + (d - 1 + count));
            }
        }
        Poly out;
        out.reserve(count);
        for (std::size_t i = 0; i < std::min(count, d); ++i) {
            out.push_back(recurrence_detail::dot(a.data(), w.data(), d));
            if (i + 1 < count && i + 1 < d) recurrence_detail::step(w, c);
        }
        if (count > d) {
            const Poly rev(c.rbegin(), c.rend());
            for (std::size_t i = d; i < count; ++i)
                out.push_back(recurrence_detail::dot(out.data() + (i - d), rev.data(), d));
        }
        return out;
    }
};

#endif // LinearRecurrence_HPP
