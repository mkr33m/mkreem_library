---
title: enum_divisors
documentation_of: //Math/enum_divisors.hpp
---

## 概要

正整数 $N$ の正の約数を列挙します。

```cpp
template<typename T>
std::vector<T> enum_divisors(T N);
```

$1\le i\le\sqrt{N}$ で $i$ が約数なら $i$、続けて $N/i$ を追加し、同じ値を二度は加えません。返り値はこの探索順です。`T` は整数型とし、終了判定を含めて試す $i^2$ が `T` への整数昇格後の演算型に収まる必要があります。

時間 $O(\sqrt N)$、出力空間 $O(\tau(N))$、出力以外の追加空間 $O(1)$ です。$\tau(N)$ は正の約数の個数です。
