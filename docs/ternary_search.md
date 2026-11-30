---
title: ternary_search
documentation_of: //Algorithm/ternary_search.hpp
---

## 概要

連続な単峰関数が最小になる付近を探し、点とその点での関数値を返します。最大値を探す場合は `ternary_search<false>` を使います。

## 使用例

```cpp
#include "Algorithm/ternary_search.hpp"

auto [x, value] = ternary_search(0.0, 5.0, [](double t) {
    return (t - 2.0) * (t - 2.0) + 1.0;
});
// x は約 2、value は約 1。
```

## 仕様

探索区間は閉区間 $[L,R]$ です。

```cpp
template <bool get_min = true, class F>
auto ternary_search(auto L, auto R, const F& f);
```

`get_min` が `true` なら最小値、`false` なら最大値を探索します。`L` と `R` には同じ浮動小数点型の有限値を渡し、$L\le R$、`R - L` が有限であるとします。最小化の場合、最小値を取る区間まで狭義減少し、その区間より右で狭義増加する関数が使えます。最大化では増減を逆にします。区間の端が極値でも構いません。

100 回の更新後の左端と、その評価値を `std::pair` で返します。厳密解や関数値の誤差上限は保証しません。整数引数では幅が小さくなると端点が進まないため、離散最適化には使えません。時間は `f` の評価 201 回と定数回の算術で、追加空間は $O(1)$ です。C++20 が必要です。
