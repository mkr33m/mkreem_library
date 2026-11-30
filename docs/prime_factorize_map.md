---
title: prime_factorize_map
documentation_of: //Math/prime_factorize_map.hpp
---

## 概要

正整数 $N$ を試し割りで素因数分解します。

```cpp
template <typename T>
std::map<T, int> prime_factorize_map(T N);
```

素数をキー、その指数を値とするマップを返します。$N=1$ では空です。`T` は整数型とし、各指数は `int` に収めます。反復条件は残りの値を $N$ として $i\le\lfloor N/i\rfloor$ です。

時間は $O(\sqrt N)$ です。$\omega(N)$ を相異なる素因数の数とするとマップへの挿入は合計 $O(\omega(N)\log(\omega(N)+1))$ で、試し割りの上界に含まれます。出力空間 $O(\omega(N))$、出力以外の追加空間 $O(1)$ です。
