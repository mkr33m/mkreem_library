#ifndef mkreem_rolling_hash_core_HPP
#define mkreem_rolling_hash_core_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstddef>
#include <limits>
#include <memory>
#include <random>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rolling_hash_detail {
using Word = unsigned long long;
inline constexpr Word mod = (1ULL << 61) - 1;

inline Word add(Word a, Word b) {
    const Word sum = a + b;
    return sum >= mod ? sum - mod : sum;
}
inline Word sub(Word a, Word b) {
    // a,b < 2^61 なので符号なしの差の最上位ビットが借りを表す。
    const Word x = a - b;
    return x + ((0ULL - (x >> 63)) & mod);
}
inline Word mul(Word a, Word b) {
#if defined(__SIZEOF_INT128__) && !defined(MKREEM_ROLLING_HASH_PORTABLE)
    const __uint128_t product = static_cast<__uint128_t>(a) * b;
    const Word x = static_cast<Word>(product >> 61) + (static_cast<Word>(product) & mod);
#else
    // 31 bit で分割し、2^62 = 2 (mod P) として畳み込む。
    constexpr Word mask = (1ULL << 31) - 1;
    const Word ah = a >> 31, al = a & mask, bh = b >> 31, bl = b & mask;
    const Word mid = ah * bl + al * bh;
    const Word t = 2 * ah * bh + (mid >> 30) + ((mid & (mask >> 1)) << 31) + al * bl;
    const Word x = (t >> 61) + (t & mod);
#endif
    return x >= mod ? x - mod : x;
}

// SplitMix64。整数の符号化と再現可能な基数生成に使う。
inline Word mix(Word x) {
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
inline Word random_seed() {
    static const Word seed = [] {
        std::random_device rd;
        const Word hi = rd();
        return (hi << 32) ^ rd();
    }();
    return seed;
}
inline int length(std::size_t n) {
    if (n > INT_MAX) throw std::length_error("rolling hash length exceeds INT_MAX");
    return static_cast<int>(n);
}
inline void check_range(int l, int r, int n) {
    assert(0 <= l && l <= r && r <= n);
    (void)l;
    (void)r;
    (void)n;
}

template<class T>
using Input = std::conditional_t<std::is_same_v<T, char>, std::string_view, const std::vector<T>&>;

template<int K>
struct Arithmetic {
    static_assert(K > 0);
    using H = std::conditional_t<K == 1, Word, std::array<Word, K>>;

    template<class F>
    static H generate(F f) {
        if constexpr (K == 1) {
            return f(0);
        } else {
            H result{};
            for (int i = 0; i < K; ++i) result[i] = f(i);
            return result;
        }
    }
    static Word component(const H& a, int i) {
        if constexpr (K == 1) return a;
        else return a[i];
    }
    static H fill(Word x) { return generate([&](int) { return x; }); }
    static H add(const H& a, const H& b) {
        return generate([&](int i) { return rolling_hash_detail::add(component(a, i), component(b, i)); });
    }
    static H sub(const H& a, const H& b) {
        return generate([&](int i) { return rolling_hash_detail::sub(component(a, i), component(b, i)); });
    }
    static H mul(const H& a, const H& b) {
        return generate([&](int i) { return rolling_hash_detail::mul(component(a, i), component(b, i)); });
    }
    static H power(H a, Word n) {
        H res = fill(1);
        while (n) {
            if (n & 1) res = mul(res, a);
            a = mul(a, a);
            n >>= 1;
        }
        return res;
    }
    template<class T>
    static H encode(T x, const H& base) {
        static_assert(std::is_integral_v<T> && sizeof(T) <= 8);
        if constexpr (std::is_same_v<T, char>) {
            return fill(static_cast<unsigned char>(x));
        } else if constexpr (sizeof(T) <= 4) {
            return fill(1ULL + static_cast<unsigned int>(x));
        } else {
            // x と x + P が基数によらず衝突することを防ぐ。
            return generate([&](int i) {
                const Word y = mix(static_cast<Word>(x) + component(base, i)) & mod;
                return y == mod ? 0 : y;
            });
        }
    }
    static H sample(Word seed) {
        std::array<Word, K> bases{};
        return generate([&](int i) {
            do {
                seed += 0x9e3779b97f4a7c15ULL;
                bases[i] = mix(seed) & mod;
            } while (bases[i] < 256 || bases[i] > mod - 2 ||
                     std::find(bases.begin(), bases.begin() + i, bases[i]) != bases.begin() + i);
            return bases[i];
        });
    }
};
} // namespace rolling_hash_detail

