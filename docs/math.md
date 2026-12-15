---
title: math
documentation_of: //Math/math.hpp
---

## 概要

負数を含む切り捨て・切り上げ除算や、整数の平方根・累乗を求めます。除算の丸め方向を明示したいときは `math::floor`、`math::ceil` を使います。

## 使用例

```cpp
#include "Math/math.hpp"

auto a = math::floor(-7, 3);   // -3
auto b = math::ceil(-7, 3);    // -2
auto c = math::sqrt_floor(20); // 4
auto d = math::sqrt_ceil(20);  // 5
auto e = math::pow(2, 10);     // 1024
auto f = math::log2_floor(20); // 4
```

## 操作早見表

| 操作 | 仕様と制約 | 時間 |
| --- | --- | --- |
| `pow(N, e)` | $N^e$ を二分累乗で返します。$e\ge0$。$e=0$ なら $1$ です。結果が `ll` に収まる必要があります。 | $O(1+\log(e+1))$ |
| `floor(x, m)` | $m>0$ の整数について $\lfloor x/m\rfloor$ を返します。商と剰余の符号から丸めます。 | $O(1)$ |
| `ceil(x, m)` | $m>0$ の整数について $\lceil x/m\rceil$ を返します。商と剰余の符号から丸めます。 | $O(1)$ |
| `sqrt_floor(N)` | $N\ge0$ の整数について $\lfloor\sqrt N\rfloor$ を返します。浮動小数点の平方根から近似し、整数演算で修正します。修正時は除算で比較し、候補の二乗によるオーバーフローを避けます。 | $O(1+d)$ |
| `sqrt_ceil(N)` | 同じ制約の下で $\lceil\sqrt N\rceil$ を返します。 | $O(1+d)$ |
| `log2_floor(N)` | $N>0$ なら $\lfloor\log_2 N\rfloor$、$N=0$ なら $-1$ です。$N<0$ は想定していません。 | $O(1+\log(N+1))$ |

## 仕様

```cpp
ll pow(ll N, ll e);
template <typename T>
T floor (const T& x, const T& m);
template <typename T>
T ceil (const T& x, const T& m);
template <typename T>
T sqrt_floor(T N);
template <typename T>
T sqrt_ceil(T N);
int log2_floor(ll N);
```

$d$ は浮動小数点から変換した初期候補と正しい切り捨て値の差の絶対値です。すべて追加空間 $O(1)$ です。
