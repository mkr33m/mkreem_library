#ifndef mkreem_detail_factorization_HPP
#define mkreem_detail_factorization_HPP

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace factorization_detail {
using U64 = std::uint64_t;

// x != 0
inline int trailing_zeros(U64 x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_ctzll(x);
#else
    int count = 0;
    while (!(x & 1)) { ++count; x >>= 1; }
    return count;
#endif
}

// 奇数 a の 2^64 を法とする逆元。初期値は mod 8 で正しく、毎回精度が倍になる。
constexpr U64 inverse_odd(U64 a) {
    U64 x = a;
    for (int i = 0; i < 5; ++i) x *= 2 - a * x;
    return x;
}

inline U64 high_product(U64 a, U64 b) {
#if defined(__SIZEOF_INT128__) && !defined(MKREEM_FACTORIZATION_PORTABLE)
    return static_cast<U64>((__uint128_t(a) * b) >> 64);
#else
    const U64 al = std::uint32_t(a), ah = a >> 32, bl = std::uint32_t(b), bh = b >> 32;
    const U64 mid = ah * bl + ((al * bl) >> 32);
    return ah * bh + (mid >> 32) + ((al * bh + std::uint32_t(mid)) >> 32);
#endif
}

// R = 2^64。奇数 n > 1 に対し、剰余を xR mod n で保持する。
// Lazy のときは n < 2^60。中間結果を [0,2n) に保ち、比較するときだけ正規化する。
template<bool Lazy>
struct MontgomeryImpl {
    U64 n, inv, one, r2;

    explicit MontgomeryImpl(U64 n) : n(n), inv(inverse_odd(n)), one(-n % n) {
#if defined(__SIZEOF_INT128__) && !defined(MKREEM_FACTORIZATION_PORTABLE)
        r2 = static_cast<U64>(__uint128_t(one) * one % n);
#else
        r2 = one;
        for (int i = 0; i < 64; ++i) r2 = add(r2, r2);
#endif
    }

    U64 add(U64 a, U64 b) const {
        return a >= n - b ? a - (n - b) : a + b;
    }

    // ECM の加減算。遅延版の [0,2n) 同士は次の乗算まで [0,4n) のまま扱える。
    U64 sum(U64 a, U64 b) const {
        if constexpr (Lazy) return a + b;
        return add(a, b);
    }
    U64 diff(U64 a, U64 b) const {
        if constexpr (Lazy) return a + 2 * n - b;
        return a - b + (a < b ? n : 0);
    }

    // ab < nR。ab と (ab * inv mod R)n の下位 64 bit は等しい。
    // 差を取る形にすると、n >= 2^63 でも 129 bit 目の繰り上がりが不要。
    U64 mul(U64 a, U64 b) const {
        const U64 hi = high_product(a, b), sub = high_product(a * b * inv, n);
        // Lazy では両引数が 4n 未満なら ab < 16n^2 < nR。
        if constexpr (Lazy) return hi + n - sub;
        return hi - sub + (hi < sub ? n : 0);
    }

    U64 norm(U64 a) const {
        if constexpr (Lazy) return a < n ? a : a - n;
        return a;
    }

    // 複数の底を並行して処理する。呼び出し側で全ての底が n 未満であることを保証。
    template<int K>
    U64 test(U64 d, int s, std::array<U64, K> bases) const {
        std::array<U64, K> x;
        for (int j = 0; j < K; ++j) x[j] = bases[j] = mul(bases[j], r2);
        for (U64 t = d >> 1; t; t >>= 1) {
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 8
#endif
            for (int j = 0; j < K; ++j) bases[j] = mul(bases[j], bases[j]);
            if (t & 1) {
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 8
#endif
                for (int j = 0; j < K; ++j) x[j] = mul(x[j], bases[j]);
            }
        }
        for (U64 a : x) {
            a = norm(a);
            if (a == one || a == n - one) continue;
            for (int i = 1; ; ++i) {
                U64 b = norm(mul(a, a));
                // 1 の非自明な平方根から因子が得られれば、そのまま使う。
                if (b == one) return std::gcd(a < one ? one - a : a - one, n);
                if (i == s) return 0;
                if (b == n - one) break;
                a = b;
            }
        }
        return n;
    }

    // 決定的 Miller-Rabin。素数なら n、合成数なら見つけた真の因子か 0 を返す。
    U64 classify() const {
        // 小さい素数が底そのものになる場合も含め、単独の素数判定にも対応。
        if (n <= 61) {
            for (U64 p = 3; p * p <= n; p += 2) if (n % p == 0) return p;
            return n;
        }
        const int s = trailing_zeros(n - 1);
        const U64 d = (n - 1) >> s;
        if (n < (U64(1) << 32)) return test<3>(d, s, {2, 7, 61});
        // 64 bit 用の 7 底 (https://miller-rabin.appspot.com/)。
        if (U64 g = test<1>(d, s, {2}); g != n) return g;
        return test<6>(d, s, {325, 9375, 28178, 450775, 9780504, 1795265022});
    }

    bool is_prime() const { return classify() == n; }

    // Pollard の ρ 法。Brent 法で基準点を更新し、差の積で gcd をまとめる。
    U64 split() const {
        U64 seed = U64(std::chrono::steady_clock::now().time_since_epoch().count()) ^ n;
        auto random_residue = [&]() {
            seed += 0x9e3779b97f4a7c15ULL;
            U64 z = (seed ^ (seed >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return (z ^ (z >> 31)) % (n - 1) + 1;
        };
        for (;;) {
            U64 y = random_residue(), c = random_residue();
            auto next = [&](U64 x) {
                if constexpr (Lazy) {
                    U64 z = mul(x, x) + c;
                    return z < 2 * n ? z : z - 2 * n;
                }
                return add(mul(x, x), c);
            };
            U64 g = 1;
            for (int len = 32; len <= (1 << 18) && g == 1; len *= 2) {
                const U64 x = y;
                const int block = std::min(len, 256);
                for (int i = 0; i < len; i += block) {
                    U64 start = y, product = one;
                    for (int j = 0; j < block; ++j) {
                        y = next(y);
                        product = mul(product, diff(x, y));
                    }
                    // R と n は互いに素なので、Montgomery 表現のまま gcd を取れる。
                    g = std::gcd(product, n);
                    if (g == 1) continue;
                    if (g != n) return g;
                    // 異なる因子を一度に拾った場合はこのブロックだけを調べ直す。
                    for (int j = 0; j < block; ++j) {
                        start = next(start);
                        U64 factor = std::gcd(diff(x, start), n);
                        if (factor > 1 && factor < n) return factor;
                    }
                    break;
                }
            }
        }
    }
};

using Montgomery = MontgomeryImpl<false>;
using LazyMontgomery = MontgomeryImpl<true>;

inline bool is_prime(U64 n) {
    return n == 2 || (n > 2 && (n & 1) && Montgomery(n).is_prime());
}

// p-1 法と楕円曲線法 (ECM) は qandori/cp-library (CC0-1.0) を基に C++17 向けに改変。
// https://github.com/qandori/cp-library/blob/d85dce39dd38262f9753be5faf0ef500d6268253/math/factorize.hpp
struct Splitter {
    // 近い二因子を平方差で探す。奇数 n に対し a の偶奇は n mod 4 で決まる。
    static U64 close_factor(U64 n, U64 a) {
        // a は切り上げた平方根。a >= 2^32 でも a^2 - n は 64 bit に収まる。
        if (((a ^ (n >> 1)) & 1) == 0) ++a;
        if (n < (U64(1) << 40)) {
            const U64 t = a * a - n;
            const U64 b = U64(std::sqrt(double(t)));
            return b * b == t ? a - b : 0;
        }
        // (a + 2i)^2 mod 64 は i について周期 16。平方剰余になる候補だけを調べる。
        static constexpr auto masks = [] {
            std::array<std::uint32_t, 32> m{};
            for (unsigned r = 0; r < 32; ++r) {
                for (unsigned i = 0; i < 32; ++i) {
                    const unsigned x = 2 * i + 1 - (r & 1);
                    const unsigned t = (x * x - (2 * r + 1)) & 63;
                    if ((0x202021202030213ULL >> t) & 1) m[r] |= std::uint32_t(1) << i;
                }
            }
            return m;
        }();
        const auto bits = masks[(n >> 1) & 31] >> ((a >> 1) & 15);
        U64 candidates = (bits & 65535) * 0x0001000100010001ULL;
        while (candidates) {
            const U64 x = a + 2 * trailing_zeros(candidates);
            const U64 t = x * x - n;
            const U64 b = U64(std::sqrt(double(t)));
            if (b * b == t) return x - b;
            candidates &= candidates - 1;
        }
        return 0;
    }

    // p-1 法と ECM で共用。第 2 段階の素数を 210j ± d で組にしておく。
    static constexpr int stride = 210;
    // 作成時の上限ではなく、使用する要素だけを実行ファイルに残す。
    template<int bound, int limit, bool curve = false>
    static constexpr auto make_plan() {
        constexpr auto source = build_plan<bound, limit, curve>();
        struct Plan {
            int pair_count, power_count;
            unsigned short powers[source.power_count]{};
            typename decltype(source)::Pair pairs[source.pair_count]{};
        } plan{source.pair_count, source.power_count};
        for (int i = 0; i < plan.power_count; ++i) plan.powers[i] = source.powers[i];
        for (int i = 0; i < plan.pair_count; ++i) plan.pairs[i] = source.pairs[i];
        return plan;
    }

    template<int bound, int limit, bool curve>
    static constexpr auto build_plan() {
        static_assert(bound > stride / 2 && bound < limit && (limit + stride / 2) / stride < 256);
        struct Plan {
            int pair_count = 0, power_count = 0;
            unsigned short powers[bound]{};
            struct Pair { unsigned char giant, baby; };
            Pair pairs[limit / 2]{};
        } plan;
        bool marked[limit + 1]{};
        for (int i = 2; i <= limit; ++i) if (!marked[i]) {
            for (int j = i * i; j <= limit; j += i) marked[j] = true;
            if (i <= bound) {
                int v = i;
                while (v <= bound / i) v *= i;
                plan.powers[plan.power_count++] = v;
            } else {
                int j = (i + stride / 2) / stride, d = i - j * stride;
                if (d > 0 && i - 2 * d > bound && !marked[i - 2 * d]) continue;
                if (d < 0) d = -d;
                plan.pairs[plan.pair_count++] = {std::uint8_t(j), std::uint8_t(d / (curve ? 3 : 2))};
            }
        }
        return plan;
    }

    template<class Mod, class Plan>
    static U64 paired_factor(const Mod& m, const Plan& primes, const U64* baby, const U64* giant) {
        U64 q[4] = {m.one, m.one, m.one, m.one};
        auto difference = [&](int i) {
            auto [j, r] = primes.pairs[i];
            return m.diff(giant[j], baby[r]);
        };
        const int bulk = (primes.pair_count / 4) * 4;
        for (int i = 0; i < bulk; i += 4) {
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 4
#endif
            for (int k = 0; k < 4; ++k) q[k] = m.mul(q[k], difference(i + k));
        }
        for (int i = bulk; i < primes.pair_count; ++i) q[0] = m.mul(q[0], difference(i));
        U64 g = std::gcd(m.mul(m.mul(q[0], q[1]), m.mul(q[2], q[3])), m.n);
        if (g < m.n) return g == 1 ? 0 : g;
        for (auto value : q) {
            g = std::gcd(value, m.n);
            if (g > 1 && g < m.n) return g;
        }
        return m.n;
    }

    // Pollard の p-1 法。第 2 段階は x^((210j)^2) と x^(d^2) の差をまとめる。
    template<int bound, int limit, class Mod>
    static U64 smooth_factor(const Mod& m) {
        static constexpr int giants = (limit + stride / 2) / stride;
        static constexpr auto primes = make_plan<bound, limit>();
        auto power = [&](U64 x, unsigned e) {
            U64 y = x;
#if defined(__GNUC__) || defined(__clang__)
            unsigned mask = 1U << (std::numeric_limits<unsigned>::digits - 1 - __builtin_clz(e));
#else
            unsigned mask = 1;
            while (mask <= e / 2) mask <<= 1;
#endif
            for (mask >>= 1; mask; mask >>= 1) {
                y = m.mul(y, y);
                if (e & mask) y = m.mul(y, x);
            }
            return y;
        };
        U64 x = m.sum(m.one, m.one);
        for (int i = 0; i < primes.power_count; ++i) x = power(x, primes.powers[i]);
        U64 g = std::gcd(m.diff(x, m.one), m.n);
        if (g > 1) return g < m.n ? g : 0;
        U64 baby[stride / 4 + 1], giant[giants + 1];
        baby[0] = x;
        U64 step = power(x, 8), delta = step;
        for (int i = 1; i <= stride / 4; ++i) {
            baby[i] = m.mul(baby[i - 1], delta);
            delta = m.mul(delta, step);
        }
        giant[0] = m.one;
        step = power(x, stride * stride);
        delta = step;
        step = m.mul(step, step);
        for (int i = 1; i <= giants; ++i) {
            giant[i] = m.mul(giant[i - 1], delta);
            delta = m.mul(delta, step);
        }
        g = paired_factor(m, primes, baby, giant);
        return g == m.n ? 0 : g;
    }

    template<class Mod>
    struct MontgomeryCurve {
        const Mod& m;
        U64 numerator, denominator;
        struct Point { U64 x, z; };
        U64 sq(U64 a) const { return m.mul(a, a); }
        Point twice(Point p) const {
            U64 a = sq(m.sum(p.x, p.z)), b = sq(m.diff(p.x, p.z)), d = m.diff(a, b);
            U64 c = m.mul(b, denominator);
            return {m.mul(a, c), m.mul(d, m.sum(c, m.mul(numerator, d)))};
        }
        Point add(Point p, Point q, Point delta) const {
            U64 a = m.mul(m.sum(p.x, p.z), m.diff(q.x, q.z)), b = m.mul(m.sum(q.x, q.z), m.diff(p.x, p.z));
            return {m.mul(delta.z, sq(m.sum(a, b))), m.mul(delta.x, sq(m.diff(a, b)))};
        }
        static constexpr int bound = 165, limit = 7770;
        // 各素数の最大べき倍を、コンパイル時に決めた加算鎖で計算する。
        Point stage1(Point p) const {
            static constexpr auto chains = [] {
                constexpr auto primes = make_plan<bound, limit, true>();
                std::array<unsigned, primes.power_count - 1> chains{};
                unsigned best[bound + 1]{};
                for (unsigned code = 1; code < 1024; ++code) {
                    unsigned a = 1, b = 2;
                    for (unsigned c = code; c > 1; c >>= 1) {
                        if (c & 1) a += b;
                        else b += a;
                    }
                    if (a + b <= bound && !best[a + b]) best[a + b] = code;
                }
                for (int i = 1; i < primes.power_count; ++i) chains[i - 1] = best[primes.powers[i]];
                return chains;
            }();
            static_assert([] {
                for (unsigned c : chains) if (!c) return false;
                return true;
            }());
            for (unsigned i = 2; i <= bound; i *= 2) p = twice(p);
            for (unsigned code : chains) {
                Point a = p, b = twice(p), d = p;
                for (; code > 1; code >>= 1) {
                    Point c = add(a, b, d);
                    if (code & 1) d = a, a = c;
                    else d = b, b = c;
                }
                p = add(a, b, d);
            }
            return p;
        }
        U64 stage2(Point p) const {
            static constexpr int giants = (limit + stride / 2) / stride;
            static constexpr auto plan = make_plan<bound, limit, true>();
            static constexpr int babies = stride / 6, count = babies + giants;
            Point points[count];
            Point two = twice(p), three = add(p, two, p), six = twice(three);
            points[0] = p;
            points[1] = add(three, two, p);
            points[2] = add(six, p, points[1]);
            points[3] = add(six, points[1], p);
            for (int i = 4; i < babies; ++i) points[i] = add(points[i - 2], six, points[i - 4]);
            auto* giant = points + babies - 1;
            giant[1] = twice(add(points[babies - 1], two, points[babies - 2]));
            giant[2] = twice(giant[1]);
            giant[3] = add(giant[2], giant[1], giant[1]);
            giant[4] = twice(giant[2]);
            for (int i = 5; i <= giants; ++i) giant[i] = add(giant[i - 2], giant[2], giant[i - 4]);
            // 各点の X/Z に全点の Z の積を掛けた値を、逆元計算なしで求める。
            U64 x[count], a = m.one, b = m.one;
            for (int i = 0; i < count; ++i) {
                U64& prefix = i % 2 ? b : a;
                x[i] = m.mul(points[i].x, prefix);
                prefix = m.mul(prefix, points[i].z);
            }
            U64 product = m.mul(a, b);
            for (int i = count - 1; i >= 0; --i) {
                U64& suffix = i % 2 ? a : b;
                x[i] = m.mul(x[i], suffix);
                suffix = m.mul(suffix, points[i].z);
            }
            U64 factor = paired_factor(m, plan, x, x + babies - 1);
            return factor == m.n ? std::gcd(product, m.n) : factor;
        }
        U64 factor(Point start) const {
            auto p = stage1(start);
            U64 g = std::gcd(m.n, p.z);
            if (g == 1) g = stage2(p);
            return g > 1 && g < m.n ? g : 0;
        }
    };

    // n >= 2^45 でのみ使うので、下の曲線パラメータは全て n に収まる。
    template<class Mod>
    static U64 elliptic_factor(const Mod& m) {
        const MontgomeryCurve<Mod> first{m, 83521, 57600};
        if (U64 g = first.factor({25, 8})) return g;
        for (U64 sigma = 6; sigma < 36; ++sigma) {
            U64 u = sigma * sigma - 5, v = 4 * sigma, d = u - v;
            MontgomeryCurve<Mod> curve{m, m.n - d * d * d * (3 * u + v), 16 * u * u * u * v};
            if (U64 g = curve.factor({u * u * u, v * v * v})) return g;
        }
        return 0;
    }

    // 固定回数の p-1 法と ECM で見つからなければ、乱数を使う ρ 法に戻る。
    template<bool Lazy>
    static U64 find_factor(U64 n) {
        MontgomeryImpl<Lazy> m(n);
        if (U64 d = m.classify()) return d;  // 素数なら n
        if (n >= (U64(1) << 45)) {
            if (U64 d = smooth_factor<320, 9100>(m)) return d;
            if (U64 d = elliptic_factor(m)) return d;
        }
        return m.split();
    }
};

struct TrialPrime {
    U64 p, inverse, limit;
};

// 1024 未満の奇素数。商が limit 以下なら p で割り切れ、その商も得られる。
inline constexpr auto trial_primes = [] {
    std::array<TrialPrime, 171> primes{};
    int count = 0;
    for (U64 p = 3; p < 1024; p += 2) {
        bool prime = true;
        for (U64 q = 3; q * q <= p; q += 2)
            if (p % q == 0) { prime = false; break; }
        if (prime) primes[count++] = {p, inverse_odd(p), std::numeric_limits<U64>::max() / p};
    }
    return primes;
}();

// 2^16 未満の奇数は最小素因数が 1 バイトに収まる (素数なら 0)。
inline constexpr auto small_factors = [] {
    std::array<unsigned char, 1 << 15> t{};
    auto* data = t.data();
    for (unsigned p = 3; p < 256; p += 2) {
        if (data[p >> 1]) continue;
        for (unsigned j = p * p / 2; j < t.size(); j += p)
            if (!data[j]) data[j] = static_cast<unsigned char>(p);
    }
    return t;
}();

struct Factors {
    // 小さい順に 16 個の素数を掛けると 2^64 を超える。
    struct Power { U64 prime; int exponent; };
    Power data[15];
    int size = 0;

    const Power* begin() const { return data; }
    const Power* end() const { return data + size; }

    void insert(U64 p, int e) {
        int i = size;
        while (i && data[i - 1].prime > p) --i;
        if (i && data[i - 1].prime == p) {
            data[i - 1].exponent += e;
            return;
        }
        for (int j = size; j > i; --j) data[j] = data[j - 1];
        data[i] = {p, e};
        ++size;
    }

    void collect(U64 n, int e) {
        // 小さい素因数は既に除去済み。平方数は平方根を一度だけ分解する。
        if (n < 128 * 128) return insert(n, e);
        U64 root = U64(std::sqrt(double(n)));
        if (root == (U64(1) << 32) || root * root > n) --root;
        if (root * root == n) return collect(root, 2 * e);
        U64 d = Splitter::close_factor(n, root + 1);
        if (!d) d = n < (U64(1) << 60) ? Splitter::find_factor<true>(n)
                                      : Splitter::find_factor<false>(n);
        if (d == n) return insert(n, e);
        collect(d, e);
        collect(n / d, e);
    }

    // 既に取り出した素因数より大きいものだけが残っている奇数 n < 2^16。
    void append_small(unsigned n) {
        while (n > 1) {
            const unsigned p = small_factors[n >> 1];
            if (!p) {
                data[size++] = {n, 1};
                break;
            }
            int e = 0;
            do {
                ++e;
                n /= p;
            } while (n == p || small_factors[n >> 1] == p);
            data[size++] = {p, e};
        }
    }

    explicit Factors(U64 n) {
        if (n <= 1) return;
        if (!(n & 1)) {
            const int e = trailing_zeros(n);
            n >>= e;
            data[size++] = {2, e};
        }
        if (n < (1 << 16)) {
            append_small(unsigned(n));
            return;
        }
        for (const auto& t : trial_primes) {
            if (t.p * t.p > n) break;
            if (t.p > 127 && n >= (1 << 20)) {
                collect(n, 1);
                return;
            }
            U64 q = n * t.inverse;
            if (q > t.limit) continue;
            int e = 0;
            do {
                ++e;
                n = q;
                q = n * t.inverse;
            } while (q <= t.limit);
            data[size++] = {t.p, e};
            if (n < (1 << 16)) {
                append_small(unsigned(n));
                return;
            }
        }
        if (n > 1) data[size++] = {n, 1};
    }
};

// 64 bit を超える整数型でも上位 bit は切り捨てない。
template<class T>
auto factorize(T n) {
    if constexpr (sizeof(T) <= sizeof(U64)) {
        return Factors(static_cast<U64>(n));
    } else {
        std::vector<std::pair<T, int>> factors;
        for (T p = 2; n > std::numeric_limits<U64>::max() && p <= n / p; p += p == 2 ? 1 : 2) {
            if (n % p != 0) continue;
            int e = 0;
            do { ++e; n /= p; } while (n % p == 0);
            factors.emplace_back(p, e);
        }
        if (n > std::numeric_limits<U64>::max()) {
            factors.emplace_back(n, 1);
        } else {
            for (auto [p, e] : Factors(static_cast<U64>(n))) factors.emplace_back(p, e);
        }
        return factors;
    }
}

} // namespace factorization_detail

#endif // mkreem_detail_factorization_HPP
