---
title: math
documentation_of: //Math/math.hpp
---

## 概要

整数の累乗、切り捨て・切り上げ除算、整数平方根、二進対数を提供します。宣言は名前空間 `math` に属し、`ll` は `long long` です。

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

| 操作 | 仕様と制約 | 時間 |
| --- | --- | --- |
| `pow(N, e)` | $N^e$ を二分累乗で返します。$e\ge0$。$e=0$ なら $1$ で、最後のループで使わない平方も計算するため、中間値まで `ll` に収めます。 | $O(1+\log(e+1))$ |
| `floor(x, m)` | $m>0$ の整数について $\lfloor x/m\rfloor$ を返します。`x % m + m` と `x - r` が演算型に収まる必要があります。 | $O(1)$ |
| `ceil(x, m)` | $m>0$ の整数について $\lceil x/m\rceil$ を返します。`x + m` と、それに続く `floor` の途中式が収まる必要があります。 | $O(1)$ |
| `sqrt_floor(N)` | $N\ge0$ の整数について $\lfloor\sqrt N\rfloor$ を返します。浮動小数点の平方根から近似し、整数演算で修正します。候補とその次の整数の平方が `ll` に収まる必要があります。 | $O(1+d)$ |
| `sqrt_ceil(N)` | 同じ制約の下で $\lceil\sqrt N\rceil$ を返します。 | $O(1+d)$ |
| `log2_floor(N)` | $N>0$ なら $\lfloor\log_2 N\rfloor$、$N=0$ なら $-1$ です。 | $O(1+\log(N+1))$ |

$d$ は浮動小数点から変換した初期候補と正しい切り捨て値の差の絶対値です。すべて追加空間 $O(1)$ です。
