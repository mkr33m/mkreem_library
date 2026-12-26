#ifndef MKREEM_COMBINATORIAL_ENUMERATION_HPP
#define MKREEM_COMBINATORIAL_ENUMERATION_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../Math/detail/binom_exact.hpp"

namespace enumeration_detail {

using Mask = std::uint64_t;
using Wide = unsigned __int128;

// 配列は列挙中に再利用する。bool を返す場合は false で打ち切る。
template<class F, class... Args>
inline bool visit(F& f, const Args&... args) {
    using Result = decltype(f(args...));
    if constexpr (std::is_void_v<Result>) {
        f(args...);
        return true;
    } else {
        static_assert(std::is_same_v<Result, bool>, "callback must return void or bool");
        return f(args...);
    }
}

inline void check_size(int n) {
    if (n < 0) throw std::invalid_argument("negative size");
}

inline void check_combination(int n, int k) {
    if (k < 0 || k > n) throw std::invalid_argument("invalid combination size");
}

inline Mask low_bits(int n) {
    return n == 64 ? ~Mask(0) : (Mask(1) << n) - 1;
}

inline int pop_low(Mask& bits) {
    const int i = __builtin_ctzll(bits);
    bits &= bits - 1;
    return i;
}

// 末尾の連続する 1 を繰り上げ、減った個数だけ下位に詰める。
// 先に 2 桁ずらし、最上位付近でもシフト幅を 64 未満に保つ。
inline bool advance_mask(Mask& x, Mask limit) {
    const Mask r = x + (x & -x);
    if (r == 0 || r > limit) return false;
    x = r | (((r ^ x) >> 2) >> __builtin_ctzll(x));
    return true;
}

template<bool Forward>
inline bool step_combination(int* a, int n, int k) {
    if (!k) return false;
    int i = k - 1;
    if constexpr (Forward) {
        if (a[i] < n - 1) {
            ++a[i];
            return true;
        }
        if (--i < 0) return false;
        if (a[i] < n - 2) {
            a[i + 1] = ++a[i] + 1;
            return true;
        }
        while (--i >= 0 && a[i] == n - k + i) {}
        if (i < 0) return false;
        int x = ++a[i];
        // 繰り上げた桁も上限に達したなら、それ以降はすでに正しい。
        if (x == n - k + i) return true;
        while (++i < k) a[i] = ++x;
    } else {
        while (i > 0 && a[i] == a[i - 1] + 1) --i;
        if (a[i] == 0) return false;
        --a[i];
        while (++i < k) a[i] = n - k + i;
    }
    return true;
}

// 短い固定長配列だけ、更新位置の探索をコンパイル時に展開する。
template<bool Forward, int I, std::size_t K>
inline bool step_fixed(std::array<int, K>& a, int n) {
    if constexpr (I < 0) {
        return false;
    } else if constexpr (K > 8) {
        return step_combination<Forward>(a.data(), n, int(K));
    } else {
        if constexpr (Forward) {
            if (a[I] < n - int(K) + I) {
                int x = ++a[I];
                for (int j = I + 1; j < int(K); ++j) a[j] = ++x;
                return true;
            }
        } else if (a[I] > (I ? a[I - 1] + 1 : 0)) {
            --a[I];
            for (int j = I + 1; j < int(K); ++j) a[j] = n - int(K) + j;
            return true;
        }
        return step_fixed<Forward, I - 1>(a, n);
    }
}

} // namespace enumeration_detail

// 組合せは狭義昇順の添字列。next / prev は端で変更せず false を返す。
inline std::vector<int> first_combination(int n, int k) {
    enumeration_detail::check_combination(n, k);
    std::vector<int> a(k);
    std::iota(a.begin(), a.end(), 0);
    return a;
}

inline std::vector<int> last_combination(int n, int k) {
    enumeration_detail::check_combination(n, k);
    std::vector<int> a(k);
    std::iota(a.begin(), a.end(), n - k);
    return a;
}

template<std::size_t K>
inline std::array<int, K> first_combination(int n) {
    enumeration_detail::check_combination(n, int(K));
    std::array<int, K> a{};
    std::iota(a.begin(), a.end(), 0);
    return a;
}

template<std::size_t K>
inline std::array<int, K> last_combination(int n) {
    enumeration_detail::check_combination(n, int(K));
    std::array<int, K> a{};
    std::iota(a.begin(), a.end(), n - int(K));
    return a;
}

