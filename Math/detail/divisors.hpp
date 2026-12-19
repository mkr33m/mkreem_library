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
    const int k = m % 2 ? m - 1 : m / 2;
    std::size_t i = width * k;
    if (m % 2) std::copy_n(work, width, a + i);
    const T prev = expand_powers(a, work, width, p, k);
    const T scale = prev * p;
    if (m % 2 == 0) {
        std::copy_n(a, i, work);
        double_block(a, work, i, scale);
        return scale * prev;
    }
    // 奇数個なら末尾に退避した元の列の p^(m-1) 倍を追加する。
    std::copy_n(a + i, width, work);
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
template<class T, class It>
std::vector<T> sorted_divisors(It first, It last) {
    std::size_t count = 1;
    for (auto it = first; it != last; ++it) {
        const auto [p, e] = *it;
        count *= e + 1;
    }
    if (count == 1) return {1};
    const auto [prime0, e0] = *first;
    const T p0 = prime0;
    if (count == 2) return {1, p0};
    if (count == 4 && e0 == 1) {
        const auto [q, f] = first[1];
        return {1, p0, T(q), T(p0 * T(q))};
    }
    if (count == 8 && last - first == 3) {
        // 異なる素数 3 個の積では中央の 2 要素だけ比較が必要。
        const auto [q, f] = first[1];
        const auto [r, g] = first[2];
        const T pq = p0 * T(q);
        return {1, p0, T(q), std::min(pq, T(r)), std::max(pq, T(r)),
                T(p0 * T(r)), T(T(q) * T(r)), T(pq * T(r))};
    }

    // 最後の書き込み先が res になるよう交互に使う。
    // 各段で長さが 2 倍以上になるため、作業領域は count / 2 個で足りる。
    std::vector<T> res(count);
    constexpr std::size_t capacity = 128;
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
    return res;
}

} // namespace divisors_detail

#endif // mkreem_detail_divisors_HPP
