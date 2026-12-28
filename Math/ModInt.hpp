#ifndef ModInt_HPP
#define ModInt_HPP

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <type_traits>
#include <vector>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
#include <immintrin.h>
#define MODINT_USE_AVX2
#endif

namespace modular {
namespace detail {
using U64 = std::uint64_t;
using U128 = __uint128_t;

template<class T>
constexpr bool integer = std::is_integral_v<T> || std::is_same_v<T, __int128_t> ||
                         std::is_same_v<T, U128>;
template<class T>
constexpr bool is_signed = std::is_signed_v<T> || std::is_same_v<T, __int128_t>;

template<int M>
struct Fixed {
    static_assert(M > 0, "modulus must be positive");
    static constexpr int mod() { return M; }
protected:
    static constexpr U64 reciprocal = ~U64(0) / M;
    static constexpr unsigned reduce(U64 x) { return unsigned(x % M); }
    template<class T>
    static constexpr unsigned normalize(T x) {
        if constexpr (is_signed<T>) {
            auto r = x % M;
            return unsigned(r < 0 ? r + M : r);
        } else {
            return unsigned(x % unsigned(M));
        }
    }
};

template<int Id>
class Runtime {
    inline static unsigned m = 998244353;
protected:
    inline static U64 reciprocal = ~U64(0) / 998244353;
    // 逆数を下側に丸める。全ての 64 bit 入力で商の誤差は 0 か -1。
    // 補正前の剰余は 2m 未満なので下位 32 bit のみで計算できる。
    static unsigned reduce(U64 x) {
        const unsigned q = unsigned(U128(x) * reciprocal >> 64);
        const unsigned r = unsigned(x) - q * m;
        const unsigned t = r - m; // 数学的には -m <= t < m なので最上位ビットで判定
        return t + ((t >> 31) ? m : 0);
    }
    template<class T>
    static unsigned normalize(T x) {
        if constexpr (sizeof(T) > 8) {
            if constexpr (is_signed<T>) {
                auto r = x % __int128_t(m);
                return unsigned(r < 0 ? r + m : r);
            } else {
                return unsigned(x % m);
            }
        } else if constexpr (!is_signed<T>) {
            return reduce(U64(x));
        } else if constexpr (sizeof(T) <= 4) {
            // m の倍数を足して符号付き除算と符号による分岐を避ける。
            return reduce(U64(x) + (U64(m) << 32));
        } else {
            // 符号付き 64 bit の近似商を最近整数に丸める。逆数の誤差は
            // 2^-64 以下、|x| <= 2^63 より -m <= x - q*m < m。
            const U128 z = U128(x) * reciprocal + (U128(1) << 63);
            const unsigned r = unsigned(x) - unsigned(z >> 64) * m;
            return r + ((r >> 31) ? m : 0);
        }
    }
public:
    static int mod() { return int(m); }
    static void set_mod(int modulus) {
        assert(modulus > 0);
        m = unsigned(modulus);
        reciprocal = ~U64(0) / m;
    }
};

// a > b > 0、p*a - q*b = 1 となる非負の p,q。互いに素でなければ (0,0)。
// 小さい余りに対する Euclid 法の末尾をまとめて処理する。
struct BezoutTable {
    static constexpr unsigned limit = 128;
    struct Pair { unsigned char p, q; };
    Pair pairs[limit * (limit - 1) / 2]{};

    static constexpr unsigned index(unsigned a, unsigned b) { return a * (a - 1) / 2 + b - 1; }
    constexpr BezoutTable() {
        for (unsigned a = 2; a < limit; ++a) {
            pairs[index(a, 1)] = {1, static_cast<unsigned char>(a - 1)};
            for (unsigned b = 2; b < a; ++b) {
                const unsigned r = a % b;
                if (!r) continue;
                const auto [p, q] = pairs[index(b, r)];
                if (p) pairs[index(a, b)] = {static_cast<unsigned char>(b - q),
                                              static_cast<unsigned char>(a - p - q * (a / b))};
            }
        }
    }
};
inline constexpr BezoutTable bezout{};

// a ≡ -u*x, b ≡ v*x (mod m)。係数の絶対値は m 以下。逆元がなければ m。
constexpr unsigned inverse(unsigned x, unsigned m) {
    if (!x) return m == 1 ? 0 : m;
    unsigned a = m, b = x, u = 0, v = 1;
    while (a >= BezoutTable::limit && b > 1) {
        u += a / b * v;
        a %= b;
        if (a <= 1) return a ? m - u : m;
        v += b / a * u;
        b %= a;
    }
    if (b <= 1) return b ? v : m;
    const auto [p, q] = bezout.pairs[BezoutTable::index(a, b)];
    // a*v + b*u = m、p <= b、q < a より u*p + v*q <= m。
    return m - (u * p + v * q);
}

template<class Policy>
class Number : public Policy {
    unsigned v = 0;
    static constexpr unsigned modulus() { return unsigned(Policy::mod()); }

public:
    using mint = Number;
    constexpr Number() = default;
    template<class T, std::enable_if_t<integer<T>, int> = 0>
    constexpr Number(T x) : v(Policy::normalize(x)) {}