template<class Seq>
inline bool is_valid_combination(const Seq& a, int n) {
    if (n < 0 || a.size() > std::size_t(n)) return false;
    int prev = -1;
    for (auto x : a) {
        if (enumeration_detail::Wide(x) >= unsigned(n) || int(x) <= prev) return false;
        prev = int(x);
    }
    return true;
}

inline bool next_combination(std::vector<int>& a, int n) {
    return enumeration_detail::step_combination<true>(a.data(), n, int(a.size()));
}

inline bool prev_combination(std::vector<int>& a, int n) {
    return enumeration_detail::step_combination<false>(a.data(), n, int(a.size()));
}

template<std::size_t K>
inline bool next_combination(std::array<int, K>& a, int n) {
    return enumeration_detail::step_fixed<true, int(K) - 1>(a, n);
}

template<std::size_t K>
inline bool prev_combination(std::array<int, K>& a, int n) {
    return enumeration_detail::step_fixed<false, int(K) - 1>(a, n);
}

template<class F>
inline bool for_each_combination(int n, int k, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::check_size(k);
    if (k > n) return true;
    auto a = first_combination(n, k);
    do {
        if (!enumeration_detail::visit(f, a)) return false;
    } while (next_combination(a, n));
    return true;
}

template<std::size_t K, class F>
inline bool for_each_combination(int n, F&& f) {
    enumeration_detail::check_size(n);
    if (K > std::size_t(n)) return true;
    auto a = first_combination<K>(n);
    do {
        if (!enumeration_detail::visit(f, a)) return false;
    } while (next_combination(a, n));
    return true;
}

// ビットマスクは辞書順ではなく整数の昇順。
inline std::uint64_t first_combination_mask(int n, int k) {
    enumeration_detail::check_combination(n, k);
    if (n > 64) throw std::invalid_argument("mask width exceeds 64");
    return enumeration_detail::low_bits(k);
}

inline std::uint64_t last_combination_mask(int n, int k) {
    const auto x = first_combination_mask(n, k);
    return k ? x << (n - k) : 0;
}

namespace enumeration_detail {
template<bool Forward, class UInt>
inline bool step_mask(UInt& x, int n) {
    static_assert(std::is_unsigned_v<UInt> && sizeof(UInt) <= 8 && !std::is_same_v<UInt, bool>);
    if (n < 0 || n > std::numeric_limits<UInt>::digits || x > low_bits(n))
        throw std::invalid_argument("invalid combination mask");
    const Mask limit = low_bits(n);
    const Mask flip = Forward ? 0 : limit;
    Mask y = x ^ flip;
    if (!advance_mask(y, limit)) return false;
    x = UInt(y ^ flip);
    return true;
}
} // namespace enumeration_detail

template<class UInt>
inline bool next_combination_mask(UInt& mask, int n) {
    return enumeration_detail::step_mask<true>(mask, n);
}

template<class UInt>
inline bool prev_combination_mask(UInt& mask, int n) {
    return enumeration_detail::step_mask<false>(mask, n);
}

template<class F>
inline bool for_each_combination_mask(int n, int k, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::check_size(k);
    if (n > 64) throw std::invalid_argument("mask width exceeds 64");
    if (k > n) return true;
    auto x = enumeration_detail::low_bits(k);
    const auto limit = enumeration_detail::low_bits(n);
    do {
        if (!enumeration_detail::visit(f, x)) return false;
    } while (enumeration_detail::advance_mask(x, limit));
    return true;
}

// Revolving door。初回は (a,-1,-1)、以後は (a,取り除いた値,加えた値)。
// 左から交互に増減を試し、隣り合う高々 2 箇所を書き換える。
template<class F>
inline bool for_each_combination_gray(int n, int k, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::check_size(k);
    if (k > n) return true;
    auto a = first_combination(n, k);
    if (!enumeration_detail::visit(f, a, -1, -1)) return false;
    if (k == n) return true;
    for (int i = 0; i < k;) {
        int out, in;
        if ((k - i) % 2) {
            if (a[i] + 1 == (i + 1 == k ? n : a[i + 1])) {
                ++i;
                continue;
            }
            out = i ? a[i - 1] : a[0];
            if (i) a[i - 1] = a[i];
            in = ++a[i];
        } else {
            if (a[i] == i) {
                ++i;
                continue;
            }
            out = a[i];
            if (i) {
                a[i] = a[i - 1];
                in = a[i - 1] = i - 1;
            } else {
                in = --a[0];
            }
        }
        if (!enumeration_detail::visit(f, a, out, in)) return false;
        i = 0;
    }
    return true;
}

