---
title: enum_divisors
documentation_of: //Math/enum_divisors.hpp
---

## 概要

正整数の正の約数をすべて返します。一つの整数を試し割りで処理する用途に使えます。昇順に使う場合は、返り値をソートします。

## 使用例

```cpp
#include <algorithm>
#include "Math/enum_divisors.hpp"

auto divisors = enum_divisors(12);
std::sort(divisors.begin(), divisors.end());
// ソート前は {1, 12, 2, 6, 3, 4}
// ソート後は {1, 2, 3, 4, 6, 12}
```

## 仕様

```cpp
template<typename T>
std::vector<T> enum_divisors(T N);
```

$1\le i\le\sqrt{N}$ で $i$ が約数なら $i$、続けて $N/i$ を追加し、同じ値を二度は加えません。返り値はこの探索順です。`T` は整数型、$N\ge1$ とします（$N\le0$ は空を返します）。反復条件は $i\le\lfloor N/i\rfloor$ です。

時間 $O(\sqrt N)$、出力空間 $O(\tau(N))$、出力以外の追加空間 $O(1)$ です。$\tau(N)$ は正の約数の個数です。
