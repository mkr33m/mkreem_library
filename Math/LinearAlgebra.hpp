#ifndef LinearAlgebra_HPP
#define LinearAlgebra_HPP

#include <cmath>
#include <limits>
#include <optional>
#include "MatrixProduct.hpp"

template <typename T>
struct LinearSolution {
    std::vector<T> particular;
    std::vector<std::vector<T>> basis;
    bool unique() const { return basis.empty(); }
};

namespace matrix_detail {
constexpr bool prime_mod(int p) {
    if (p < 2) return false;
    for (int d = 2; d <= p / d; ++d)
        if (p % d == 0) return false;
    return true;
}

template <typename T>
constexpr long double tolerance() {
    if constexpr (std::is_floating_point_v<T>) return 64 * std::numeric_limits<T>::epsilon();
    else return 0;
}

// 係数部分は先頭 limit 列。右辺も同じ行操作で更新する。
// reduced=false は前進消去のみ。write=false は rank, det, image 用。
template <typename Ops, typename Mat>
std::vector<int> eliminate(Mat& a, int limit, bool reduced, long double eps,
                           bool write = true, typename Ops::T* det = nullptr) {
    using T = typename Ops::T;
    constexpr bool lazy = fast_mod<Ops>;
    constexpr bool real = std::is_floating_point_v<T>;
    if constexpr (is_static_mint<T>) {
        static_assert(prime_mod(T::mod()), "Elimination requires a prime modulus");
    } else if constexpr (is_dynamic_mint<T>) {
        if (!prime_mod(T::mod())) throw std::domain_error("non-prime modulus");
    }
    const int n = a.rows(), m = a.cols();
    std::vector<int> pivots;
    if (det) *det = Ops::one();
    if (n == 0 || limit == 0) return pivots;
    std::vector<long double> scale;
    if constexpr (real) {
        if (!(eps >= 0)) throw std::invalid_argument("negative tolerance");
        scale.assign(n, 0);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < limit; ++j)
                scale[i] = std::max(scale[i], std::abs((long double)a(i, j)));
    }
    std::vector<U64> data;
    std::vector<int> pending;
    auto row = [&](int i) { return data.data() + std::size_t(i) * m; };
    if constexpr (lazy) {
        data.resize(std::size_t(n) * m);
        pending.resize(n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < m; ++j) row(i)[j] = a(i, j).val();
    }
    auto get = [&](int i, int j) -> T {
        if constexpr (lazy) return T::raw(row(i)[j] % T::mod());
        else return a(i, j);
    };

    int r = 0;
    for (int j = 0; j < limit && r < n; ++j) {
        int p = -1;
        if constexpr (real) {
            // スケール付き部分ピボット選択。各行の元の最大絶対値を基準にする。
            long double best = eps;
            for (int i = r; i < n; ++i) {
                long double v = std::abs((long double)a(i, j));
                if (v <= eps * scale[i]) a(i, j) = 0;
                else if (v / scale[i] > best) best = v / scale[i], p = i;
            }
        } else {
            for (int i = r; i < n; ++i)
                if (!(get(i, j) == Ops::zero())) { p = i; break; }
        }
        if (p == -1) continue;
        if (p != r) {
            if constexpr (lazy) {
                std::swap_ranges(row(p), row(p) + m, row(r));
                std::swap(pending[p], pending[r]);
            } else {
                a.swap_rows(p, r);
                if constexpr (real) std::swap(scale[p], scale[r]);
            }
            if (det) *det = Ops::sub(Ops::zero(), *det);
        }
        T pivot = get(r, j);
        if (det) *det = Ops::mul(*det, pivot);
        // 逆元は各ピボットで一度だけ求める。
        if constexpr (lazy) {
            using Mod = LazyMod<T::mod()>;
            const U64 inv = Ops::inv(pivot).val();
            auto* src = row(r);
            src[j] = 1;
            for (int k = j + 1; k < m; ++k) src[k] = src[k] % T::mod() * inv % T::mod();
            pending[r] = 0;
            for (int i = reduced ? 0 : r + 1; i < n; ++i) {
                if (i == r) continue;
                auto* dst = row(i);
                U64 v = dst[j] % T::mod();
                dst[j] = 0;
                if (!v) continue;
                U64 x = T::mod() - v;
                for (int k = j + 1; k < m; ++k) dst[k] += x * src[k];
                if (++pending[i] == Mod::batch) {
                    for (int k = j + 1; k < m; ++k) dst[k] = Mod::reduce(dst[k]);
                    pending[i] = 0;
                }
            }
        } else {
            a(r, j) = Ops::one();
            if constexpr (real) {
                for (int k = j + 1; k < m; ++k) a(r, k) /= pivot;
            } else {
                const T inv = Ops::inv(pivot);
                for (int k = j + 1; k < m; ++k) a(r, k) = Ops::mul(inv, a(r, k));
            }
            for (int i = reduced ? 0 : r + 1; i < n; ++i) {
                if (i == r) continue;
                const T x = a(i, j);
                if (x == Ops::zero()) continue;
                a(i, j) = Ops::zero();
                for (int k = j + 1; k < m; ++k)
                    a(i, k) = Ops::sub(a(i, k), Ops::mul(x, a(r, k)));
            }
        }
        pivots.push_back(j);
        ++r;
    }
    if (det && r < limit) *det = Ops::zero();
    if constexpr (lazy) {
        if (write) {
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < m; ++j) a(i, j) = get(i, j);
        }
    }
    if constexpr (real) {
        if (m == limit + 1) {
            for (int i = r; i < n; ++i)
                if (std::abs(a(i, limit)) <= eps * scale[i]) a(i, limit) = 0;
        }
    }
    return pivots;
}

// 簡約形の自由変数を一つずつ 1 にする。GF(2) のパック版でも利用。
template <typename T, typename Mat, typename Negate>
std::vector<std::vector<T>> null_basis(const Mat& a, int m, const std::vector<int>& pivots,
                                       T zero, T one, Negate neg) {
    std::vector<std::vector<T>> basis;
    basis.reserve(m - pivots.size());
    std::size_t next = 0;
    for (int j = 0; j < m; ++j) {
        if (next < pivots.size() && j == pivots[next]) {
            ++next;
            continue;
        }
        std::vector<T> v(m, zero);
        v[j] = one;
        for (std::size_t i = 0; i < next; ++i) v[pivots[i]] = neg(a(i, j));
        basis.emplace_back(std::move(v));
    }
    return basis;
}
} // namespace matrix_detail

#endif // LinearAlgebra_HPP