namespace enumeration_detail {

inline void check_even(int n) {
    if (n < 0 || n % 2) throw std::invalid_argument("expected an even pairing size");
}

template<class Seq>
inline void fill_last_pairs(Seq& a) {
    const int n = int(a.size());
    for (int i = 0; i < n / 2; ++i) {
        a[2 * i] = i;
        a[2 * i + 1] = n - 1 - i;
    }
}

// 64 要素を超えるときも、確定済みの接頭辞には触れない。
// 辞書順最大の接尾辞は小さい側が昇順、大きい側が降順。最小なら全体が昇順。
template<bool Forward, class Seq>
inline bool step_large(Seq& a, int n) {
    for (int i = n - 5; i > 0; i -= 2) {
        const int x = int(a[i]);
        if (Forward ? x > int(a[i + 2]) : x < int(a[i + 1])) continue;
        const int size = n - i - 1;
        std::vector<int> suffix(size);
        if constexpr (Forward) {
            for (int j = 0; j < size / 2; ++j) {
                suffix[j] = int(a[i + 1 + 2 * j]);
                suffix[size - 1 - j] = int(a[i + 2 + 2 * j]);
            }
        } else {
            std::copy(a.begin() + i + 1, a.end(), suffix.begin());
        }
        auto it = std::lower_bound(suffix.begin(), suffix.end(), x);
        if constexpr (!Forward) --it;
        a[i] = *it;
        *it = x; // 直後または直前の値との交換なので整列順は保たれる。
        if constexpr (Forward) {
            std::copy(suffix.begin(), suffix.end(), a.begin() + i + 1);
        } else {
            for (int j = 0; j < size / 2; ++j) {
                a[i + 1 + 2 * j] = suffix[j];
                a[i + 2 + 2 * j] = suffix[size - 1 - j];
            }
        }
        return true;
    }
    return false;
}

template<bool Forward, class Seq>
inline bool step_pairing(Seq& a) {
    const int n = int(a.size());
    if (n < 4 || n % 2) return false;
    // 末尾 2 ペアの 3 状態のうち 2 状態は 1 回の交換で進める。
    auto&& x = a[n - 3];
    auto&& y = a[n - 2];
    auto&& z = a[n - 1];
    if (Forward ? x < y : x > z) {
        std::iter_swap(a.end() - 3, a.end() - (Forward ? 2 : 1));
        return true;
    }
    if (Forward ? x < z : x > y) {
        std::iter_swap(a.end() - 3, a.end() - (Forward ? 1 : 2));
        return true;
    }
    if (n > 64) return step_large<Forward>(a, n);
    Mask bits = (Mask(1) << a[n - 4]) | (Mask(1) << x) | (Mask(1) << y) | (Mask(1) << z);
    for (int i = n - 5; i > 0; i -= 2) {
        const Mask b = Mask(1) << a[i];
        const Mask candidates = bits & (Forward ? ~((b - 1) | b) : b - 1);
        if (candidates) {
            const int partner = Forward ? __builtin_ctzll(candidates) : 63 - __builtin_clzll(candidates);
            a[i] = partner;
            bits = (bits ^ (Mask(1) << partner)) | b;
            for (int j = i + 1; j < n; j += 2) {
                a[j] = pop_low(bits);
                if constexpr (Forward) {
                    a[j + 1] = pop_low(bits);
                } else {
                    a[j + 1] = 63 - __builtin_clzll(bits);
                    bits ^= Mask(1) << a[j + 1];
                }
            }
            return true;
        }
        bits |= b | (Mask(1) << a[i - 1]);
    }
    return false;
}

} // namespace enumeration_detail

// 各ペアを小さい順、ペア同士を先頭の昇順に並べた平坦な列。
inline std::vector<int> first_pairing(int n) {
    enumeration_detail::check_even(n);
    return first_combination(n, n);
}

inline std::vector<int> last_pairing(int n) {
    enumeration_detail::check_even(n);
    std::vector<int> a(n);
    enumeration_detail::fill_last_pairs(a);
    return a;
}

