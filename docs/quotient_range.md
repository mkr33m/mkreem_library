---
title: quotient_range
documentation_of: //Math/quotient_range.hpp
---

## 概要

$i=1,\ldots,N$ に対して $\lfloor N/i\rfloor$ が一定になる最大の区間を列挙します。

```cpp
template <typename T>
std::vector<std::tuple<T, T, T>> quotient_range(T N);
```

`T` は整数型、$N\ge0$ とし、最後の更新で使う $N+1$ が `T` に収まる必要があります。各組は $(p,L,R)$ で、$p=\lfloor N/i\rfloor$ を満たす添字の範囲が閉区間 $[L,R]$ です。$L$ の昇順、すなわち $p$ の降順で返します。$N=0$ なら空です。

次の区間の左端を $\lfloor N/p\rfloor+1$ に飛ばします。時間・出力空間は $O(1+\sqrt N)$、それ以外の追加空間は $O(1)$ です。
