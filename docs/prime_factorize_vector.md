---
title: prime_factorize_vector
documentation_of: //Math/prime_factorize_vector.hpp
---

## 概要

正整数を素因数分解し、`{素数, 指数}` の列を素数の昇順で返します。全素因数を順に処理したいときに使います。

## 使用例

```cpp
#include "Math/prime_factorize_vector.hpp"

auto p = prime_factorize_vector(60LL);  // (2,2), (3,1), (5,1) の順。
auto [prime, exponent] = p.front();    // 2, 2
```

## 仕様

```cpp
template<typename T>
std::vector<std::pair<T, int>> prime_factorize_vector(T N);
```

各組は素数とその指数です。素数の昇順で返し、$N=1$ では空です。`T` は整数型、$N\ge1$ とし（$N=0$ は `{0, 1}` を返すため不可）、各指数は `int` に収めます。反復条件は残りの値を $N$ として $i\le\lfloor N/i\rfloor$ です。

時間 $O(\sqrt N)$、出力空間 $O(\omega(N))$、出力以外の追加空間 $O(1)$ です。$\omega(N)$ は相異なる素因数の数です。
