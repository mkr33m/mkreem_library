---
title: quotient_range
documentation_of: //Math/quotient_range.hpp
---

## 概要

$\lfloor N/i\rfloor$ が同じになる範囲をまとめて処理します。戻り値の各要素は `{商, 左端, 右端}` で、両端を含みます。

## 使用例

```cpp
#include "Math/quotient_range.hpp"

long long sum = 0;
for (auto [q, l, r] : quotient_range(10LL)) {
    // 例えば最後は {1, 6, 10}。
    sum += q * (r - l + 1);
}
// sum == 27。i = 1,...,10 について floor(10/i) を足した値。
```

## 仕様

```cpp
template <typename T>
std::vector<std::tuple<T, T, T>> quotient_range(T N);
```

`T` は整数型とし、$N\ge0$ とします。各組は $(p,L,R)$ で、$p=\lfloor N/i\rfloor$ を満たす添字の範囲が閉区間 $[L,R]$ です。$L$ の昇順、すなわち $p$ の降順で返します。$N=0$ なら空です。

次の区間の左端を $\lfloor N/p\rfloor+1$ に飛ばします。最後の区間（$R=N$）では更新しないため、$N$ が型の最大値でもオーバーフローしません。時間・出力空間は $O(1+\sqrt N)$、それ以外の追加空間は $O(1)$ です。