template<std::size_t N>
inline std::array<int, N> first_pairing() {
    static_assert(N % 2 == 0);
    return first_combination<N>(int(N));
}

template<std::size_t N>
inline std::array<int, N> last_pairing() {
    static_assert(N % 2 == 0);
    std::array<int, N> a{};
    enumeration_detail::fill_last_pairs(a);
    return a;
}

template<class Seq>
inline bool is_valid_pairing(const Seq& a) {
    const auto n = a.size();
    if (n % 2 || n > std::size_t(std::numeric_limits<int>::max())) return false;
    std::uint64_t seen = 0;
    std::vector<unsigned char> used(n > 64 ? n : 0);
    for (std::size_t i = 0; i < n; ++i) {
        if (enumeration_detail::Wide(a[i]) >= n ||
            (i % 2 ? a[i - 1] >= a[i] : i && a[i - 2] >= a[i])) return false;
        if (n <= 64) {
            const auto b = std::uint64_t(1) << a[i];
            if (seen & b) return false;
            seen |= b;
        } else if (used[a[i]]++) {
            return false;
        }
    }
    return true;
}

template<class T>
inline bool next_pairing(std::vector<T>& a) {
    return enumeration_detail::step_pairing<true>(a);
}

template<class T>
inline bool prev_pairing(std::vector<T>& a) {
    return enumeration_detail::step_pairing<false>(a);
}

template<class T, std::size_t N>
inline bool next_pairing(std::array<T, N>& a) {
    return enumeration_detail::step_pairing<true>(a);
}

template<class T, std::size_t N>
inline bool prev_pairing(std::array<T, N>& a) {
    return enumeration_detail::step_pairing<false>(a);
}

namespace enumeration_detail {

struct IgnorePair {
    void operator()(int, int) const {}
};

template<class Add, class Undo, class F>
inline bool pair_dfs(Mask bits, std::vector<int>& a, int i, Add& add, Undo& undo, F& f, int skip) {
    // 未使用の要素数は a.size() - i + skip。未確定のペアが少なくとも 1 組ある。
    const int x = pop_low(bits);
    // 余らせる要素が残っていれば、最小要素を使わない枝を先に訪問する。
    if (skip && !pair_dfs(bits, a, i, add, undo, f, skip - 1)) return false;
    a[i] = x;
    if (!skip && i + 4 == int(a.size())) {
        // 残り 4 要素では相手を選ぶと最後のペアも決まる。3 通りを辞書順に処理する。
        const int y = pop_low(bits);
        const int z = pop_low(bits);
        const int w = pop_low(bits);
        auto finish = [&](const int b, const int c, const int d) {
            a[i + 1] = b;
            add(x, b);
            a[i + 2] = c;
            a[i + 3] = d;
            add(c, d);
            const bool more = enumeration_detail::visit(f, a);
            undo(c, d);
            undo(x, b);
            return more;
        };
        return finish(y, z, w) && finish(z, y, w) && finish(w, y, z);
    }
    Mask candidates = bits;
    while (candidates) {
        const int y = pop_low(candidates);
        a[i + 1] = y;
        add(x, y);
        const bool more = i + 2 == int(a.size()) ? enumeration_detail::visit(f, a)
            : pair_dfs(bits ^ (Mask(1) << y), a, i + 2, add, undo, f, skip);
        undo(x, y);
        if (!more) return false;
    }
    return true;
}

// 組数を指定しない部分ペアリングと 65 要素以上の DFS。未使用の添字を単方向リストに保ち、
// 再帰の代わりに (先頭, 相手の直前) を積む。prev == -1 は先頭を余らせた枝。
template<class Add, class Undo, class F>
inline bool pair_list(int n, int target, Add& add, Undo& undo, F& f) {
    struct Frame { int x, prev; };
    std::vector<Frame> stack;
    std::vector<int> next(n), a;
    stack.reserve(n);
    a.reserve(n);
    std::iota(next.begin(), next.end(), 1U);
    int head = 0, remaining = n;
    bool more = true, descend = true;
    for (;;) {
        int x, prev;
        if (descend && head != n && int(a.size()) != target) {
            x = head;
            head = next[x];
            if (target < 0 || remaining > target - int(a.size())) {
                stack.push_back({x, -1});
                --remaining;
                continue;
            }
            prev = x;
        } else {
            if (descend) more = visit(f, a);
            if (stack.empty()) return more;
            x = stack.back().x;
            prev = stack.back().prev;
            stack.pop_back();
            if (prev < 0) {
                ++remaining;
                prev = x;
            } else {
                const int y = a.back();
                undo(x, y);
                a.pop_back();
                a.pop_back();
                remaining += 2;
                next[prev] = y;
                prev = y;
            }
        }
        descend = more && next[prev] != n;
        if (descend) {
            const int y = next[prev];
            next[prev] = next[y];
            head = next[x];
            stack.push_back({x, prev});
            remaining -= 2;
            a.push_back(x);
            a.push_back(y);
            add(x, y);
        }
    }
}

template<class Add, class Undo, class F>
inline bool pair_fixed(int n, int target, Add& add, Undo& undo, F& f) {
    if (n > 64) return enumeration_detail::pair_list(n, target, add, undo, f);
    std::vector<int> a(target);
    if (!target) return enumeration_detail::visit(f, a);
    return enumeration_detail::pair_dfs(low_bits(n), a, 0, add, undo, f, n - target);
}

} // namespace enumeration_detail