// コピー間で表を共有する。別の基数を選んでも構築済みの列には影響しない。
template<int K = 1>
class RollingHashContext {
    using A = rolling_hash_detail::Arithmetic<K>;
    using H = typename A::H;
    using Word = rolling_hash_detail::Word;
    struct Tables {
        H base, inverse;
        std::vector<H> powers{A::fill(1)}, inverses{A::fill(1)};
        explicit Tables(H b) : base(b), inverse(A::power(b, rolling_hash_detail::mod - 2)) {}
    };
    std::shared_ptr<Tables> tables_;

    static void extend(std::vector<H>& v, H b, std::size_t n) {
        if (v.size() > n) return;
        if (v.capacity() <= n) v.reserve(std::max(n + 1, v.capacity() * 2));
        H x = v.back();
        while (v.size() <= n) {
            x = A::mul(x, b);
            v.push_back(x);
        }
    }

public:
    using hash_type = H;
    RollingHashContext() {
        static thread_local const auto shared =
            std::make_shared<Tables>(A::sample(rolling_hash_detail::random_seed()));
        tables_ = shared;
    }
    explicit RollingHashContext(H base) {
        for (int i = 0; i < K; ++i) {
            const Word b = A::component(base, i);
            if (b < 256 || b > rolling_hash_detail::mod - 2)
                throw std::invalid_argument("base outside [256, P-2]");
            for (int j = 0; j < i; ++j)
                if (b == A::component(base, j)) throw std::invalid_argument("duplicate bases");
        }
        tables_ = std::make_shared<Tables>(base);
    }
    static RollingHashContext from_seed(Word seed) { return RollingHashContext(A::sample(seed)); }
    H base() const { return tables_->base; }
    H inverse_base() const { return tables_->inverse; }
    void check(H other) const {
        if (base() != other) throw std::invalid_argument("incompatible rolling hash bases");
    }
    void prepare(int n, bool reverse = true) const {
        assert(n >= 0);
        auto& p = tables_->powers;
        auto& q = tables_->inverses;
        const auto target = static_cast<std::size_t>(n);
        if (p.size() > target && (!reverse || q.size() > target)) return;
        if (reverse && p.size() == q.size()) {
            // 依存関係のない二つの乗算を並べて実行できるようにする。
            if (p.capacity() <= target) p.reserve(std::max(target + 1, p.capacity() * 2));
            if (q.capacity() <= target) q.reserve(std::max(target + 1, q.capacity() * 2));
            H x = p.back(), y = q.back();
            const H b = base(), inv = inverse_base();
            const auto first = p.size();
            p.resize(target + 1);
            q.resize(target + 1);
            for (auto i = first; i <= target; ++i) {
                x = A::mul(x, b);
                y = A::mul(y, inv);
                p[i] = x;
                q[i] = y;
            }
        } else {
            extend(p, base(), target);
            if (reverse) extend(q, inverse_base(), target);
        }
    }
    // 連結・反復だけで作った巨大な長さに比例するメモリは確保しない。
    H power(Word n) const {
        const auto& v = tables_->powers;
        return n < v.size() ? v[n] : A::power(base(), n);
    }
    H inverse_power(Word n) const {
        const auto& v = tables_->inverses;
        return n < v.size() ? v[n] : A::power(inverse_base(), n);
    }
    const std::vector<H>& powers() const { return tables_->powers; }
    const std::vector<H>& inverse_powers() const { return tables_->inverses; }
};

template<int K = 1, class T = char>
struct BasicHashValue {
    using H = typename rolling_hash_detail::Arithmetic<K>::H;
    H hash{};
    unsigned long long len = 0;
    H base{};
    bool operator==(const BasicHashValue& b) const {
        return len == b.len && hash == b.hash && base == b.base;
    }
    bool operator!=(const BasicHashValue& b) const { return !(*this == b); }
};
using HashValue = BasicHashValue<>;