    // 0 <= x < mod() が保証されている場合だけ使う。
    static constexpr Number raw(int x) {
        Number a;
        a.v = unsigned(x);
        return a;
    }
    constexpr unsigned val() const { return v; }

    constexpr Number& operator++() {
        if (++v == modulus()) v = 0;
        return *this;
    }
    constexpr Number& operator--() {
        if (!v) v = modulus();
        --v;
        return *this;
    }
    constexpr Number operator++(int) { auto x = *this; ++*this; return x; }
    constexpr Number operator--(int) { auto x = *this; --*this; return x; }
    constexpr Number& operator+=(const Number& b) {
        v += b.v;
        if (v >= modulus()) v -= modulus();
        return *this;
    }
    constexpr Number& operator-=(const Number& b) {
        v -= b.v;
        if (v >= modulus()) v += modulus();
        return *this;
    }
    constexpr Number& operator*=(const Number& b) {
        v = Policy::reduce(U64(v) * b.v);
        return *this;
    }
    constexpr Number& operator/=(const Number& b) { return *this *= b.inv(); }
    constexpr Number operator+() const { return *this; }
    constexpr Number operator-() const { return raw(v ? modulus() - v : 0); }
    friend constexpr Number operator+(Number a, const Number& b) { return a += b; }
    friend constexpr Number operator-(Number a, const Number& b) { return a -= b; }
    friend constexpr Number operator*(Number a, const Number& b) { return a *= b; }
    friend constexpr Number operator/(Number a, const Number& b) { return a /= b; }
    friend constexpr bool operator==(Number a, Number b) { return a.v == b.v; }
    friend constexpr bool operator!=(Number a, Number b) { return a.v != b.v; }

    constexpr std::optional<Number> try_inv() const {
        const unsigned r = inverse(v, modulus());
        if (r == modulus()) return std::nullopt;
        return raw(r);
    }
    constexpr Number inv() const {
        const unsigned r = inverse(v, modulus());
        assert(r != modulus());
        return raw(r);
    }
    template<class T, std::enable_if_t<integer<T>, int> = 0>
    constexpr Number pow(T n) const {
        using U = std::conditional_t<(sizeof(T) > 8), U128, U64>;
        U e = U(n);
        unsigned x = v, result = 1;
        if constexpr (is_signed<T>) {
            if (n < 0) {
                x = inv().v;
                e = -e;
            }
        }
        // [0, 2m) 同士の積も 64 bit に収まるので補正は最後に 1 回だけ。
        const unsigned m = modulus();
        const U64 im = Policy::reciprocal;
        const auto mul = [=](U64 a, unsigned b) {
            const U64 z = a * b;
            return unsigned(z) - unsigned(U128(z) * im >> 64) * m;
        };
        while (e) {
            const unsigned y = mul(x, result);
            result = (e & 1) ? y : result;
            x = mul(x, x);
            e >>= 1;
        }
        return raw(result >= m ? result - m : result);
    }

    friend std::ostream& operator<<(std::ostream& os, Number a) { return os << a.v; }
    friend std::istream& operator>>(std::istream& is, Number& a) {
        std::string s;
        if (!(is >> s)) return is;
        const bool neg = s[0] == '-';
        std::size_t i = neg || s[0] == '+';
        if (i == s.size()) {
            is.setstate(std::ios::failbit);
            return is;
        }
        // 9 桁ずつまとめれば mod() が最大でも 64 bit 以内。
        U64 r = 0;
        for (std::size_t left = (s.size() - i - 1) % 9 + 1; i < s.size(); ++i) {
            const unsigned digit = unsigned(s[i] - '0');
            if (digit > 9) {
                is.setstate(std::ios::failbit);
                return is;
            }
            r = r * 10 + digit;
            if (!--left) {
                r = Policy::reduce(r);
                left = 9;
            }
        }
        a = raw(neg && r ? modulus() - r : r);
        return is;
    }
};
} // namespace detail

template<int M> using static_modint = detail::Number<detail::Fixed<M>>;
template<int Id> using dynamic_modint = detail::Number<detail::Runtime<Id>>;
using modint998244353 = static_modint<998244353>;
using modint1000000007 = static_modint<1000000007>;
using modint = dynamic_modint<-1>;
} // namespace modular

