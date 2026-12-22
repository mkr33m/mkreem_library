---
title: math
documentation_of: //Math/math.hpp
---

## 概要

負数を含む切り捨て・切り上げ除算、整数の平方根、累乗、2 を底とする対数、整数の $k$ 乗根を求めます。除算の丸め方向を明示したいときは `math::floor`、`math::ceil` を使います。整数の $k$ 乗根は、切り捨てを `math::kth_root_integer`、切り上げを `math::kth_root_integer_ceil` で求めます。どちらも `Math/math.hpp` を読み込むだけで使えます。互換のため、グローバル名 `kth_root_integer`、`kth_root_integer_ceil` も同じ関数を指します。素数判定の `IsPrime` は含まれないので、[is_prime](https://mkr33m.github.io/mkreem_library/Math/is_prime.hpp.html) の専用ヘッダーを読み込んでください。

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
| `floor(x, m)` | 同じ整数型の $x,m$（$m>0$）について $\lfloor x/m\rfloor$ を返します。 | $O(1)$ |
| `ceil(x, m)` | 同じ整数型の $x,m$（$m>0$）について $\lceil x/m\rceil$ を返します。 | $O(1)$ |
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
template <typename T> T sqrt_floor(T n);
template <typename T> T sqrt_ceil(T n);
template <typename T> bool is_square(T n);
constexpr int log2_floor(ll n);
template <typename T> constexpr int log2_floor(T n);  // T は 64 bit の符号なし整数
constexpr int log2_ceil(uint64_t n);
uint64_t kth_root_integer(uint64_t a, int k);
uint64_t kth_root_integer_ceil(uint64_t a, int k);
```

- `floor`、`ceil` は 2 つの引数が同じ型でなければなりません（`math::floor(-7, 3)` は可、`int` と `long long` の混在は不可）。符号なし型も使えます。$m\le0$ は `assert` に失敗します。
- `sqrt_floor`、`sqrt_ceil` は 64 bit 以下の整数に加えて、`__int128_t` と `__uint128_t` でも使えます。負数は `assert` に失敗します。64 bit 以下の整数では `uint64_t` 全域を扱えます。
- `is_square` は内部で `sqrt_floor` を使うので、同じ型が使えます。
- `log2_floor` は従来の `ll` 版に加えて、`unsigned long` など 64 bit の符号なし型も受け取ります。$2^{63}$ 以上でも値を失いません。`log2_ceil` の引数は `uint64_t` です。負の値を渡すと大きな正の値に変換されるので、必ず非負で呼んでください。
- `pow`、`floor`、`ceil`、`log2_floor`、`log2_ceil` は `constexpr` で、`static_assert` の中でも使えます。`sqrt_*`、`is_square`、`kth_root_*` は `constexpr` ではありません。
- 平方根の整数部分は、浮動小数点で近似してから整数演算で補正して求めます。128 bit でも誤差で答えが 1 ずれる場合は補正します。
- 追加空間はすべて $O(1)$ です。
- `Math/math.hpp` は `Others/macros.hpp` を読み込みます。`ll` はそこで定義された型です。
- 整数 $k$ 乗根の引数と境界値、アルゴリズムは次の節にまとめています。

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