namespace rolling_hash_detail {
// 静的・一点更新・編集可能な列で同じ区間操作を提供する。
template<class Derived, class T, int K>
class RangeQueries {
    const Derived& self() const { return static_cast<const Derived&>(*this); }
    static auto key(T x) {
        if constexpr (std::is_same_v<T, char>) return static_cast<unsigned char>(x);
        else return x;
    }
    void check(const Derived& b, int l, int r, int s, int t) const {
        check_range(l, r, self().size());
        check_range(s, t, b.size());
        self().context().check(b.base());
    }
    template<bool Suffix>
    int common(const Derived& b, int l, int r, int s, int t) const {
        check(b, l, r, s, t);
        const int n = std::min(r - l, t - s);
        if (!n) return 0;
        if (self().at(Suffix ? r - 1 : l) != b.at(Suffix ? t - 1 : s)) return 0;
        auto same = [&](int k) {
            if constexpr (Suffix) return self().get(r - k, r) == b.get(t - k, t);
            else return self().get(l, l + k) == b.get(s, s + k);
        };
        if (n == 1 || same(n)) return n;
        // 短い一致は指数探索、長い一致は途中から二分探索する。
        int lo = 1, hi = n;
        for (int k = 2; k < n && k <= 32; k *= 2) {
            if (!same(k)) {
                hi = k;
                break;
            }
            lo = k;
        }
        while (hi - lo > 1) {
            const int mid = lo + (hi - lo) / 2;
            if (same(mid)) lo = mid;
            else hi = mid;
        }
        return lo;
    }

public:
    using hash_type = typename Arithmetic<K>::H;
    using HashValue = BasicHashValue<K, T>;
    using Context = RollingHashContext<K>;

    bool empty() const { return self().size() == 0; }
    hash_type base() const { return self().context().base(); }
    hash_type prefix(int k) const { return self().get(0, k); }
    hash_type suffix(int k) const {
        check_range(0, k, self().size());
        return self().get(self().size() - k, self().size());
    }
    hash_type get_rev(int l, int r) const {
        const int n = self().size();
        check_range(l, r, n);
        return self().get_reversed(n - r, n - l);
    }
    bool is_palindrome(int l, int r) const {
        return self().get(l, r) == self().get_reversed(l, r);
    }
    HashValue value(int l, int r) const {
        return {self().get(l, r), static_cast<Word>(r - l), base()};
    }
    HashValue value() const { return {self().all_hash(), static_cast<Word>(self().size()), base()}; }
    bool equal(const Derived& b, int l, int r, int s, int t) const {
        check(b, l, r, s, t);
        return r - l == t - s && self().get(l, r) == b.get(s, t);
    }
    bool equal(int l, int r, int s, int t) const { return equal(self(), l, r, s, t); }
    int lcp(const Derived& b, int l, int r, int s, int t) const { return common<false>(b, l, r, s, t); }
    int lcp(int l, int r, int s, int t) const { return lcp(self(), l, r, s, t); }
    int lcp(int i, int j) const { return lcp(i, self().size(), j, self().size()); }
    int lcs(const Derived& b, int l, int r, int s, int t) const { return common<true>(b, l, r, s, t); }
    int lcs(int l, int r, int s, int t) const { return lcs(self(), l, r, s, t); }
    int lcs(int i, int j) const { return lcs(0, i, 0, j); }
    int compare(const Derived& b, int l, int r, int s, int t) const {
        const int k = lcp(b, l, r, s, t);
        if (k == std::min(r - l, t - s)) return (r - l > t - s) - (r - l < t - s);
        return key(self().at(l + k)) < key(b.at(s + k)) ? -1 : 1;
    }
    int compare(int l, int r, int s, int t) const { return compare(self(), l, r, s, t); }
    bool less(const Derived& b, int l, int r, int s, int t) const { return compare(b, l, r, s, t) < 0; }
    bool less(int l, int r, int s, int t) const { return compare(l, r, s, t) < 0; }
};
} // namespace rolling_hash_detail

#endif // mkreem_rolling_hash_core_HPP