template<int M> using StaticModInt = modular::static_modint<M>;
template<int Id = -1> using DynamicModInt = modular::dynamic_modint<Id>;
using ModInt998244353 = modular::modint998244353;
using ModInt1000000007 = modular::modint1000000007;
using ModInt = modular::modint;

namespace modular::detail {
template<class Mint, class Sequence>
void batch_scalar(const Sequence& a, Mint* b, std::size_t n) {
    // 6 本の累積積を独立に進め、長い乗算の依存を切る。端数も独立に処理する。
    constexpr std::size_t width = 6;
    if (n < width) {
        b[0] = a[0];
        for (std::size_t j = 1; j < n; ++j) b[j] = b[j - 1] * a[j];
        auto inv = b[n - 1].inv();
        for (std::size_t j = n; j-- > 1;) {
            b[j] = b[j - 1] * inv;
            inv *= a[j];
        }
        b[0] = inv;
        return;
    }
    Mint p[width], q[width];
    for (std::size_t j = 0; j < width; ++j) p[j] = a[j];
    std::size_t i = width;
    for (; i + width <= n; i += width) {
        for (std::size_t j = 0; j < width; ++j) {
            b[i + j] = p[j];
            p[j] *= a[i + j];
        }
    }
    for (std::size_t j = 0; j < n - i; ++j) {
        b[i + j] = p[j];
        p[j] *= a[i + j];
    }
    // 6 列の総積を 3 段でまとめ、逆順にたどって各列の逆元を復元する。
    const Mint u = p[0] * p[1], v = p[2] * p[3], w = p[4] * p[5];
    const Mint t = u * v, inv = (t * w).inv();
    const Mint it = inv * w, iw = inv * t;
    const Mint iu = it * v, iv = it * u;
    q[0] = iu * p[1]; q[1] = iu * p[0];
    q[2] = iv * p[3]; q[3] = iv * p[2];
    q[4] = iw * p[5]; q[5] = iw * p[4];
    for (std::size_t j = 0; j < n - i; ++j) {
        b[i + j] *= q[j];
        q[j] *= a[i + j];
    }
    while (i > width) {
        i -= width;
        for (std::size_t j = 0; j < width; ++j) {
            b[i + j] *= q[j];
            q[j] *= a[i + j];
        }
    }
    for (std::size_t j = 0; j < width; ++j) b[j] = q[j];
}

#ifdef MODINT_USE_AVX2
template<class T> inline constexpr bool native = false;
template<class P> inline constexpr bool native<Number<P>> = true;

// 奇数法に対する 8 要素同時の Montgomery 積。片方が m 未満なら
// t < 2m^2 < 2^32 m で、補正を足しても 64 bit に収まり結果は 2m 未満。
struct BatchMul {
    using V = __m256i;
    V m, neg_inv;
    __attribute__((target("avx2"), always_inline))
    static BatchMul make(unsigned mod) {
        unsigned inv = mod;
        for (int i = 0; i < 4; ++i) inv *= 2 - mod * inv;
        return {_mm256_set1_epi32(mod), _mm256_set1_epi32(-inv)};
    }
    __attribute__((target("avx2"), always_inline))
    V mul(V a, V b) const {
        V x = _mm256_mul_epu32(a, b);
        V y = _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32));
        x = _mm256_add_epi64(x, _mm256_mul_epu32(_mm256_mul_epu32(x, neg_inv), m));
        y = _mm256_add_epi64(y, _mm256_mul_epu32(_mm256_mul_epu32(y, neg_inv), m));
        return _mm256_blend_epi32(_mm256_srli_epi64(x, 32), y, 0xaa);
    }
    // 4 個を 64 bit 幅で保持する場合。返り値は各レーンの下位 32 bit。
    __attribute__((target("avx2"), always_inline))
    V mul4(V a, V b) const {
        V x = _mm256_mul_epu32(a, b);
        V t = _mm256_mul_epu32(_mm256_mul_epu32(x, neg_inv), m);
        return _mm256_srli_epi64(_mm256_add_epi64(x, t), 32);
    }
    __attribute__((target("avx2"), always_inline))
    static V widen(const void* p) {
        __m128i x;
        __builtin_memcpy(&x, p, sizeof(x));
        return _mm256_cvtepu32_epi64(x);
    }
    __attribute__((target("avx2"), always_inline))
    static V load(const void* p) {
        V x;
        __builtin_memcpy(&x, p, sizeof(x));
        return x;
    }
    __attribute__((target("avx2"), always_inline))
    V norm(V x) const {
        return _mm256_min_epu32(x, _mm256_sub_epi32(x, m));
    }
    __attribute__((target("avx2"), always_inline))
    void store(void* p, V x) const {
        x = norm(x);
        __builtin_memcpy(p, &x, sizeof(x));
    }
};

