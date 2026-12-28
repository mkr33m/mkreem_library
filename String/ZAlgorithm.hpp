#ifndef ZAlgorithm_HPP
#define ZAlgorithm_HPP

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <type_traits>
#include <vector>
#if defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__))
#include <emmintrin.h>
#endif
#include "detail/sequence_view.hpp"

namespace z_algorithm_detail {

#if defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__))
// 16 文字分または 4 整数分の開始点を並行して比較する。
// 未確定の位置があれば、最初の 1 つまで進めて通常の Z 法に戻る。
template<class T>
int short_matches(const T* p, const T* t, int n, int* out, int& i) {
    constexpr int len = sizeof(T) == 1 ? 8 : 5;
    constexpr int width = 16 / sizeof(T);
    const auto zero = _mm_setzero_si128();
    __m128i prefix[len];
    for (int j = 0; j < len; ++j) {
        if constexpr (sizeof(T) == 1) prefix[j] = _mm_set1_epi8(p[j]);
        else prefix[j] = _mm_set1_epi32(p[j]);
    }
    // 各レーンで、一致が途切れるまで -1 のマスクを引き続ける。
    while (n - i >= width + len - 1) {
        auto equal = _mm_set1_epi8(-1), count = zero;
        for (int j = 0; j < len; ++j) {
            const auto x = _mm_loadu_si128(reinterpret_cast<const __m128i*>(t + i + j));
            if constexpr (sizeof(T) == 1) {
                equal = _mm_and_si128(equal, _mm_cmpeq_epi8(prefix[j], x));
                count = _mm_sub_epi8(count, equal);
            } else {
                equal = _mm_and_si128(equal, _mm_cmpeq_epi32(prefix[j], x));
                count = _mm_sub_epi32(count, equal);
            }
        }
        auto* dst = reinterpret_cast<__m128i*>(out + i);
        if constexpr (sizeof(T) == 1) {
            const auto lo = _mm_unpacklo_epi8(count, zero);
            const auto hi = _mm_unpackhi_epi8(count, zero);
            _mm_storeu_si128(dst, _mm_unpacklo_epi16(lo, zero));
            _mm_storeu_si128(dst + 1, _mm_unpackhi_epi16(lo, zero));
            _mm_storeu_si128(dst + 2, _mm_unpacklo_epi16(hi, zero));
            _mm_storeu_si128(dst + 3, _mm_unpackhi_epi16(hi, zero));
        } else {
            _mm_storeu_si128(dst, count);
        }
        const unsigned mask = _mm_movemask_epi8(equal);
        if (mask) {
            i += __builtin_ctz(mask) / sizeof(T);
            return len;
        }
        i += width;
    }
    return 0;
}
#endif

template<class S>
constexpr bool packed = std::is_same_v<S, std::string_view>
                     || std::is_same_v<S, std::vector<char>>
                     || std::is_same_v<S, std::vector<unsigned char>>
                     || (std::is_same_v<S, std::vector<int>> && sizeof(int) == 4
                         && std::has_unique_object_representations_v<int>);

template<class P, class T>
void scan(const P& p, int m, const T& t, int n, int i, const int* z, int* out) {
    constexpr bool fast = packed<P> && std::is_same_v<P, T>;
    int k = 0;
    while (i < n) {
#if defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__))
        if constexpr (fast) {
            if (!k && m >= 8 && n - i >= 23) {
                k = short_matches(p.data(), t.data(), n, out, i);
            }
        }
#endif
        if (!k) {
            // 先頭不一致の位置は初期値（または並列比較済み）の 0 のまま。
            while (i < n && !(p[0] == t[i])) ++i;
            if (i == n) return;
            k = 1;
        }
        const int limit = std::min(m, n - i);
        if constexpr (fast) {
            constexpr int step = 8 / sizeof(p[0]);
            while (limit - k >= step) {
                std::uint64_t a, b;
                std::memcpy(&a, p.data() + k, 8);
                std::memcpy(&b, t.data() + i + k, 8);
                if (a != b) break;
                k += step;
            }
        }
        while (k < limit && p[k] == t[i + k]) ++k;
        out[i] = k;
        if (i + k == n) {
            // 末尾まで一致。1 列版では周期 i の倍数まで参照元を離してもよい。
            if (z == out && i == 1) {
                for (int j = 2; j < n; ++j) out[j] = n - j;
                return;
            }
            int j = i + 1;
            if (z == out && i < 16) {
                const int d = (15 / i + 1) * i;
                for (; j < d && j < n; ++j) out[j] = std::min(n - j, z[j - i]);
                i = d;
            }
            for (; j < n; ++j) out[j] = std::min(n - j, z[j - i]);
            return;
        }
        // [i, i+k) 内では一致が右端でちょうど切れるときだけ再比較が必要。
        // z[d] > k-d なら p[k-d] == p[k] なので、同じ右端で不一致になる。
        int d = 1;
        for (; d < k && z[d] != k - d; ++d) out[i + d] = std::min(z[d], k - d);
        i += d;
        k -= d;
    }
}

template<class S>
std::vector<int> build(const S& s, int n) {
    if (!n) return {};
    std::vector<int> z(n);
    z[0] = n;
    scan(s, n, s, n, 1, z.data(), z.data());
    return z;
}

} // namespace z_algorithm_detail

// z[i] = LCP(s, s[i..))。空列では空、非空なら z[0] = n。
template<class S>
std::vector<int> z_algorithm(const S& s) {
    const auto& a = mkreem_sequence_detail::view(s);
    return z_algorithm_detail::build(a, mkreem_sequence_detail::length(a));
}

template<class T>
std::vector<int> z_algorithm(const std::vector<T>& s) {
    return z_algorithm_detail::build(s, mkreem_sequence_detail::length(s));
}

// z[i] = LCP(pattern, text[i..))。区切り文字や連結した列は不要。
template<class P, class T>
std::vector<int> z_algorithm(const P& pattern, const T& text) {
    const auto& p = mkreem_sequence_detail::view(pattern);
    const auto& t = mkreem_sequence_detail::view(text);
    const int n = mkreem_sequence_detail::length(t);
    const int m = std::min(n, mkreem_sequence_detail::length(p));
    std::vector<int> ans(n);
    if (m) {
        const auto z = z_algorithm_detail::build(p, m);
        if (m == 1 || z[1] == m - 1) {
            // パターンが単一要素の繰り返しなら、右から連続長を数える。
            int run = 0;
            for (int i = n - 1; i >= 0; --i) {
                run = p[0] == t[i] ? std::min(run + 1, m) : 0;
                ans[i] = run;
            }
        } else {
            z_algorithm_detail::scan(p, m, t, n, 0, z.data(), ans.data());
        }
    }
    return ans;
}

#endif // ZAlgorithm_HPP
