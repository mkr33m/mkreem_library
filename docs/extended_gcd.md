---
title: extended_gcd
documentation_of: //Math/extended_gcd.hpp
---

## 概要

拡張ユークリッドの互除法で、最大公約数とベズー係数を求めます。

```cpp
long long extended_gcd(long long a, long long b, long long &x, long long &y);
```

$a,b\ge0$ のとき $g=\gcd(a,b)$ を返し、$ax+by=g$ となる係数を `x`, `y` に代入します。二つの出力参照は別の変数を指定します。$b=0$ では $(g,x,y)=(a,1,0)$ です。負の入力の結果は符号を正規化しないため、非負の最大公約数が必要な場合は前処理が必要です。係数計算の中間値は `long long` に収まる必要があります。

時間と再帰の追加空間は、ともに $O(1+\log(1+\min(a,b)))$ です。
