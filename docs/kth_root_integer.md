---
title: kth_root_integer
documentation_of: //Math/kth_root_integer.hpp
---

## 概要

$x^k\le a$ を満たす最大の非負整数 $x$ を返します。平方根・立方根の切り捨てを整数で厳密に求めたい場面に使えます。

## 使用例

```cpp
#include "Math/kth_root_integer.hpp"

auto x = kth_root_integer(80, 3);  // 4。4^3 <= 80 < 5^3。
auto y = kth_root_integer(81, 2);  // 9
```

## 仕様

```cpp
uint64_t kth_root_integer(uint64_t a, int k);
```

$0\le a<2^{64}$、$k\ge1$（$k<1$ は `assert` に失敗します）。$k=1$ なら `a` を返します。$2\le k<64$ では $x<2^{32}$ を使い、累乗前の割り算でオーバーフローを防ぎます。$k\ge64$ では $a=0$ なら $0$、$a>0$ なら $1$ を返します。

時間は $2\le k<64$ で上界 $O(32k)$、その他は $O(1)$ です。追加空間は $O(1)$ です。