template<class Add, class Undo, class F>
inline bool for_each_pairing(int n, Add&& add, Undo&& undo, F&& f) {
    enumeration_detail::check_size(n);
    if (n % 2) return true;
    return enumeration_detail::pair_fixed(n, n, add, undo, f);
}

template<class F>
inline bool for_each_pairing(int n, F&& f) {
    enumeration_detail::IgnorePair ignore;
    return for_each_pairing(n, ignore, ignore, f);
}

template<class F>
inline bool for_each_partial_pairing(int n, int pairs, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::check_size(pairs);
    if (pairs > n / 2) return true;
    enumeration_detail::IgnorePair ignore;
    return enumeration_detail::pair_fixed(n, 2 * pairs, ignore, ignore, f);
}

template<class F>
inline bool for_each_partial_pairing(int n, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::IgnorePair ignore;
    return enumeration_detail::pair_list(n, -1, ignore, ignore, f);
}

// 個数と順位。既定は long long。Int に収まらない答えは例外とする。
namespace enumeration_detail {

template<class Int>
constexpr Wide bound() {
    static_assert(std::numeric_limits<Int>::is_integer && sizeof(Int) <= 16);
    return Wide(std::numeric_limits<Int>::max());
}

template<class Int>
inline Wide checked_rank(Int rank) {
    if (Wide(rank) > bound<Int>()) throw std::out_of_range("negative rank");
    return Wide(rank);
}

// 先頭の gap 個の候補を飛ばすときの個数 C(n,k)-C(n-gap,k)。
// 総数が 128 bit を超えても差が小さい場合がある。先頭 gap 個から
// ちょうど j 個選ぶ互いに素な場合に分ければ、巨大な値の減算を避けられる。
inline std::optional<Wide> skipped(int n, int k, int gap) {
    if (gap == 0) return 0;
    if (gap == 1) return binom_detail::try_exact<Wide>(n - 1, k - 1);
    if (auto total = binom_detail::try_exact<Wide>(n, k))
        return *total - *binom_detail::try_exact<Wide>(n - gap, k);
    Wide sum = 0;
    for (int j = 1; j <= std::min(gap, k); ++j) {
        auto x = binom_detail::try_exact<Wide>(gap, j);
        auto y = binom_detail::try_exact<Wide>(n - gap, k - j);
        if (!x || !y || *x > (~Wide(0) - sum) / *y) return std::nullopt;
        sum += *x * *y;
    }
    return sum;
}

} // namespace enumeration_detail

template<class Int = long long>
inline Int count_combinations(int n, int k) {
    auto x = binom_detail::try_exact<Int>(n, k);
    if (!x) throw std::overflow_error("combination count");
    return *x;
}

template<class Int = long long, class Seq>
inline Int combination_rank(const Seq& a, int n) {
    if (!is_valid_combination(a, n)) throw std::invalid_argument("invalid combination");
    enumeration_detail::Wide rank = 0;
    int lo = 0, k = int(a.size());
    for (int x : a) {
        auto delta = enumeration_detail::skipped(n - lo, k, x - lo);
        if (!delta || *delta > enumeration_detail::bound<Int>() - rank)
            throw std::overflow_error("combination rank");
        rank += *delta;
        lo = x + 1;
        --k;
    }
    return Int(rank);
}

