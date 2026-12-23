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

// 各行の更新をまとめ、末尾の読み書きと 2^63 未満への折り返しを共有する。
// 正規化済みの行と係数はともに [0, P) なので、batch 個まで加算できる。
template <int P>
struct ModUpdates {
    using Mod = LazyMod<P>;
    static constexpr int block = std::min(8, Mod::batch);
    int count = 0;
    U64 x[block];
    const U64* src[block];

    void push(U64 v, const U64* row) {
        if (v) {
            x[count] = v;
            src[count++] = row;
        }
    }

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    template <bool Full>
    __attribute__((target("avx2")))
    int apply_avx2(U64* dst, int len) const {
        const auto fold = _mm256_set1_epi64x(Mod::fold);
        int j = 0;
        for (; j <= len - 8; j += 8) {
            auto a = _mm256_loadu_si256((const __m256i*)(dst + j));
            auto b = _mm256_loadu_si256((const __m256i*)(dst + j + 4));
            #pragma GCC unroll 8
            for (int t = 0; t < (Full ? block : count); ++t) {
                const auto v = _mm256_set1_epi64x(x[t]);
                const auto* p = src[t] + j;
                a = _mm256_add_epi64(a, _mm256_mul_epu32(v, _mm256_loadu_si256((const __m256i*)p)));
                b = _mm256_add_epi64(b, _mm256_mul_epu32(v, _mm256_loadu_si256((const __m256i*)(p + 4))));
            }
            auto ma = _mm256_cmpgt_epi64(_mm256_setzero_si256(), a);
            auto mb = _mm256_cmpgt_epi64(_mm256_setzero_si256(), b);
            _mm256_storeu_si256((__m256i*)(dst + j), _mm256_sub_epi64(a, _mm256_and_si256(ma, fold)));
            _mm256_storeu_si256((__m256i*)(dst + j + 4), _mm256_sub_epi64(b, _mm256_and_si256(mb, fold)));
        }
        return j;
    }
#endif

    void apply(U64* dst, int len) {
        if (!count) return;
        int start = 0;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (len >= 16 && __builtin_cpu_supports("avx2"))
            start = count == block ? apply_avx2<true>(dst, len) : apply_avx2<false>(dst, len);
#endif
        for (int t = 0; t < count; ++t)
            for (int j = start; j < len; ++j) dst[j] += x[t] * src[t][j];
        for (int j = start; j < len; ++j) dst[j] = Mod::reduce(dst[j]);
        count = 0;
    }
};

template <typename T, typename Mat>
std::vector<int> mod_eliminate(Mat& a, int limit, bool reduced, bool write, T* det) {
    constexpr int P = T::mod();
    ModUpdates<P> updates;
    const int n = a.rows(), m = a.cols();
    std::vector<U64> data(std::size_t(n) * m);
    std::vector<U64*> row(n);
    for (int i = 0; i < n; ++i) {
        row[i] = data.data() + std::size_t(i) * m;
        for (int j = 0; j < m; ++j) row[i][j] = a(i, j).val();
    }
    std::vector<int> pivots;
    int r = 0;
    for (int first = 0; first < limit && r < n;) {
        const int end = first + std::min(updates.block, limit - first);
        const int base = r;
        int active = end;
        // パネル内だけ直ちに消去し、消去係数をピボット列の下三角部分に記録する。
        // パネル外はその行がピボットになる直前、またはパネル終了時に更新する。
        auto flush = [&](U64* dst) {
            for (int t = base; t < r; ++t) {
                updates.push(dst[pivots[t]], row[t] + end);
                dst[pivots[t]] = 0;
            }
            updates.apply(dst + end, active - end);
        };
        for (int j = first; j < end && r < n; ++j) {
            int p = r;
            while (p < n && row[p][j] % P == 0) ++p;
            if (p == n) continue;
            if (p != r) {
                std::swap(row[p], row[r]);
                if (det) *det = -*det;
            }
            U64* src = row[r];
            flush(src);
            const T pivot = T::raw(src[j] % P);
            if (det) *det *= pivot;
            const U64 inv = pivot.inv().val();
            src[j] = 1;
            // [A | I] など、ピボット行の末尾に続く零を更新範囲から外す。
            int last = m;
            while (last > active && !src[last - 1]) --last;
            active = last;
            for (int k = j + 1; k < active; ++k) src[k] = src[k] % P * inv % P;
            for (int i = r + 1; i < n; ++i) {
                U64* dst = row[i];
                U64 v = dst[j] % P;
                dst[j] = v ? P - v : 0;
                if (v)
                    for (int k = j + 1; k < end; ++k) dst[k] += dst[j] * src[k];
            }
            pivots.push_back(j);
            ++r;
        }
        if (r != base)
            for (int i = r; i < n; ++i) flush(row[i]);
        first = end;
    }
    if (det && r < limit) *det = 0;
    if (!write) return pivots;

    const int first_write = reduced ? r : 0;
    for (int i = first_write; i < n; ++i)
        for (int j = 0; j < m; ++j) a(i, j) = T::raw(row[i][j] % P);
    if (!first_write) return pivots;

    // 後退代入では自由変数の列と右辺だけをまとめて処理する。
    // 処理済みの行の先頭を再利用し、ピボット列は最後に単位行列として書き込む。
    std::vector<int> cols;
    for (int j = 0, k = 0; j < m; ++j) {
        if (k < r && pivots[k] == j) ++k;
        else cols.push_back(j);
    }
    const int len = m - r;
    std::vector<U64> tmp(len);
    for (int i = r - 1; i >= 0; --i) {
        if (len) {
            for (int j = 0; j < len; ++j) tmp[j] = cols[j] < pivots[i] ? 0 : row[i][cols[j]];
            for (int t = i + 1; t < r; ++t) {
                const U64 v = row[i][pivots[t]];
                if (v) updates.push(P - v, row[t]);
                if (updates.count == updates.block) updates.apply(tmp.data(), len);
            }
            updates.apply(tmp.data(), len);
            for (int j = 0; j < len; ++j) {
                row[i][j] = tmp[j] % P;
                a(i, cols[j]) = T::raw(row[i][j]);
            }
        }
        for (int t = 0; t < r; ++t) a(i, pivots[t]) = T::raw(i == t);
    }
    return pivots;
}

// 係数部分は先頭 limit 列。右辺も同じ行操作で更新する。
// reduced=false は前進消去のみ。write=false は rank, det, image 用。
template <typename Ops, typename Mat>
std::vector<int> eliminate(Mat& a, int limit, bool reduced, long double eps,
                           bool write = true, typename Ops::T* det = nullptr) {
    using T = typename Ops::T;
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
    if constexpr (fast_mod<Ops>) return mod_eliminate<T>(a, limit, reduced, write, det);
    std::vector<long double> scale;
    if constexpr (real) {
        if (!(eps >= 0)) throw std::invalid_argument("negative tolerance");
        scale.assign(n, 0);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < limit; ++j)
                scale[i] = std::max(scale[i], std::abs((long double)a(i, j)));
    }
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
                if (!(a(i, j) == Ops::zero())) { p = i; break; }
        }
        if (p == -1) continue;
        if (p != r) {
            a.swap_rows(p, r);
            if constexpr (real) std::swap(scale[p], scale[r]);
            if (det) *det = Ops::sub(Ops::zero(), *det);
        }
        T pivot = a(r, j);
        if (det) *det = Ops::mul(*det, pivot);
        // 逆元は各ピボットで一度だけ求める。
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
        pivots.push_back(j);
        ++r;
    }
    if (det && r < limit) *det = Ops::zero();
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
