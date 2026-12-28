---
title: math
documentation_of: //Math/math.hpp
---

## 概要

負数を含む切り捨て・切り上げ除算、整数の平方根、累乗、2 を底とする対数、整数の $k$ 乗根を求めます。除算の丸め方向を明示したいときは `math::floor`、`math::ceil` を使います。整数の $k$ 乗根は、切り捨てを `math::kth_root_integer`、切り上げを `math::kth_root_integer_ceil` で求めます。どちらも `Math/math.hpp` を読み込むだけで使えます。互換のため、グローバル名 `kth_root_integer`、`kth_root_integer_ceil` も同じ関数を指します。素数判定の `IsPrime` は含まれないので、[is_prime](https://mkr33m.github.io/mkreem_library/Math/is_prime.hpp.html) の専用ヘッダーを読み込んでください。

そのほかの整数関数を、用途別の 7 つの節にまとめています。関数名はすべて `math::` 内で、グローバル名があるのは `kth_root_integer`、`kth_root_integer_ceil` だけです。各節の例は、結果を `assert` で示した短いプログラムです。前提を `assert` で検査するのは一部だけです。たとえば `math::pow` の結果が `ll` に収まるかは検査されません。`uint64_t` を受け取る関数に負の値を渡すと大きな正の値に変換されますが、これも検査されません。呼び出し側で制約を守ってください。検査される前提も、`NDEBUG` を定義すると検査されず、前提を満たさない呼び出しの結果は保証されません。

| 節 | 用途 | 関数 |
| --- | --- | --- |
| 除算・剰余・丸め | 負数を含む商、非負の余り、倍数、最も近い整数への丸め | `floor`、`ceil`、`mod`、`divmod`、`floor_multiple`、`ceil_multiple`、`round_div` |
| 上限付き演算 | 桁あふれなしの上限付き和・積・冪・最小公倍数、積の商 | `add_cap`、`mul_cap`、`pow_cap`、`lcm_cap`、`mul_div_floor`、`mul_div_ceil` |
| 総和と個数 | 区間の和、倍数や合同な整数の個数 | `triangular`、`range_sum`、`arith_sum`、`square_sum`、`count_multiples`、`count_congruent` |
| ビットと 2 の冪 | 最上位・最下位ビット、2 の冪への丸め | `is_pow2`、`pow2_floor`、`pow2_ceil`、`bit_width`、`msb`、`lsb`、`lowbit` |
| 桁と基数 | 桁の数・和、桁の分解・復元・反転、回文 | `digit_count`、`digit_sum`、`digits`、`from_digits`、`reverse_digits`、`is_palindrome` |
| その他の整数関数 | 符号、差、冪の判定、gcd・lcm、XOR | `sgn`、`abs_diff`、`is_kth_power`、`is_cube`、`gcd_all`、`lcm_all`、`xor_prefix`、`xor_range` |
| 冪剰余と逆元 | 法を取った冪、乗法逆元 | `pow_mod`、`inv_mod`、`try_inv_mod` |

## 使用例

```cpp
#include <cassert>
#include <cstdio>
#include "Math/math.hpp"

int main() {
    assert(math::floor(-7, 3) == -3);
    assert(math::ceil(-7, 3) == -2);
    assert(math::sqrt_floor(20) == 4);
    assert(math::sqrt_ceil(20) == 5);
    assert(math::is_square(49) && !math::is_square(-4));
    assert(math::pow(2, 10) == 1024);
    assert(math::log2_floor(20) == 4);
    assert(math::log2_ceil(20) == 5);
    assert(math::log2_floor(0) == -1);
    assert(math::kth_root_integer(80, 3) == 4);
    assert(math::kth_root_integer_ceil(80, 3) == 5);

    const __uint128_t big = __uint128_t(1) << 100;
    std::printf("%llu\n", (unsigned long long)math::sqrt_floor(big));
    std::printf("%lld\n", math::pow(-2, 63));
}
```

出力は次のとおりです。

```
1125899906842624
-9223372036854775808
```

整数 $k$ 乗根の使用例です。切り捨てと切り上げ、$a=0,1$、$k=1$、$k\ge64$、$a=2^{64}-1$ の値を確かめます。リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。

```cpp
#include <cassert>
#include <climits>
#include <cstdint>
#include <cstdio>
#include "Math/math.hpp"

int main() {
    assert(math::kth_root_integer(80, 3) == 4);       // 4^3 <= 80 < 5^3
    assert(math::kth_root_integer_ceil(80, 3) == 5);  // 4^3 < 80 <= 5^3
    assert(math::kth_root_integer_ceil(64, 3) == 4);  // 4^3 = 64 ちょうどなら切り捨てと一致

    assert(math::kth_root_integer(0, 7) == 0 && math::kth_root_integer_ceil(0, 7) == 0);
    assert(math::kth_root_integer(1, 7) == 1 && math::kth_root_integer_ceil(1, 7) == 1);
    assert(math::kth_root_integer(1000, 1) == 1000 && math::kth_root_integer_ceil(1000, 1) == 1000);
    assert(math::kth_root_integer(1000, 64) == 1 && math::kth_root_integer_ceil(1000, 64) == 2);
    assert(math::kth_root_integer(UINT64_MAX, INT_MAX) == 1);
    assert(math::kth_root_integer_ceil(UINT64_MAX, INT_MAX) == 2);

    // 互換用のグローバル名も同じ関数
    assert(kth_root_integer(80, 3) == 4 && kth_root_integer_ceil(80, 3) == 5);

    std::printf("%llu\n", (unsigned long long)math::kth_root_integer(UINT64_MAX, 3));
    std::printf("%llu\n", (unsigned long long)math::kth_root_integer_ceil(UINT64_MAX, 3));
    std::printf("%llu\n", (unsigned long long)math::kth_root_integer_ceil(UINT64_MAX, 2));
}
```

出力は次のとおりです。

```
2642245
2642246
4294967296
```

## 操作早見表

| 操作 | 仕様と制約 | 時間 |
| --- | --- | --- |
| `pow(n, e)` | $n^e$ を `ll` で返します。$e\ge0$ で、結果が `ll` に収まる必要があります。$0^0=1$ です。$e\ge64$ で収まるのは $n=0,1,-1$ だけで、その場合も正しく返します。 | $O(1)$ |
| `floor(x, m)` | 整数 $x,m$（$m>0$）について $\lfloor x/m\rfloor$ を返します。$x$ と $m$ の型が違ってもかまいません。 | $O(1)$ |
| `ceil(x, m)` | 整数 $x,m$（$m>0$）について $\lceil x/m\rceil$ を返します。$x$ と $m$ の型が違ってもかまいません。 | $O(1)$ |
| `sqrt_floor(n)` | $n\ge0$ について $\lfloor\sqrt n\rfloor$ を返します。 | $O(1)$ |
| `sqrt_ceil(n)` | $n\ge0$ について $\lceil\sqrt n\rceil$ を返します。 | $O(1)$ |
| `is_square(n)` | $n$ が平方数か返します。$n<0$ なら `false` です。 | $O(1)$ |
| `log2_floor(n)` | $n\ge0$。$n>0$ なら $\lfloor\log_2 n\rfloor$、$n=0$ なら $-1$ です。 | $O(1)$ |
| `log2_ceil(n)` | $n\ge0$。$n>0$ なら $\lceil\log_2 n\rceil$、$n=0$ なら $-1$ です。 | $O(1)$ |
| `kth_root_integer(a, k)` | `uint64_t` の $a$ と $k\ge1$ について、$x^k\le a$ を満たす最大の非負整数 $x$ です。 | $O(1)$ |
| `kth_root_integer_ceil(a, k)` | `uint64_t` の $a$ と $k\ge1$ について、$x^k\ge a$ を満たす最小の非負整数 $x$ です。 | $O(1)$ |

## 仕様

```cpp
constexpr ll pow(ll n, ll e);
template <typename T> constexpr T floor(const T& x, const T& m);
template <typename T> constexpr T ceil(const T& x, const T& m);
template <int = 0, class X, class M> constexpr auto floor(X x, M m);  // X と M が異なる型のとき
template <int = 0, class X, class M> constexpr auto ceil(X x, M m);   // X と M が異なる型のとき
template <typename T> T sqrt_floor(T n);
template <typename T> T sqrt_ceil(T n);
template <typename T> bool is_square(T n);
constexpr int log2_floor(ll n);
template <typename T> constexpr int log2_floor(T n);  // T は 64 bit の符号なし整数
constexpr int log2_ceil(uint64_t n);
uint64_t kth_root_integer(uint64_t a, int k);
uint64_t kth_root_integer_ceil(uint64_t a, int k);
```

- `floor`、`ceil` は 2 つの引数の型が異なってもかまいません。その場合は型を指定せず、`math::floor(-7, 3LL)`（`long long` の $-3$）のように推論させます。戻り値の型は「除算・剰余・丸め」の節の規則で決まり、同じ型ならその型です。`math::floor<T>(x, m)`、`math::ceil<T>(x, m)` と型 `T` を明示すると、先頭が非型引数の型違い用の宣言は候補から外れ、`const T&` を受け取る宣言になります。従来どおり $x$ と $m$ をどちらも `T` に変換して計算し、結果も `T` です（`math::ceil<int>(-1, 2U)` は `int` の 0）。`T` で表せない値は変換で変わるので、型違いの引数は推論に任せてください。符号なし型も使えます。$m\le0$ は `assert` に失敗します。
- `sqrt_floor`、`sqrt_ceil` は 64 bit 以下の整数に加えて、`__int128_t` と `__uint128_t` でも使えます。負数は `assert` に失敗します。64 bit 以下の整数では `uint64_t` 全域を扱えます。
- `is_square` は内部で `sqrt_floor` を使うので、同じ型が使えます。
- `log2_floor` は従来の `ll` 版に加えて、`unsigned long` など 64 bit の符号なし型も受け取ります。$2^{63}$ 以上でも値を失いません。`log2_ceil` の引数は `uint64_t` です。負の値を渡すと大きな正の値に変換されるので、必ず非負で呼んでください。
- `pow`、`floor`、`ceil`、`log2_floor`、`log2_ceil` は `constexpr` で、`static_assert` の中でも使えます。`sqrt_*`、`is_square`、`kth_root_*` は `constexpr` ではありません。追加した整数関数は、`digits`、`is_kth_power`、`is_cube` 以外が `constexpr` です。
- 平方根の整数部分は、浮動小数点で近似してから整数演算で補正して求めます。128 bit でも誤差で答えが 1 ずれる場合は補正します。
- 追加空間は、「桁と基数」の節の `digits` が返す列を除いて、すべて $O(1)$ です。
- `Math/math.hpp` は `Others/macros.hpp` を読み込みます。`ll` はそこで定義された型です。
- 追加した整数関数は、「除算・剰余・丸め」から「冪剰余と逆元」までの 7 つの節にまとめています。
- 整数 $k$ 乗根の引数と境界値、アルゴリズムは、最後の「整数 k 乗根」の節にまとめています。

## 除算・剰余・丸め

C++ の `/` は商を 0 方向に丸め、`%` は被除数と同じ符号の余りを返します。次の関数は、負の $x$ でも商を切り捨て（または切り上げ）、余りを非負にします。除数 $m$ は正です。

```cpp
#include <cassert>
#include <climits>
#include "Math/math.hpp"

int main() {
    assert(math::mod(-7, 3) == 2);                    // 余りは常に 0 以上
    const auto [q, r] = math::divmod(-7, 3);
    assert(q == -3 && r == 2);                        // -7 = (-3) * 3 + 2

    assert(math::floor(-7, 3LL) == -3);               // 型が違ってもよい（結果は long long）
    assert(math::ceil(-7, 3U) == -2);                 // int と unsigned を混ぜても負の x を正しく扱う
    assert(math::mod(-7, 3U) == 2);

    assert(math::floor_multiple(-7, 3) == -9);        // 3 の倍数への切り捨て
    assert(math::ceil_multiple(-7, 3) == -6);         // 3 の倍数への切り上げ
    assert(math::ceil_multiple(INT_MAX, 2LL) == 2147483648LL);  // long long なので収まる

    assert(math::round_div(7, 3) == 2);               // 2.33... → 2
    assert(math::round_div(7, 2) == 4);               // 3.5 → 4。ちょうど半分は 0 から遠い方
    assert(math::round_div(-7, 2) == -4);             // -3.5 → -4
}
```

| 用途 | 呼び出し | 結果 |
| --- | --- | --- |
| 商の切り捨て・切り上げ | `floor(x, m)`、`ceil(x, m)` | $\lfloor x/m\rfloor$、$\lceil x/m\rceil$ |
| 非負の余り | `mod(x, m)` | $x\equiv r\pmod m$ かつ $0\le r<m$ の $r$ |
| 商と余りを同時に | `divmod(x, m)` | `std::pair<T, T>` の `{q, r}`。$q=\lfloor x/m\rfloor$、$r$ は `mod(x, m)` |
| $m$ の倍数への切り捨て・切り上げ | `floor_multiple(x, m)`、`ceil_multiple(x, m)` | $x$ 以下で最大、$x$ 以上で最小の $m$ の倍数 |
| 最も近い整数への丸め | `round_div(x, m)` | $x/m$ に最も近い整数。ちょうど半分なら 0 から遠い方 |

- $m>0$ が必要で、満たさないと `assert` に失敗します。$x$ は負でもかまいません。
- $x$ と $m$ は 64 bit 以下の整数で、型が違ってもかまいません（`floor`・`ceil` も同じです）。$x$ の型を `X`、$m$ の型を `M` とすると、戻り値の型 $T$ は `std::common_type_t<X, M>` です。ただし `X` が符号付きで共通型が符号なしになる組（`int` と `unsigned`、`long long` と `uint64_t` など）は、負の $x$ を保つため、`sizeof(M) < 8` なら `long long`、8 byte なら `__int128_t` になります。同じ型どうしなら $T$ はその型です。`divmod` の戻り値は `std::pair<T, T>` です。
- `floor_multiple`・`ceil_multiple` は、結果が $T$ に収まらないと `assert` に失敗します。たとえば `ceil_multiple(INT_MAX, 2)` は収まりませんが、`ceil_multiple(INT_MAX, 2LL)` は `long long` なので収まります。
- 時間はどれも $O(1)$ です。$T$ が `__int128_t` のときは 128 bit の除算になります。

## 上限付き演算

結果が上限 `lim` を超えたら `lim` に打ち切る、非負整数の演算です。「積が $10^{18}$ を超えるか」のような判定を、桁あふれなしで行えます。結果が `ll` に収まると分かっている冪は `pow`、超えるかもしれない冪は `pow_cap` を使います。`mul_div_floor`・`mul_div_ceil` は積を 128 bit に広げて、$c$ で割った商を求めます。

```cpp
#include <cassert>
#include <cstdint>
#include "Math/math.hpp"

int main() {
    const std::uint64_t lim = 1000;
    assert(math::add_cap(600, 300, lim) == 900);
    assert(math::add_cap(600, 500, lim) == 1000);     // 1100 は 1000 に打ち切る
    assert(math::mul_cap(30, 40, lim) == 1000);       // 1200 → 1000
    assert(math::mul_cap(1000, 0, lim) == 0);         // 上限に達した値に 0 を掛ければ 0
    assert(math::pow_cap(2, 9, lim) == 512);
    assert(math::pow_cap(2, 10, lim) == 1000);        // 1024 → 1000
    assert(math::pow_cap(0, 0, lim) == 1);            // 0^0 = 1（lim が 0 なら 0）
    assert(math::lcm_cap(40, 60, lim) == 120);
    assert(math::lcm_cap(500, 300, lim) == 1000);     // lcm は 1500

    // 積が 10^18 を超えるか。上限を 10^18 + 1 にして、結果が上限と等しければ超過
    const std::uint64_t cap = 1000000000000000001ULL;
    std::uint64_t prod = 1;
    for (std::uint64_t a : {1000000000ULL, 1000000000ULL, 2ULL}) prod = math::mul_cap(prod, a, cap);
    assert(prod == cap);                              // 2 * 10^18 > 10^18

    // a * b / c。積は 128 bit で計算するので、10^36 でもあふれない
    const std::uint64_t e18 = 1000000000000000000ULL;
    assert(math::mul_div_floor(e18, e18, e18 + 1) == e18 - 1);
    assert(math::mul_div_ceil(e18, e18, e18 + 1) == e18);
    assert(math::mul_div_floor(7, 10, 3) == 23 && math::mul_div_ceil(7, 10, 3) == 24);
}
```

| 用途 | 呼び出し | 結果 | 時間 |
| --- | --- | --- | --- |
| 和 | `add_cap(a, b, lim)` | $\min(a+b,\,\mathrm{lim})$ | $O(1)$ |
| 積 | `mul_cap(a, b, lim)` | $\min(ab,\,\mathrm{lim})$ | $O(1)$ |
| 冪 | `pow_cap(a, e, lim)` | $\min(a^e,\,\mathrm{lim})$。$0^0=1$（`lim` が 0 なら 0） | $O(1)$（繰り返し二乗は高々 6 周） |
| 最小公倍数 | `lcm_cap(a, b, lim)` | $\min(\mathrm{lcm}(a,b),\,\mathrm{lim})$。$a$ か $b$ が 0 なら 0 | $O(\log\min(a,b))$ |
| 積の商の切り捨て | `mul_div_floor(a, b, c)` | $\lfloor ab/c\rfloor$ | $O(1)$ |
| 積の商の切り上げ | `mul_div_ceil(a, b, c)` | $\lceil ab/c\rceil$ | $O(1)$ |

- 引数と戻り値はすべて `uint64_t` です。負の値は大きな値に変換されるので、非負で渡します。途中の値が 64 bit を超えてもかまいません。
- 結果が `lim` に等しいとき、真の値は `lim` 以上です。「$N$ を超えるか」を調べるには、`lim` を $N+1$ にします（ABC169 B は $N=10^{18}$）。`lim` を `UINT64_MAX` にすると飽和演算です。
- `mul_div_floor`・`mul_div_ceil` は $c>0$ で、商が `uint64_t` に収まる必要があります。満たさないと `assert` に失敗します。

## 総和と個数

等差数列などの和と、区間に含まれる倍数の個数を求めます。引数は `ll` で、区間は半開区間 $[l,r)$ です。負の座標も使えます。

```cpp
#include <cassert>
#include "Math/math.hpp"

int main() {
    assert(math::triangular(100) == 5050);            // 0 + 1 + ... + 100
    assert(math::range_sum(3, 8) == 25);              // 3 + 4 + 5 + 6 + 7
    assert(math::range_sum(-3, 3) == -3);             // -3 + -2 + ... + 2
    assert(math::arith_sum(5, 3, 4) == 38);           // 5 + 8 + 11 + 14
    assert(math::square_sum(10) == 385);              // 1^2 + 2^2 + ... + 10^2

    assert(math::count_multiples(1, 11, 3) == 3);     // [1, 11) の 3 の倍数は 3, 6, 9
    assert(math::count_multiples(-5, 5, 5) == 2);     // -5 と 0
    assert(math::count_congruent(-1, 7, 3, 5) == 3);  // x ≡ 5 (mod 3) は -1, 2, 5
}
```

| 用途 | 呼び出し | 結果 |
| --- | --- | --- |
| 三角数 | `triangular(n)` | $0+1+\cdots+n=n(n+1)/2$。$0\le n\le4294967295$ |
| 区間の整数の和 | `range_sum(l, r)` | $l+(l+1)+\cdots+(r-1)$。$l\le r$ |
| 等差数列の和 | `arith_sum(a, d, n)` | 初項 $a$、公差 $d$、項数 $n\ge0$ の和 |
| 平方和 | `square_sum(n)` | $1^2+2^2+\cdots+n^2$。$0\le n\le3024616$ |
| 倍数の個数 | `count_multiples(l, r, m)` | $l\le x<r$ を満たす $m$ の倍数 $x$ の個数。$m>0$ |
| 余りが等しい整数の個数 | `count_congruent(l, r, m, a)` | $l\le x<r$ かつ $x\equiv a\pmod m$ の個数。$m>0$、$a$ の既定値は 0 |

- 和の引数と戻り値は `ll` で、和が `ll` に収まらないと `assert` に失敗します。途中は 128 bit で計算するので、和が収まれば途中であふれません。空の和（`range_sum(l, l)`、`arith_sum(a, d, 0)`）は 0 です。
- `triangular` は $n\le4294967295$、`square_sum` は $n\le3024616$ が和が `ll` に収まる最大です。
- `count_multiples`・`count_congruent` は $l\le r$ と $m>0$ が必要で、個数を `uint64_t` で返します。$l=r$ なら 0 です。`count_congruent` の $a$ は区間の外や負の値でもかまいません。`count_multiples(l, r, m)` は `count_congruent(l, r, m, 0)` と同じ値です。
- 閉区間 $[L,R]$ には、$R+1$ が `ll` に収まるときだけ $r=R+1$ を渡します（ABC334 B は `count_congruent(L, R + 1, M, A)`）。
- $R$ が `LLONG_MAX` のときは $R+1$ があふれるので、$[L,R)$ の個数に、$R$ 自身が条件を満たすか（$R\equiv A\pmod M$ なら 1、違えば 0）を別に判定して足します。`count_congruent(L, R, M, A) + (math::mod(R, M) == math::mod(A, M))` です。`count_multiples` なら $A=0$ とみなします。足した結果が `uint64_t` に収まる必要があり、$L$ が `LLONG_MIN` で $M=1$ だと $2^{64}$ 個になり収まりません。
- 時間はどれも $O(1)$ です。

## ビットと 2 の冪

`uint64_t` の最上位・最下位ビットの位置と、2 の冪を扱います。

```cpp
#include <cassert>
#include <cstdint>
#include "Math/math.hpp"

int main() {
    // 100 = 1100100 (2)
    assert(math::bit_width(100) == 7 && math::msb(100) == 6);
    assert(math::lsb(100) == 2 && math::lowbit(100) == 4);
    assert(math::pow2_floor(100) == 64 && math::pow2_ceil(100) == 128);
    assert(math::is_pow2(64) && !math::is_pow2(96));

    // n = 0 のとき
    assert(math::bit_width(0) == 0 && math::msb(0) == -1 && math::lsb(0) == -1);
    assert(math::lowbit(0) == 0 && math::pow2_floor(0) == 0);
    assert(math::pow2_ceil(0) == 1 && !math::is_pow2(0));

    // 2^64 は表せないので、pow2_ceil は 0 を返す
    assert(math::pow2_ceil(std::uint64_t(1) << 63) == (std::uint64_t(1) << 63));
    assert(math::pow2_ceil((std::uint64_t(1) << 63) + 1) == 0);
}
```

| 用途 | 呼び出し | 結果 | $n=0$ のとき |
| --- | --- | --- | --- |
| 2 の冪か | `is_pow2(n)` | `bool` | `false` |
| $n$ 以下で最大の 2 の冪 | `pow2_floor(n)` | `uint64_t` | 0 |
| $n$ 以上で最小の 2 の冪 | `pow2_ceil(n)` | `uint64_t`。$n>2^{63}$ は $2^{64}$ を表せず 0 | 1 |
| 必要なビット数 | `bit_width(n)` | `int`。$\lfloor\log_2 n\rfloor+1$ | 0 |
| 最上位ビットの位置（0 始まり） | `msb(n)` | `int` | $-1$ |
| 最下位ビットの位置（0 始まり） | `lsb(n)` | `int` | $-1$ |
| 最下位ビットだけを残した値 | `lowbit(n)` | `uint64_t`。`n & -n` と同じ | 0 |

- 引数は `uint64_t` です。負の値は大きな値に変換されるので、非負で渡します。
- `msb(n)` は `log2_floor(n)` と同じ値で、`bit_width(n)` は `msb(n) + 1` です。
- `pow2_ceil(n)` は $n>2^{63}$ でも `assert` に失敗せず、0 を返します。
- 時間はどれも $O(1)$ です。

## 桁と基数

10 進数をはじめ、基数 `base`（2 以上の `int`。省略すると 10）で桁を扱います。桁の列は上位桁が先頭で、$n$ は非負の `uint64_t` です。

```cpp
#include <cassert>
#include <cstdint>
#include <vector>
#include "Math/math.hpp"

int main() {
    assert(math::digit_count(12345) == 5 && math::digit_count(0) == 1);
    assert(math::digit_sum(12345) == 15);
    const std::vector<int> d = math::digits(12345);   // 上位桁が先頭
    assert((d == std::vector<int>{1, 2, 3, 4, 5}));
    assert(math::digits(0) == std::vector<int>{0});   // 0 は {0}
    assert(math::from_digits(d) == 12345);
    assert(math::from_digits({}) == 0);               // 空列は 0
    assert(math::from_digits({0, 1, 0}) == 10);       // 先頭の 0 があってもよい
    assert(math::reverse_digits(12300) == 321);       // 末尾の 0 は消える
    assert(math::is_palindrome(12321) && !math::is_palindrome(12345));

    // 基数を指定する
    assert(math::digit_count(255, 2) == 8);           // 11111111 (2)
    assert(math::digit_sum(255, 16) == 30);           // ff (16) = 15 + 15
    assert(math::digits(100, 5) == std::vector<int>({4, 0, 0}));  // 100 = 4 * 5^2
    assert(math::from_digits({1, 0, 1}, 2) == 5);
    assert(math::is_palindrome(5, 2));                // 101 (2)

    // ABC336 C: N 番目の「全桁が偶数」の数。N - 1 を 5 進数にして、各桁を 2 倍して 10 進数に読み直す
    const std::uint64_t n = 8;
    auto v = math::digits(n - 1, 5);                  // 7 = 12 (5) → {1, 2}
    for (int& x : v) x *= 2;                          // {2, 4}
    assert(math::from_digits(v) == 24);
}
```

| 用途 | 呼び出し | 結果 | 時間 |
| --- | --- | --- | --- |
| 桁数 | `digit_count(n, base)` | `int`。$n=0$ は 1 | `base` が 10 か 2 の冪なら $O(1)$、他は $O(d)$ |
| 桁の和 | `digit_sum(n, base)` | `uint64_t`。`base = 2` なら 1 のビット数 | $O(d)$ |
| 桁に分解 | `digits(n, base)` | `std::vector<int>`。上位桁が先頭で、$n=0$ は `{0}` | $O(d)$（戻り値も $O(d)$） |
| 桁の列から復元 | `from_digits(v, base)` | `uint64_t`。空列は 0 | $O(L)$ |
| 桁を逆順にした数 | `reverse_digits(n, base)` | `uint64_t`。末尾の 0 は消える | $O(d)$ |
| 回文か | `is_palindrome(n, base)` | `bool`。0 は回文 | $O(d)$ |

- `base < 2` は `assert` に失敗します。`digits` の各要素は、0 以上 `base` 未満の `int` です。
- `from_digits(v, base)` は、`std::vector<int>`、`std::array<int, N>`、`{1, 2, 3}` など、範囲 `for` で読める列を受け取ります。各要素は 0 以上 `base` 未満の整数で、文字 `'7'` ではなく値 7 を渡します。
- `from_digits` と `reverse_digits` は、結果が `uint64_t` に収まらないと `assert` に失敗します（`reverse_digits(UINT64_MAX)` など）。10 進数の $n$ が 19 桁以下なら、反転しても収まります。
- `is_palindrome` は、どの基数でも `uint64_t` のどんな $n$ にも使えます。`reverse_digits` と違い、反転した数が `uint64_t` に収まる必要はありません。2 進ではビット反転の専用処理で全体を反転して比べ、反転しても 64 bit に収まります。2 進以外では、下半分の桁だけを反転して比べます。
- $d$ は $n$ の桁数で、64 bit では 2 進で最大 64、10 進で最大 20 です。$L$ は `from_digits` に渡す列の長さです。

## その他の整数関数

符号、差の絶対値、冪の判定、列の gcd・lcm、連続する整数の XOR です。

```cpp
#include <cassert>
#include <climits>
#include <cstdint>
#include <vector>
#include "Math/math.hpp"

int main() {
    assert(math::sgn(-5) == -1 && math::sgn(0) == 0 && math::sgn(7LL) == 1);
    assert(math::abs_diff(3, 10) == 7);
    assert(math::abs_diff(LLONG_MIN, LLONG_MAX) == UINT64_MAX);  // ll の差でもあふれない

    assert(math::is_kth_power(81, 4) && !math::is_kth_power(80, 4));
    assert(math::is_cube(-27) && !math::is_cube(28));            // 負の数は k が奇数のときだけ
    assert(!math::is_kth_power(-81, 4));

    assert(math::gcd_all({12, 18, 30}) == 6);
    assert(math::lcm_all({4, 6, 10}) == 60);
    const std::vector<long long> v = {-12, 18};                  // 負の数は絶対値
    assert(math::gcd_all(v) == 6 && math::lcm_all(v) == 36);
    assert(math::gcd_all(std::vector<int>{}) == 0 && math::lcm_all(std::vector<int>{}) == 1);  // 空列
    assert(math::lcm_all({0, 5}) == 0);                          // 0 を含めば 0

    assert(math::xor_prefix(4) == 4);                            // 0 ^ 1 ^ 2 ^ 3 ^ 4
    assert(math::xor_range(2, 5) == 5);                          // 2 ^ 3 ^ 4（[2, 5)）
}
```

| 用途 | 呼び出し | 結果 | 時間 |
| --- | --- | --- | --- |
| 符号 | `sgn(x)` | `int`。正なら 1、0 なら 0、負なら $-1$ | $O(1)$ |
| 差の絶対値 | `abs_diff(a, b)` | `uint64_t`。$\lvert a-b\rvert$ | $O(1)$ |
| $k$ 乗数か | `is_kth_power(n, k)` | `bool`。$n=x^k$ を満たす整数 $x$ があるか。$k\ge1$ | $O(1)$ |
| 立方数か | `is_cube(n)` | `bool`。`is_kth_power(n, 3)` と同じ | $O(1)$ |
| 列の最大公約数 | `gcd_all(v)` | `uint64_t`。空列は 0 | $O(L\log M)$ |
| 列の最小公倍数 | `lcm_all(v)` | `uint64_t`。空列は 1、0 を含むと 0 | $O(L\log M)$ |
| $0$ から $n$ までの XOR | `xor_prefix(n)` | `uint64_t`。$n$ を含む | $O(1)$ |
| $[l,r)$ の XOR | `xor_range(l, r)` | `uint64_t`。$l\le r$。空区間は 0 | $O(1)$ |

- `sgn(x)` は、`0 < x` と `x < 0` が書ける型ならどれでも使えます。符号なし型では 0 か 1 です。
- `abs_diff(a, b)` の $a,b$ は 64 bit 以下の整数で、符号付きと符号なしを混ぜてもかまいません。符号付きどうし、または符号なしどうしなら $\lvert a-b\rvert$ は必ず `uint64_t` に収まります（`abs_diff(LLONG_MIN, LLONG_MAX)` は $2^{64}-1$）。混ぜるときは、差が `uint64_t` に収まらないと `assert` に失敗します。
- `is_kth_power(n, k)` の $n$ は 64 bit 以下の整数で、負でもかまいません。$n<0$ は $k$ が奇数のときだけ $\lvert n\rvert$ を調べ、偶数なら `false` です。判定は厳密で、内部では整数の $k$ 乗根（`kth_root_integer`）と平方根を使います。
- `gcd_all`・`lcm_all` は、`std::vector` などの範囲 `for` で読める列と、`{a, b, c}` を受け取ります。`{a, b, c}` は全要素が同じ型でなければなりません。要素は 64 bit 以下の整数で、負の数は絶対値として扱い、戻り値は `uint64_t` です。`gcd_all` は空列や 0 だけの列で 0 を返します。`lcm_all` は 0 を含むと、途中の積があふれていても 0 を返します。0 を含まない列では、結果が `uint64_t` に収まらないと `assert` に失敗します。$L$ は列の長さ、$M$ は要素の絶対値の最大です。
- `xor_prefix(n)` だけは $n$ を含む $[0,n]$ で、`xor_range(l, r)` は半開区間 $[l,r)$ です。閉区間 $[L,R]$ の XOR は、$R+1$ が `uint64_t` に収まるとき `xor_range(L, R + 1)` で求めます（ABC121 D）。$R$ が `UINT64_MAX` でも、`math::xor_prefix(R) ^ (L ? math::xor_prefix(L - 1) : 0)` で求まります。`xor_prefix(n)` は $n\bmod4$ が 0, 1, 2, 3 のとき、順に $n$、1、$n+1$、0 です。

## 冪剰余と逆元

$x^n \bmod m$ と、法 $m$ での乗法逆元を求めます。逆元が存在するか分からないときは `try_inv_mod`、存在が保証されているときは `inv_mod` を使います。引数の順は `pow_mod(x, n, m)`、`inv_mod(x, m)`、`try_inv_mod(x, m)` で、$x$ は負でもかまいません。

```cpp
#include <cassert>
#include <climits>
#include <cstdio>
#include <optional>
#include "Math/math.hpp"

int main() {
    assert(math::pow_mod(2, 10, 1000) == 24);         // 1024 mod 1000
    assert(math::pow_mod(-2, 3, 5) == 2);             // -8 mod 5。結果は常に 0 以上
    assert(math::pow_mod(5, 0, 7) == 1);
    assert(math::pow_mod(0, 0, 7) == 1);              // 0^0 = 1
    assert(math::pow_mod(0, 0, 1LL) == 0);            // 法が 1 なら常に 0
    assert(math::pow_mod(2, 63, LLONG_MAX) == 1);     // 法は int を超えてもよい

    assert(math::inv_mod(3, 7) == 5);                 // 3 * 5 = 15 ≡ 1 (mod 7)
    assert(math::inv_mod(-3, 10) == 3);               // 負の x もよい
    assert(math::inv_mod(2, 998244353) == 499122177);
    assert(math::inv_mod(5, 1) == 0);                 // 法が 1 なら 0

    assert(math::try_inv_mod(3, 7) == 5);
    assert(!math::try_inv_mod(4, 6));                 // gcd(4, 6) = 2 なので逆元なし
    assert(!math::try_inv_mod(0, 7));                 // 0 は法が 2 以上なら逆元なし
    assert(math::try_inv_mod(0, 1) == 0);

    std::printf("%lld\n", math::pow_mod(2, 62, 1000000000000000000LL));
    std::printf("%lld\n", math::inv_mod(2, LLONG_MAX));
}
```

出力は次のとおりです。

```
611686018427387904
4611686018427387904
```

| 用途 | 呼び出し | 結果 | 時間 |
| --- | --- | --- | --- |
| 冪剰余 | `pow_mod(x, n, m)` | `ll`。$0$ 以上 $m$ 未満の $x^n \bmod m$ | $O(1+\log(n+1))$ |
| 逆元 | `inv_mod(x, m)` | `ll`。$xy\equiv1\pmod m$ を満たす $0\le y<m$ の $y$ | $O(1+\log m)$ |
| 逆元（なければ `nullopt`） | `try_inv_mod(x, m)` | `std::optional<ll>`。逆元があればその値、なければ `std::nullopt` | $O(1+\log m)$ |

- $x$ は `ll` 全域、$n$ は 0 以上の `ll`、法 $m$ は 1 以上 `LLONG_MAX` 以下の整数です。満たさないと `assert` に失敗します。
- `pow_mod` の $m$ は `int` のほか、`unsigned`、`long long`、`unsigned long long` などの整数型でも渡せます。値が `LLONG_MAX` を超える `unsigned long long` は使えません。戻り値は常に `ll` です。`inv_mod`・`try_inv_mod` の $x,m$ は `ll` です。
- $0^0$ は 1 とみなして $m$ で割った余りを返すので、$m>1$ なら 1 です。$m=1$ のときは結果が常に 0 です。
- `inv_mod` は $\gcd(x,m)=1$ が必要で、満たさないと `assert` に失敗します。$m=1$ のときは互いに素とみなし、0 を返します（`try_inv_mod` も同じで、0 が入った `optional` を返します）。
- `try_inv_mod` は $\gcd(x \bmod m,\,m)\ne1$ のときに `std::nullopt` を返します。$m\ge2$ のとき $x\equiv0\pmod m$ もこの場合です。
- 3 つとも `constexpr` で、追加空間は $O(1)$ です。
- 剰余どうしの積 $ab$（$0\le a,b<m$）を `ll` のまま計算できるのは、$m\le3\times10^9$ 程度のときです。法がそれより大きいときは、`__int128_t` に広げてから積を取ってください。ABC357 D は、等比数列の和 $(r^n-1)/(r-1)$ を、$m=998244353$ で `inv_mod(r - 1, mod)` を掛けて求めます。
- 中国剰余定理と一次合同式 $ax\equiv b\pmod m$ は [crt](https://mkr33m.github.io/mkreem_library/Math/crt.hpp.html)、床和 $\sum_{i=0}^{n-1}\lfloor(ai+b)/m\rfloor$ と余りの和は [floor_sum](https://mkr33m.github.io/mkreem_library/Math/floor_sum.hpp.html) の専用ヘッダーを読み込んでください。`Math/math.hpp` には含まれません。

## 整数 k 乗根

`kth_root_integer(a, k)` は $x^k\le a$ を満たす最大の非負整数 $x$ を、`kth_root_integer_ceil(a, k)` は $x^k\ge a$ を満たす最小の非負整数 $x$ を返します。

### 引数と境界値

- $a$ は $0$ から $2^{64}-1$ までの `uint64_t` 全域、$k$ は 1 以上の `int` です。$k<1$ は `assert` に失敗します。引数は `uint64_t` なので、負の値を渡すと大きな正の値に変換されます。
- 浮動小数点の近似は整数で確かめて補正するので、$a$ が $2^{53}$ を超えても答えは厳密です。
- $k$ は `INT_MAX` のような大きい値でも使えます。
- 時間は $k$ によらず $O(1)$、追加空間も $O(1)$ です。表は定数サイズで、コンパイル時に作られます。
- 切り上げの結果は $a\ge1$ なら $a$ 以下です。$a=2^{64}-1$ でも `uint64_t` に収まります。
- グローバル名 `kth_root_integer`、`kth_root_integer_ceil` は `using` 宣言で `math::` の関数を指すので、同じ関数です。

$a$ や $k$ が次の値のときの結果です。

| 条件 | 切り捨て | 切り上げ |
| --- | --- | --- |
| $a=0$ | $0$ | $0$ |
| $a=1$ | $1$ | $1$ |
| $k=1$ | $a$ | $a$ |
| $k\ge64$ かつ $a\ge2$ | $1$ | $2$ |

上限の $a=2^{64}-1$ では、次のようになります。

| $k$ | 切り捨て | 切り上げ |
| --- | --- | --- |
| $1$ | $2^{64}-1$ | $2^{64}-1$ |
| $2$ | $2^{32}-1$ | $2^{32}$ |
| $3$ | $2642245$ | $2642246$ |
| $64$ 以上 | $1$ | $2$ |

### 切り捨ての方法

$k$ と $a$ に応じて、上から順に最初に当てはまる行の方法を使います。

| 条件 | 近似または探索 | 整数での補正 |
| --- | --- | --- |
| $k=1$ | $a$ をそのまま返す | 不要 |
| $k=2$ | `double` の平方根で近似値 $r$ を得る | $a-r^2$ の符号と大きさから高々 1 |
| $k\ge64$ または $a<2^k$ | 答えは $0$ か $1$ なので `a != 0` を返す | 不要 |
| $k=4,8$ | `double` の平方根を重ねる（$k=4$ は 2 回、$k=8$ は 3 回） | 上限以下で 1 ずつ動かす |
| $k=3,5,6,7$ | 表と多項式（乗算と加減算だけ） | 上限以下で 1 ずつ動かす |
| $9\le k\le63$ | 表を使った二分探索 | 不要（整数の比較だけ） |

$k=2$ は `sqrt_floor` と同じ処理です。

$k=3,5,6,7$ の近似は、$a=2^e s$（$1\le s<2$）と表して $2^{e/k}$ と $s^{1/k}$ の積で求めます。$2^{e/k}$ は $e$ ごとの表から引きます。$s^{1/k}$ は、$s$ の上位 5 bit で選ぶ 16 区間ごとに、区間の中央で Taylor 展開した多項式（$k=3$ は 4 次、$k=5,6,7$ は 3 次）で評価します。表の係数はコンパイル時に Newton 法で作るので、実行時は表引きと乗算・加減算だけです。

$3\le k\le8$ の補正は、近似値を整数 $r$ にしてから、$r^k\le a<(r+1)^k$ となるまで $r$ を 1 ずつ動かします。$r$ は答えの上限 $\lfloor(2^{64}-1)^{1/k}\rfloor$ を超えない範囲に限ります。上限は $k=3$ で $2642245$、$k=4$ で $65535$、$k=5$ で $7131$、$k=6$ で $1625$、$k=7$ で $565$、$k=8$ で $255$ です。累乗は上限以下の整数にしか計算しないので、$2^{64}-1$ 以下に収まり桁あふれしません。

$9\le k\le63$ は $a\ge2^k$ なら答えが $2$ 以上で、$k\ge9$ なら高々 $255$、$k\ge32$ なら高々 $3$ と小さくなります。そこで $k$ を 6 区間に分け、区間ごとに答えが収まる bit 数（8 bit から 2 bit）を決めて、上位 bit から二分探索します。比較は最大 8 回で、$k\ge32$ なら 1 回です。表には $x^k-1$ を入れます。$x^k\le a$ は $x^k-1<a$ と同値で、$2^{64}$ 以上になる累乗は $2^{64}-1$ に飽和させるので、$a=2^{64}-1$ でも採用されません。

### 切り上げの方法

切り捨てを $\text{floor}(a,k)$、切り上げを $\text{ceil}(a,k)$ と書きます。$a\ge1$ のとき、整数 $x$ について $x^k\ge a$ と $x^k>a-1$ は同値です。よって答えは、$x^k\le a-1$ を満たす最大の $x$ の次で、次の式で求まります。

$$\text{ceil}(a,k)=\text{floor}(a-1,k)+1$$

$a=0$ は $0$ を返します。$a-1$ は $a\ge1$ のときだけ計算するので、引き算で桁あふれしません。たとえば $a=64,k=3$ なら $\text{floor}(63,3)+1=3+1=4$ です。
