#ifndef Fraction_HPP
#define Fraction_HPP

#include "FractionCompare.hpp"
#include <cassert>
#include <istream>
#include <numeric>
#include <ostream>
#include <string>
#include <string_view>

// 正の分母を持つ既約分数。例外は無限大 ±1/0 のみ。
template<class T = long long>
class Fraction {
    static_assert(fraction_detail::signed_word<T> && sizeof(T) >= 4,
                  "Fraction needs a 32- or 64-bit signed integer");
    using U = std::make_unsigned_t<T>;
    using W = fraction_detail::Wide<T>;
    static constexpr T low = std::numeric_limits<T>::min();
    static constexpr T high = std::numeric_limits<T>::max();
    T n = 0, d = 1;

    static constexpr U mag(T x) { return fraction_detail::magnitude(x); }
    static constexpr T checked(W x) {
        if (x < low || x > high) throw std::overflow_error("Fraction: result out of range");
        return T(x);
    }

    // 差の絶対値を待たずに末尾の 0 を数える。a,b は異なる奇数で 2^(幅-1) 未満。
    static constexpr void gcd_step(U& a, U& b) {
        U delta = a - b;
        int k = __builtin_ctzll(delta);
        b = std::min(a, b);
        a = std::min(delta, U(0) - delta) >> k;
    }

    static constexpr U gcd(U a, U b) {
        if (a == 1 || b == 1) return 1;
        if (!a || !b) return a | b;
        int shift = __builtin_ctzll(a | b);
        a >>= __builtin_ctzll(a);
        b >>= __builtin_ctzll(b);
        while (a != b) gcd_step(a, b);
        return a << shift;
    }

    // 2 回の gcd の独立な引き算を交互に進める。
    static constexpr std::pair<U, U> cross_gcd(U a, U b, U c, U d) {
        if (a == 1 || b == 1) return {1, gcd(c, d)};
        if (c == 1 || d == 1) return {gcd(a, b), 1};
        int x = __builtin_ctzll(a | b), y = __builtin_ctzll(c | d);
        a >>= __builtin_ctzll(a);
        b >>= __builtin_ctzll(b);
        c >>= __builtin_ctzll(c);
        d >>= __builtin_ctzll(d);
        while (unsigned(a != b) & unsigned(c != d)) {
            gcd_step(a, b);
            gcd_step(c, d);
        }
        while (a != b) gcd_step(a, b);
        while (c != d) gcd_step(c, d);
        return {a << x, c << y};
    }

    static constexpr T divide(T x, U g) {
        if (g == 1) return x;
        if (g > U(high)) return x == 0 ? 0 : -1;
        return x / T(g);
    }

    static constexpr Fraction reduced(W x, W y) {
        if (y < 0) return raw(checked(-x), checked(-y));
        return raw(checked(x), checked(y));
    }

    static constexpr Fraction infinity(int s) {
        if (!s) throw std::domain_error("Fraction: indeterminate value");
        return raw(s < 0 ? -1 : 1, 0);
    }

    constexpr void require_finite() const {
        if (!d) throw std::domain_error("Fraction: expected a finite value");
    }

    template<bool Sub>
    static constexpr Fraction add(Fraction a, Fraction b) {
        if (!a.d || !b.d)
            return infinity((a.d ? 0 : a.n) + (b.d ? 0 : (Sub ? -b.n : b.n)));
        // g で割った後の分母は互いに素。残りの共通因子は g の約数に限る。
        U g = a.d == b.d ? U(a.d) : gcd(a.d, b.d);
        T x = g == 1 ? a.d : (g == U(a.d) ? 1 : T(U(a.d) / g));
        T y = g == 1 ? b.d : (g == U(b.d) ? 1 : T(U(b.d) / g));
        W p = W(a.n) * y + (Sub ? -W(b.n) : W(b.n)) * x;
        if (g == 1) return raw(checked(p), checked(W(x) * b.d));
        U r = p >= low && p <= high ? mag(T(p)) : U((p < 0 ? -p : p) % g);
        if (r > g && (r >> 4) >= g) r %= g;
        U h = gcd(r, g);
        if (h == 1) return raw(checked(p), checked(W(x) * b.d));
        T num = p >= low && p <= high ? T(p) / T(h) : checked(p / T(h));
        return raw(num, checked(W(x) * (U(b.d) / h)));
    }

    template<bool Div>
    static constexpr Fraction multiply(Fraction a, Fraction b) {
        if constexpr (Div) {
            if (!b.d) {
                a.require_finite();
                return {};
            }
            if (!b.n) return infinity(a.sign());
        }
        if (!a.d || !b.d) return infinity(a.sign() * b.sign());
        if (!a.n || !b.n) return {};
        T c = Div ? b.d : b.n, e = Div ? b.n : b.d;
        // 交差する二組だけを先に約分し、逆数が単体では表せない場合にも対応。
        auto [g, h] = cross_gcd(mag(a.n), mag(e), U(a.d), mag(c));
        T p = divide(a.n, g), q = divide(e, g);
        T r = divide(c, h), s = divide(a.d, h);
        return reduced(W(p) * r, W(q) * s);
    }