template<class Int>
inline std::vector<int> combination_unrank(int n, int k, Int rank) {
    using enumeration_detail::Wide;
    enumeration_detail::check_combination(n, k);
    Wide r = enumeration_detail::checked_rank(rank);
    if (auto total = binom_detail::try_exact<Wide>(n, k); total && r >= *total)
        throw std::out_of_range("combination rank");
    std::vector<int> a(k);
    int lo = 0;
    for (int i = 0; i < k; ++i) {
        const int left = k - i;
        int l = 0, h = n - lo - left + 1;
        Wide offset = 0;
        // 最小候補で決まることが多いので、まず 1 個先の境界を試す。
        while (r && h - l > 1) {
            const int mid = l == 0 ? 1 : l + (h - l) / 2;
            auto x = enumeration_detail::skipped(n - lo, left, mid);
            if (x && *x <= r) {
                l = mid;
                offset = *x;
            } else {
                h = mid;
            }
        }
        r -= offset;
        a[i] = lo + l;
        lo = a[i] + 1;
    }
    return a;
}

template<class Int = long long>
inline Int count_pairings(int n) {
    if (n < 0 || n % 2) return 0;
    enumeration_detail::Wide result = 1;
    for (int i = 1; i < n; i += 2) {
        if (result > enumeration_detail::bound<Int>() / i)
            throw std::overflow_error("pairing count");
        result *= i;
    }
    return Int(result);
}

// 各段の相手が残り何番目かを (n-1,n-3,...,1) 進の桁とする。
// 63!! > 2^128 なので末尾 64 要素より前に非零の桁があれば必ず溢れる。
template<class Int = long long, class Seq>
inline Int pairing_rank(const Seq& a) {
    using enumeration_detail::Mask;
    if (!is_valid_pairing(a)) throw std::invalid_argument("invalid pairing");
    const int n = int(a.size()), start = std::max(0, n - 64);
    for (int i = 0; i < start; ++i)
        if (int(a[i]) != i) throw std::overflow_error("pairing rank");
    Mask bits = enumeration_detail::low_bits(n - start);
    enumeration_detail::Wide r = 0;
    for (int i = start; i < n; i += 2) {
        bits &= bits - 1;
        const Mask b = Mask(1) << (int(a[i + 1]) - start);
        const unsigned digit = __builtin_popcountll(bits & (b - 1));
        const auto limit = enumeration_detail::bound<Int>();
        if (digit > limit || r > (limit - digit) / (n - i - 1))
            throw std::overflow_error("pairing rank");
        r = r * (n - i - 1) + digit;
        bits ^= b;
    }
    return Int(r);
}

template<class Int>
inline std::vector<int> pairing_unrank(int n, Int rank) {
    using enumeration_detail::Mask;
    enumeration_detail::check_even(n);
    auto r = enumeration_detail::checked_rank(rank);
    auto a = first_pairing(n);
    const int start = std::max(0, n - 64);
    for (int i = n - 2; i >= start; i -= 2) {
        a[i + 1] = int(r % (n - i - 1));
        r /= n - i - 1;
    }
    if (r) throw std::out_of_range("pairing rank");
    Mask bits = enumeration_detail::low_bits(n - start);
    for (int i = start; i < n; i += 2) {
        a[i] = start + enumeration_detail::pop_low(bits);
        Mask choices = bits;
        for (int j = 0; j < a[i + 1]; ++j) choices &= choices - 1;
        const int pos = __builtin_ctzll(choices);
        a[i + 1] = start + pos;
        bits ^= Mask(1) << pos;
    }
    return a;
}

// 重複組合せ。0 以上 n 未満の広義昇順列を辞書順に列挙する。
template<class F>
inline bool for_each_combination_with_repetition(int n, int k, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::check_size(k);
    if (n == 0 && k) return true;
    std::vector<int> a(k);
    for (;;) {
        if (!enumeration_detail::visit(f, a)) return false;
        int i = k - 1;
        while (i >= 0 && a[i] == n - 1) --i;
        if (i < 0) return true;
        const int value = a[i] + 1;
        std::fill(a.begin() + i, a.end(), value);
    }
}

