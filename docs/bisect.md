---
title: bisect
documentation_of: //Algorithm/bisect.hpp
---

## 概要

真偽が高々一度切り替わる区間で、`f` が真となる側の境界を二分探索します。

```cpp
template <typename T, typename F>
T bisect(T& ok, T& ng, const F& f);

template <typename T, typename F>
T bisect_real(T& ok, T& ng, const F& f, int itr = 80);
```

両関数とも `ok`, `ng` を参照経由で更新し、最後の `ok` を返します。初期の `ok` は真側、`ng` は偽側とし、大小順はいずれでも構いません。端点の真偽は関数内で検査しません。

- `bisect` は符号付き整数向けです。差 `ok - ng` とその絶対値が `T` に収まることを前提とします。終了時に $|ok-ng|\le 1$ です。初期の端点間の距離を $D$ とすると時間 $O(\log(D+1))$、追加空間 $O(1)$ です。
- `bisect_real` は浮動小数点型向けです。`itr` は非負で、端点とその和は有限である必要があります。時間 $O(1+\mathrm{itr})$、追加空間 $O(1)$。丸めがなければ残る区間の幅は $D/2^{\mathrm{itr}}$ です。浮動小数点の精度に達すると端点が進まないことがあります。

計算量は `f` の評価を $O(1)$ とします。
