---
title: extended_gcd
documentation_of: //Math/extended_gcd.hpp
---

## 概要

最大公約数と、$ax+by=\gcd(a,b)$ を満たす係数を求めます。$a$ と法 $b$ が互いに素なら、係数 $x$ を法 $b$ で正規化して逆元にできます。

## 使用例

```cpp
#include "Math/extended_gcd.hpp"

long long x, y;
long long g = extended_gcd(3, 11, x, y);  // 1
long long inv = (x % 11 + 11) % 11;       // 4。3 * 4 ≡ 1 (mod 11)。
```

## 仕様

```cpp
long long extended_gcd(long long a, long long b, long long &x, long long &y);
```

$a,b\ge0$ のとき $g=\gcd(a,b)$ を返し、$ax+by=g$ となる係数を `x`, `y` に代入します。二つの出力参照は別の変数を指定します。$b=0$ では $(g,x,y)=(a,1,0)$ です（$a=b=0$ なら $g=0$）。負の入力の結果は符号を正規化しないため、非負の最大公約数が必要な場合は前処理が必要です。係数計算の中間値は `long long` に収まる必要があります。

時間と再帰の追加空間は、ともに $O(1+\log(1+\min(a,b)))$ です。
