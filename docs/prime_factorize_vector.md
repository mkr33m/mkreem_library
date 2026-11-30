---
title: prime_factorize_vector
documentation_of: //Math/prime_factorize_vector.hpp
---

## 概要

正整数 $N$ を試し割りで素因数分解します。

```cpp
template<typename T>
std::vector<std::pair<T, int>> prime_factorize_vector(T N);
```

各組は素数とその指数です。素数の昇順で返し、$N=1$ では空です。`T` は整数型とし、終了判定も含めて試す $i^2$ が整数昇格後の演算型に収まり、各指数が `int` に収まる必要があります。

時間 $O(\sqrt N)$、出力空間 $O(\omega(N))$、出力以外の追加空間 $O(1)$ です。$\omega(N)$ は相異なる素因数の数です。
