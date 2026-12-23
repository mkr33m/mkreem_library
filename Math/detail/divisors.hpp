#ifndef mkreem_detail_divisors_HPP
#define mkreem_detail_divisors_HPP

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace divisors_detail {

// M の約数列 work とその scale 倍をマージする。両列は交わらない。
// work[i] * work[n-1-i] == M なので、両端の組を除算なしで同時に書ける。
template<class T>
void double_block(T* a, const T* work, std::size_t n, T scale) {
    std::size_t i = 0;
    // 前半 n 個を等分し、マージの開始位置を二分探索で求める。
    // 各区間は独立しているので、同じループで並行して進める。
    if (n >= 128) {
        // 先頭 k 個に含まれる元の列の要素数を返す。
        auto split = [&](std::size_t k) {
            std::size_t lo = k / 2, hi = k;
            while (lo < hi) {
                const std::size_t mid = (lo + hi) / 2;
                if (work[mid] < work[k - 1 - mid] * scale) lo = mid + 1;
                else hi = mid;
            }
            return lo;
        };
        auto merge_one = [&](std::size_t k, std::size_t& i, std::size_t& j) {
            const T x = work[i], y = work[j] * scale;
            a[k] = std::min(x, y);
            a[2 * n - 1 - k] = std::max(T(work[n - 1 - i] * scale), work[n - 1 - j]);
            i += x < y;
            j += x > y;
        };
        if (n < 2048) {
            const std::size_t half = n / 2;
            std::size_t j = 0, u = split(half), v = half - u;
            for (std::size_t k = 0; k < half; ++k) {
                merge_one(k, i, j);
                merge_one(half + k, u, v);
            }
            if (n % 2) merge_one(n - 1, u, v);
            return;
        }
        constexpr int parts = 4;
        const std::size_t width = n / parts;
        std::size_t left[parts]{}, right[parts]{};
        for (int j = 1; j < parts; ++j) {
            left[j] = split(width * j);
            right[j] = width * j - left[j];
        }
        for (std::size_t k = 0; k < width; ++k) {
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 4
#endif
            for (int j = 0; j < parts; ++j) merge_one(k + width * j, left[j], right[j]);
        }
        // 4 等分の余りは最後の区間の続きとして処理する。
        for (std::size_t k = width * parts; k < n; ++k)
            merge_one(k, left[parts - 1], right[parts - 1]);
        return;
    }
    T* right = a + 2 * n;
    for (std::size_t j = 0; a != right; ++j) {
        const T x = work[j] * scale;
        while (work[i] < x) {
            *a++ = work[i];
            *--right = work[n - 1 - i] * scale;
            ++i;
            if (a == right) return;
        }
        *a++ = x;
        *--right = work[n - 1 - j];
    }
}

// work の先頭 width 個の p^0,...,p^(m-1) 倍を a にマージする (m >= 2)。
// 返り値は p^(m-1)。work は作業領域として再利用する。
template<class T>
T expand_powers(T* a, T* work, std::size_t width, T p, int m) {
    if (m == 2) {
        double_block(a, work, width, p);
        return p;
    }
    if (m % 2 == 0) {
        // 展開後の width * (m / 2) 個のコピーを避け、元の width 個だけを移す。
        std::copy_n(work, width, a);
        const T prev = expand_powers(work, a, width, p, m / 2);
        const T scale = prev * p;
        double_block(a, work, width * (m / 2), scale);
        return scale * prev;
    }
    // 奇数個なら元の列の p^(m-1) 倍を末尾から挿入する。
    // m == 3 では double_block が work を変更しないので退避不要。
    std::size_t i = width * (m - 1);
    if (m != 3) std::copy_n(work, width, a + i);
    const T scale = expand_powers(a, work, width, p, m - 1) * p;
    if (m != 3) std::copy_n(a + i, width, work);
    for (std::size_t j = width; j; --j) {
        const T x = work[j - 1] * scale;
        // a[0] == 1 < x なので i は 0 にならない。
        while (a[i - 1] > x) {
            a[i + j - 1] = a[i - 1];
            --i;
        }
        a[i + j - 1] = x;
    }
    return scale;
}

// 素数の昇順に並んだ (素数, 正の指数) のランダムアクセス範囲を受け取る。
// res は上書きし、確保済みの容量を再利用する。
template<class T, class It>
void sorted_divisors_into(It first, It last, std::vector<T>& res) {
    std::size_t count = 1;
    for (auto it = first; it != last; ++it) {
        const auto [p, e] = *it;
        count *= e + 1;
    }
    if (count == 1) { res.assign(1, T(1)); return; }
    const auto [prime0, e0] = *first;
    const T p0 = prime0;
    if (count == 2) { res.assign({1, p0}); return; }
    if (count == 4 && e0 == 1) {
        const auto [q, f] = first[1];
        res.assign({1, p0, T(q), T(p0 * T(q))});
        return;
    }
    if (count == 6 && last - first == 2) {
        const auto [prime, f] = first[1];
        const T q = prime, pq = p0 * q;
        if (e0 == 1) {
            res.assign({1, p0, q, pq, T(q * q), T(pq * q)});
        } else {
            const T pp = p0 * p0;
            res.assign({1, p0, std::min(pp, q), std::max(pp, q), pq, T(pp * q)});
        }
        return;
    }
    if (count == 8 && last - first == 3) {
        // 異なる素数 3 個の積では中央の 2 要素だけ比較が必要。
        const auto [q, f] = first[1];
        const auto [r, g] = first[2];
        const T pq = p0 * T(q);
        res.assign({1, p0, T(q), std::min(pq, T(r)), std::max(pq, T(r)),
                    T(p0 * T(r)), T(T(q) * T(r)), T(pq * T(r))});
        return;
    }

    // 最後の書き込み先が res になるよう交互に使う。
    // 各段で長さが 2 倍以上になるため、作業領域は count / 2 個で足りる。
    if (res.capacity() < count) std::vector<T>(count).swap(res);
    else res.resize(count);
    constexpr std::size_t capacity = sizeof(T) <= 4 ? 512 : 256;
    T small[capacity];
    std::unique_ptr<T[]> large(count / 2 > capacity ? new T[count / 2] : nullptr);
    T* work = large ? large.get() : small;
    T* a = res.data();
    if ((last - first) % 2 == 0) std::swap(a, work);
    a[0] = 1;
    a[1] = p0;
    for (int j = 2; j <= e0; ++j) a[j] = a[j - 1] * p0;
    std::size_t size = e0 + 1;
    for (++first; first != last; ++first) {
        const auto [prime, e] = *first;
        const T p = prime;
        std::swap(a, work);
        if (work[size - 1] < p) {
            // 異なる冪のブロックが重ならない。
            for (std::size_t i = 0; i < size; ++i) {
                a[i] = work[i];
                a[size + i] = work[i] * p;
            }
            for (std::size_t i = size; i < size * e; ++i) a[size + i] = a[i] * p;
        } else if (e == 1) {
            double_block(a, work, size, p);
        } else {
            expand_powers(a, work, size, p, e + 1);
        }
        size *= e + 1;
    }
}

template<class T, class It>
std::vector<T> sorted_divisors(It first, It last) {
    std::vector<T> res;
    sorted_divisors_into(first, last, res);
    return res;
}

} // namespace divisors_detail

#endif // mkreem_detail_divisors_HPP