// 部分順列。未使用要素のリストから取り出した位置を記録し、逆順に戻す。
template<class F>
inline bool for_each_partial_permutation(int n, int k, F&& f) {
    enumeration_detail::check_size(n);
    enumeration_detail::check_size(k);
    if (k > n) return true;
    std::vector<int> a(k);
    if (k == 0) return enumeration_detail::visit(f, a);
    if (k == n) {
        std::iota(a.begin(), a.end(), 0);
        do {
            if (!enumeration_detail::visit(f, a)) return false;
        } while (std::next_permutation(a.begin(), a.end()));
        return true;
    }
    std::vector<int> next(std::size_t(n) + 1), prev(k);
    std::iota(next.begin(), next.begin() + n, 1U);
    next[n] = 0;
    int depth = 0, p = n;
    for (;;) {
        if (depth == k) {
            if (!enumeration_detail::visit(f, a)) return false;
        } else if (next[p] != n) {
            const int x = next[p];
            prev[depth] = p;
            a[depth++] = x;
            next[p] = next[x];
            p = n;
            continue;
        }
        if (depth == 0) return true;
        p = a[--depth];
        next[prev[depth]] = p;
    }
}

// 直積。右端の座標を最も速く動かす。
template<class F>
inline bool for_each_cartesian_product(const std::vector<int>& sizes, F&& f) {
    for (int size : sizes) enumeration_detail::check_size(size);
    if (std::find(sizes.begin(), sizes.end(), 0) != sizes.end()) return true;
    std::vector<int> a(sizes.size());
    for (;;) {
        if (!enumeration_detail::visit(f, a)) return false;
        auto i = a.size();
        while (i && a[i - 1] == sizes[i - 1] - 1) a[--i] = 0;
        if (!i) return true;
        ++a[i - 1];
    }
}

// 整数分割。各分割は広義降順、分割同士は辞書順の逆順。
template<class F>
inline bool for_each_integer_partition(int n, F&& f) {
    enumeration_detail::check_size(n);
    std::vector<int> a;
    if (n) a.push_back(n);
    for (;;) {
        if (!enumeration_detail::visit(f, a)) return false;
        int rest = 0;
        while (!a.empty() && a.back() == 1) {
            a.pop_back();
            ++rest;
        }
        if (a.empty()) return true;
        const int x = --a.back();
        ++rest;
        while (rest > x) {
            a.push_back(x);
            rest -= x;
        }
        a.push_back(rest);
    }
}

namespace enumeration_detail {

template<int Min, class F>
inline bool compositions(int n, int k, F& f) {
    check_size(n);
    check_size(k);
    if (n < Min * k || (k == 0 && n)) return true;
    std::vector<int> a(k, Min);
    if (k) a.back() += n - Min * k;
    for (;;) {
        if (!visit(f, a)) return false;
        int j = k - 1;
        while (j > 0 && a[j] == Min) --j;
        if (j <= 0) return true;
        const int rest = a[j] - 1;
        ++a[j - 1];
        a[j] = Min;
        a.back() = rest;
    }
}

} // namespace enumeration_detail

template<class F>
inline bool for_each_weak_composition(int n, int k, F&& f) {
    return enumeration_detail::compositions<0>(n, k, f);
}

template<class F>
inline bool for_each_composition(int n, int k, F&& f) {
    return enumeration_detail::compositions<1>(n, k, f);
}

// 項数を固定しない正の合成。最後の項から 1 を左隣に渡し、残りを 1 に分ける。
template<class F>
inline bool for_each_composition(int n, F&& f) {
    enumeration_detail::check_size(n);
    std::vector<int> a(n, 1);
    for (;;) {
        if (!enumeration_detail::visit(f, a)) return false;
        if (a.size() < 2) return true;
        const int rest = a.back() - 1;
        a.pop_back();
        ++a.back();
        a.insert(a.end(), rest, 1);
    }
}

// 集合分割。初出順のグループ番号を並べた制限成長列で渡す。
template<class F>
inline bool for_each_set_partition(int n, F&& f) {
    enumeration_detail::check_size(n);
    std::vector<int> a(n), limit(n);
    for (int i = 1; i < n; ++i) limit[i] = 1;
    for (;;) {
        if (!enumeration_detail::visit(f, a)) return false;
        int i = n - 1;
        while (i > 0 && a[i] == limit[i]) --i;
        if (i <= 0) return true;
        ++a[i];
        const int bound = std::max(limit[i], a[i] + 1);
        std::fill(a.begin() + i + 1, a.end(), 0);
        std::fill(limit.begin() + i + 1, limit.end(), bound);
    }
}

#endif // MKREEM_COMBINATORIAL_ENUMERATION_HPP