template<class Mint>
__attribute__((target("avx2")))
void batch_avx2(const Mint* a, Mint* b, std::size_t n) {
    static_assert(sizeof(Mint) == 4 && std::is_trivially_copyable_v<Mint>);
    const BatchMul op = BatchMul::make(Mint::mod());
    constexpr int chains = 4, step = chains * 8;
    const std::size_t end = n / step * step, cut = n / 8 * 8;
    __m256i p[chains];
    for (int j = 0; j < chains; ++j) p[j] = op.load(a + 8 * j);
    for (std::size_t i = step; i < end; i += step) {
        for (int j = 0; j < chains; ++j) {
            op.store(b + i + 8 * j, p[j]);
            p[j] = op.mul(p[j], op.load(a + i + 8 * j));
        }
    }
    for (std::size_t i = end, j = 0; i < cut; i += 8, ++j) {
        op.store(b + i, p[j]);
        p[j] = op.mul(p[j], op.load(a + i));
    }

    // 4 本の列の総積を 8 要素にまとめる。端数を合わせてもスカラー処理は 15 個以下。
    // 積どうしを掛ける前に正規化しておき、復元時も片方を m 未満に保つ。
    for (auto& x : p) x = op.norm(x);
    const auto u = op.norm(op.mul(p[0], p[1])), v = op.norm(op.mul(p[2], p[3]));
    Mint last[16], q[16];
    op.store(last, op.mul(u, v));
    for (std::size_t i = cut; i < n; ++i) last[8 + i - cut] = a[i];
    batch_scalar(last, q, 8 + n - cut);
    for (std::size_t i = cut; i < n; ++i) b[i] = q[8 + i - cut];

    // 積をまとめたのと逆順に各列の逆元を復元する。
    const auto inv = op.load(q);
    const auto iu = op.mul(inv, v), iv = op.mul(inv, u);
    const auto x0 = p[0], x2 = p[2];
    p[0] = op.mul(iu, p[1]);
    p[1] = op.mul(iu, x0);
    p[2] = op.mul(iv, p[3]);
    p[3] = op.mul(iv, x2);

    for (std::size_t i = end, j = 0; i < cut; i += 8, ++j) {
        op.store(b + i, op.mul(p[j], op.load(b + i)));
        p[j] = op.mul(p[j], op.load(a + i));
    }
    // P' = P*x/R に対し、P/P'/R = 1/x, x/P'/R = 1/P。R への変換は不要。
    for (std::size_t i = end; i > step;) {
        i -= step;
        for (int j = 0; j < chains; ++j) {
            const auto pos = i + 8 * j;
            op.store(b + pos, op.mul(p[j], op.load(b + pos)));
            p[j] = op.mul(p[j], op.load(a + pos));
        }
    }
    for (int j = 0; j < chains; ++j) op.store(b + 8 * j, p[j]);
}