    template<class A>
    static constexpr T checked_input(A a) {
        if constexpr (std::numeric_limits<A>::digits > std::numeric_limits<T>::digits) {
            if (__int128_t(a) < low || __int128_t(a) > high)
                throw std::overflow_error("Fraction: input out of range");
        }
        return T(a);
    }

public:
    using value_type = T;
    constexpr Fraction() = default;
    template<class A, std::enable_if_t<std::is_integral_v<A> && sizeof(A) <= 8, int> = 0>
    constexpr Fraction(A a) : n(checked_input(a)) {}

    template<class A, class B, std::enable_if_t<std::is_integral_v<A> &&
        std::is_integral_v<B> && sizeof(A) <= 8 && sizeof(B) <= 8, int> = 0>
    constexpr Fraction(A num, B den) : n(checked_input(num)), d(checked_input(den)) {
        if (d == 1) return;
        if (!d) {
            *this = infinity(sign());
            return;
        }
        if (!n) {
            d = 1;
            return;
        }
        U g = gcd(mag(n), mag(d));
        n = divide(n, g);
        d = divide(d, g);
        if (d < 0) {
            n = checked(-W(n));
            d = checked(-W(d));
        }
    }

    // 呼び出し側で既約・正分母（または ±1/0）を保証する。
    static constexpr Fraction raw(T a, T b) {
        assert(b > 0 || (b == 0 && (a == 1 || a == -1)));
        Fraction f;
        f.n = a;
        f.d = b;
        return f;
    }
    static constexpr Fraction inf() { return raw(1, 0); }
    constexpr T num() const { return n; }
    constexpr T den() const { return d; }
    constexpr int sign() const { return (n > 0) - (n < 0); }
    constexpr bool is_finite() const { return d != 0; }
    constexpr bool is_inf() const { return !d; }
    constexpr bool is_integer() const { return d == 1; }

    friend constexpr bool operator==(Fraction a, Fraction b) { return a.n == b.n && a.d == b.d; }
    friend constexpr bool operator!=(Fraction a, Fraction b) { return !(a == b); }
    friend constexpr bool operator<(Fraction a, Fraction b) {
        if (!a.d && !b.d) return a.n < b.n;
        return W(a.n) * b.d < W(b.n) * a.d;
    }
    friend constexpr bool operator>(Fraction a, Fraction b) { return b < a; }
    friend constexpr bool operator<=(Fraction a, Fraction b) { return !(b < a); }
    friend constexpr bool operator>=(Fraction a, Fraction b) { return !(a < b); }
    constexpr Fraction operator+() const { return *this; }
    constexpr Fraction operator-() const { return raw(checked(-W(n)), d); }
    friend constexpr Fraction operator+(Fraction a, Fraction b) { return add<false>(a, b); }
    friend constexpr Fraction operator-(Fraction a, Fraction b) { return add<true>(a, b); }
    friend constexpr Fraction operator*(Fraction a, Fraction b) { return multiply<false>(a, b); }
    friend constexpr Fraction operator/(Fraction a, Fraction b) { return multiply<true>(a, b); }
    constexpr Fraction& operator+=(Fraction b) { return *this = *this + b; }
    constexpr Fraction& operator-=(Fraction b) { return *this = *this - b; }
    constexpr Fraction& operator*=(Fraction b) { return *this = *this * b; }
    constexpr Fraction& operator/=(Fraction b) { return *this = *this / b; }

    constexpr Fraction abs() const { return n < 0 ? -*this : *this; }
    constexpr Fraction inv() const { return reduced(d, n); }
    constexpr Fraction pow(long long e) const {
        Fraction x = e < 0 ? inv() : *this, ans(1);
        // 既約分数の累乗に約分は不要。
        for (auto k = fraction_detail::magnitude(e); k; k >>= 1) {
            if (k & 1) ans = reduced(W(ans.n) * x.n, W(ans.d) * x.d);
            if (k > 1) x = reduced(W(x.n) * x.n, W(x.d) * x.d);
        }
        return ans;
    }

    constexpr T trunc() const { require_finite(); return n / d; }
    constexpr T floor() const { require_finite(); return n / d - (n % d < 0); }
    constexpr T ceil() const { require_finite(); return n / d + (n % d > 0); }
    constexpr T round() const {
        require_finite();
        return n / d + (mag(n % d) * 2 >= U(d) ? sign() : 0);
    }
    template<class Mint>
    constexpr Mint to_mod() const {
        require_finite();
        return Mint(n) / Mint(d);
    }
    explicit constexpr operator long double() const {
        if (d) return static_cast<long double>(n) / d;
        return n * std::numeric_limits<long double>::infinity();
    }
    explicit constexpr operator double() const { return double(static_cast<long double>(*this)); }

