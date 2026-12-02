---
title: bisect
documentation_of: //Algorithm/bisect.hpp
---

## 概要

条件を満たす値と満たさない値の間を二分探索します。整数の境界には `bisect`、実数の近似には `bisect_real` を使います。両方とも最後に条件を満たした側の値を返します。

## 使用例

```cpp
#include "Algorithm/bisect.hpp"

long long ok = 0, ng = 11;
auto k = bisect(ok, ng, [](long long x) { return x * x <= 50; });
// k == 7。ok == 7、ng == 8 に更新される。

double lo = 0, hi = 10;
auto x = bisect_real(lo, hi, [](double d) { return d * d <= 2; });
// x は sqrt(2) の近似値。
```

## 仕様

`f` の真偽は探索区間内で高々一度だけ切り替わるとします。

```cpp
template <typename T, typename F>
T bisect(T& ok, T& ng, const F& f);

template <typename T, typename F>
T bisect_real(T& ok, T& ng, const F& f, int itr = 80);
```

両関数とも `ok`, `ng` を参照経由で更新し、最後の `ok` を返します。初期の `ok` は真側、`ng` は偽側とし、大小順はいずれでも構いません。端点の真偽は関数内で検査しません。

- `bisect` は `bool` を除く整数型向けです。端点の差を `T` で直接計算しないため、型の全範囲を使えます。終了時に $\lvert ok-ng\rvert\le 1$ です。初期の端点間の距離を $D$ とすると時間 $O(\log(D+1))$、追加空間 $O(1)$ です。
- `bisect_real` は浮動小数点型向けです。`itr` は非負で、端点は有限である必要があります。時間 $O(1+\mathrm{itr})$、追加空間 $O(1)$。丸めがなければ残る区間の幅は $D/2^{\mathrm{itr}}$ です。浮動小数点の精度に達すると端点が進まないことがあります。

計算量は `f` の評価を $O(1)$ とします。