// 奇数法 m < 2^30、0 <= n <= m、1,...,n-1 が可逆。g[0] は変更しない。
template<class Mint>
__attribute__((target("avx2")))
void inverse_sequence_avx2(Mint* g, int n) {
    static_assert(sizeof(Mint) == 4 && std::is_trivially_copyable_v<Mint>);
    if (n <= 1) return;
    using V = __m256i;
    constexpr int chains = 4, step = 8 * chains;
    const BatchMul op = BatchMul::make(Mint::mod());
    // 偶数の復元に使う範囲を先に作る。区間幅は処理済みの項数を超えない。
    Mint a[step];
    int l = n - 1 < step ? n : step + 1;
    for (int i = 1; i < l; ++i) a[i - 1] = Mint::raw(i);
    batch_scalar(a, g + 1, l - 1);
    // 両因子とも 2m 未満なら積が 2^32 m 未満なので、途中の補正を省ける。
    // P の初期値を R とすると、P' = P*x/R から後退時に P/P'/R = 1/x。
    const V one = _mm256_set1_epi64x(Mint(1ULL << 32).val());
    while (n - l >= step) {
        // 各区間の先頭は奇数で、区間幅は step の正の倍数。
        int len = l - 1 < 4096 ? l - 1 : 4096;
        if (len > n - l) len = (n - l) / step * step;
        V seq = _mm256_add_epi32(_mm256_set1_epi32(l), _mm256_setr_epi32(0, 0, 2, 0, 4, 0, 6, 0));
        V p[chains];
        for (int j = 0; j < chains; ++j) p[j] = one;
        // 奇数だけの累積積を出力領域に一時保存する。
        for (int i = 0; i < len; i += step) {
            #pragma GCC unroll 4
            for (int j = 0; j < chains; ++j) {
                __builtin_memcpy(static_cast<void*>(g + l + i + 8 * j), &p[j], sizeof(V));
                p[j] = op.mul4(p[j], _mm256_add_epi32(seq, _mm256_set1_epi32(8 * j)));
            }
            seq = _mm256_add_epi32(seq, _mm256_set1_epi32(step));
        }
        Mint q[step / 2];
        for (int j = 0; j < chains; ++j) {
            unsigned u[8];
            op.store(u, p[j]);
            for (int k = 0; k < 4; ++k) a[4 * j + k] = Mint::raw(u[2 * k]);
        }
        batch_scalar(a, q, step / 2);
        for (int j = 0; j < chains; ++j)
            p[j] = BatchMul::widen(q + 4 * j);
        // 奇数の逆元と 1/(2k)=(1/k)/2 をまとめて書き込む。
        for (int i = len - step; i >= 0; i -= step) {
            seq = _mm256_sub_epi32(seq, _mm256_set1_epi32(step));
            #pragma GCC unroll 4
            for (int j = 0; j < chains; ++j) {
                int pos = l + i + 8 * j;
                V odd = op.mul4(p[j], BatchMul::load(g + pos));
                p[j] = op.mul4(p[j], _mm256_add_epi32(seq, _mm256_set1_epi32(8 * j)));
                V x = BatchMul::widen(g + pos / 2 + 1);
                V mask = _mm256_srai_epi32(_mm256_slli_epi32(x, 31), 31);
                V even = _mm256_slli_epi64(_mm256_add_epi32(x, _mm256_and_si256(mask, op.m)), 31);
                op.store(g + pos, _mm256_or_si256(odd, even));
            }
        }
        l += len;
    }
    for (int i = l; i < n; ++i) a[i - l] = Mint::raw(i);
    if (l < n) batch_scalar(a, g + l, n - l);
}
#endif
} // namespace modular::detail

// 全要素が可逆な列を、逆元計算 1 回と O(n) 回の乗算で処理する。
template<class Mint>
std::vector<Mint> batch_inv(const std::vector<Mint>& a) {
    const std::size_t n = a.size();
    if (!n) return {};
    std::vector<Mint> b(n);
#ifdef MODINT_USE_AVX2
    if constexpr (modular::detail::native<Mint>) {
        if (n >= 64 && (Mint::mod() & 1) && __builtin_cpu_supports("avx2")) {
            modular::detail::batch_avx2(a.data(), b.data(), n);
            return b;
        }
    }
#endif
    modular::detail::batch_scalar(a.data(), b.data(), n);
    return b;
}

// t[0] = 0、t[i] = 1/i (1 <= i <= n)。1,...,n の全てが可逆なときだけ使う。
template<class Mint>
std::vector<Mint> inverse_table(int n) {
    assert(0 <= n && n < Mint::mod());
    std::vector<Mint> t(std::size_t(n) + 1);
    if (!n) return t;
#ifdef MODINT_USE_AVX2
    if constexpr (modular::detail::native<Mint>) {
        if (n >= 512 && Mint::mod() < (1 << 30) && (Mint::mod() & 1) &&
            __builtin_cpu_supports("avx2")) {
            modular::detail::inverse_sequence_avx2(t.data(), n + 1);
            return t;
        }
    }
#endif
    // 入力列 1,...,n は添字から生成し、別の配列を確保しない。
    struct Sequence {
        Mint operator[](std::size_t i) const { return Mint::raw(int(i) + 1); }
    };
    modular::detail::batch_scalar(Sequence{}, t.data() + 1, n);
    return t;
}

#ifdef MODINT_USE_AVX2
#undef MODINT_USE_AVX2
#endif
#endif // ModInt_HPP