    std::vector<T> continued_fraction() const {
        require_finite();
        std::vector<T> out;
        T a = n, b = d;
        while (b) {
            T r = a % b;
            out.push_back(a / b - (r < 0));
            a = b;
            b = r < 0 ? r + b : r;
        }
        return out;
    }

    static Fraction from_continued_fraction(const std::vector<T>& terms) {
        if (terms.empty()) throw std::invalid_argument("Fraction: empty continued fraction");
        T p = 1, q = 0, r = terms[0], s = 1;
        for (std::size_t i = 1; i < terms.size(); ++i) {
            T k = terms[i];
            if (k <= 0) throw std::invalid_argument("Fraction: nonpositive partial quotient");
            T x = checked(W(r) * k + p), y = checked(W(s) * k + q);
            p = r; q = s; r = x; s = y;
        }
        return raw(r, s);
    }

    // 分母が上限以下で最も近い分数。同距離なら分母が小さく、次に値が小さい方。
    // tie_lower なら同距離で常に値が小さい方を選ぶ。
    constexpr Fraction limit_denominator(T max_den, bool tie_lower = false) const {
        require_finite();
        if (max_den < 1) throw std::invalid_argument("Fraction: invalid denominator limit");
        if (d <= max_den) return *this;
        T p = 0, q = 1, r = 1, s = 0;
        T a = n, b = d;
        for (;;) {
            T rem = a % b, k = a / b - (rem < 0);
            W y = W(k) * s + q;
            if (y > max_den) break;
            T x = checked(W(k) * r + p);
            p = r; q = s; r = x; s = T(y);
            a = b;
            b = rem < 0 ? rem + b : rem;
        }
        T k = (max_den - q) / s;
        p = checked(W(k) * r + p);
        q += k * s;
        // 連分数の隣接する候補。各行列式の絶対値は元の分母以下。
        W u = W(n) * q - W(d) * p, v = W(n) * s - W(d) * r;
        W left = (u < 0 ? -u : u) * s, right = (v < 0 ? -v : v) * q;
        if (left == right) {
            if (tie_lower || q == s) return u > 0 ? raw(p, q) : raw(r, s);
            return q < s ? raw(p, q) : raw(r, s);
        }
        if (left < right) return raw(p, q);
        return raw(r, s);
    }

    // 整数、分子/分母、有限小数を浮動小数点を介さずに読む。
    static Fraction parse(std::string_view str) {
        auto integer = [](std::string_view token) -> T {
            bool neg = !token.empty() && token.front() == '-';
            if (neg || (!token.empty() && token.front() == '+')) token.remove_prefix(1);
            if (token.empty()) throw std::invalid_argument("Fraction: missing digits");
            W value = 0;
            for (char c : token) {
                if (c < '0' || c > '9') throw std::invalid_argument("Fraction: not an integer");
                value = value * 10 + (c - '0');
                if (value > W(high) + neg) throw std::overflow_error("Fraction: integer too large");
            }
            return T(neg ? -value : value);
        };
        auto slash = str.find('/');
        if (slash != str.npos) {
            // 不正な箇所が複数あっても、引数の評価順に依存せず左から検査する。
            T a = integer(str.substr(0, slash));
            T b = integer(str.substr(slash + 1));
            return Fraction(a, b);
        }
        auto dot = str.find('.');
        if (dot == str.npos) return Fraction(integer(str));
        auto whole = str.substr(0, dot), digits = str.substr(dot + 1);
        bool neg = !whole.empty() && whole.front() == '-';
        T part = 0;
        if (whole.empty() || whole == "+" || whole == "-") {
            if (digits.empty()) throw std::invalid_argument("Fraction: missing digits");
        } else part = integer(whole);
        while (!digits.empty() && digits.back() == '0') digits.remove_suffix(1);
        if (digits.size() > 18) {
            if (digits.find_first_not_of("0123456789") != digits.npos)
                throw std::invalid_argument("Fraction: not a decimal");
            throw std::overflow_error("Fraction: too many decimal places");
        }
        std::int64_t f = 0, scale = 1;
        for (char c : digits) {
            if (c < '0' || c > '9') throw std::invalid_argument("Fraction: not a decimal");
            f = f * 10 + (c - '0');
            scale *= 10;
        }
        auto g = std::gcd(f, scale);
        if (scale / g > high) throw std::overflow_error("Fraction: denominator too large");
        T den = T(scale / g);
        return raw(checked(W(part) * den + (neg ? -f : f) / g), den);
    }

    friend std::ostream& operator<<(std::ostream& os, Fraction x) {
        os << x.n;
        if (x.d != 1) os << '/' << x.d;
        return os;
    }
    friend std::istream& operator>>(std::istream& is, Fraction& x) {
        std::string token;
        if (!(is >> token)) return is;
        try {
            x = parse(token);
        } catch (const std::logic_error&) {
            is.setstate(std::ios::failbit);
        } catch (const std::overflow_error&) {
            is.setstate(std::ios::failbit);
        }
        return is;
    }
};

#endif // Fraction_HPP
