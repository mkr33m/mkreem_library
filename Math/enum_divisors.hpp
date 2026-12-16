#ifndef enum_divisors_HPP
#define enum_divisors_HPP

#include <algorithm>
#include <cstddef>
#include <vector>
#include "detail/factorization.hpp"

namespace factorization_detail {

// 昇順の a[0..width) を p^0,...,p^(m-1) 倍した列のマージ。p^(m-1) を返す。
template<class T>
T expand_powers(T* a, T* work, std::size_t width, T p, int m) {
    if (m == 1) return 1;
    // 偶数なら前半を丸ごと p^(m/2) 倍、奇数なら元の列を p^(m-1) 倍する。
    const bool odd = m % 2;
    const int k = odd ? m - 1 : m / 2;
    std::size_t i = width * k, j = odd ? width : i;
    if (odd) std::copy_n(a, width, a + i);
    const T prev = expand_powers(a, work, width, p, k);
    const T scale = prev * p;
    const T* src = odd ? a + i : a;
    for (std::size_t t = 0; t < j; ++t) work[t] = src[t] * scale;

    // a と work の末尾から取り出せば、a の未読部分を上書きしない。
    while (j) {
        const std::size_t pos = i + j - 1;
        if (i && a[i - 1] > work[j - 1]) a[pos] = a[--i];
        else a[pos] = work[--j];
    }
    return odd ? scale : T(scale * prev);
}

} // namespace factorization_detail

template<class T>
std::vector<T> enum_divisors(T N) {
    if (N <= 0) return {};
    const auto factors = factorization_detail::factorize(N);
    std::size_t count = 1;
    for (auto [p, e] : factors) count *= e + 1;
    if (count == 1) return {1};
    if (count == 2) return {1, N};

    std::vector<T> res(count);
    T small[64];
    std::vector<T> large(count > 64 ? count : 0);
    T* sorted = count > 64 ? large.data() : small;
    sorted[0] = 1;
    std::size_t size = 1;
    for (auto [p, e] : factors) {
        factorization_detail::expand_powers(sorted, res.data(), size, T(p), e + 1);
        size *= e + 1;
    }
    // 昇順の両端から交互に取り出すと、従来の試し割り順になる。
    for (std::size_t i = 0; i < count; ++i)
        res[i] = sorted[i % 2 ? count - 1 - i / 2 : i / 2];
    return res;
}

#endif // enum_divisors_HPP
