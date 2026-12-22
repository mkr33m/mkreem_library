---
title: math
documentation_of: //Math/math.hpp
---

## 概要

負数を含む切り捨て・切り上げ除算、整数の平方根、累乗、2 を底とする対数を求めます。除算の丸め方向を明示したいときは `math::floor`、`math::ceil` を使います。整数の $k$ 乗根は [kth_root_integer](https://mkr33m.github.io/mkreem_library/Math/kth_root_integer.hpp.html) の関数を `math::` 付きで再公開しています。素数判定の `IsPrime` は含まれないので、[is_prime](https://mkr33m.github.io/mkreem_library/Math/is_prime.hpp.html) の専用ヘッダーを読み込んでください。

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
