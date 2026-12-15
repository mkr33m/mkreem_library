---
title: is_prime
documentation_of: //Math/is_prime.hpp
---

## 概要

$N$ 以下の素数判定を前計算します。`is_prime(x)` で真偽を、`get_primes()` で上限以下の素数一覧を取得できます。

## 使用例

```cpp
#include "Math/is_prime.hpp"

IsPrime sieve(20);
bool prime = sieve.is_prime(17);      // true
bool composite = sieve.is_prime(18);  // false
const auto& primes = sieve.get_primes();
// primes == {2, 3, 5, 7, 11, 13, 17, 19}
```

## 仕様

```cpp
IsPrime(int N);
bool is_prime(int x);
const std::vector<int>& get_primes() const&;
```

`IsPrime(N)` では $N\ge0$ とします。$N=0$ では $0$ が素数でないことだけを記録します。構築時間 $O(N\log\log(N+2))$、空間 $O(N)$ です。

`is_prime(x)` は $0\le x\le N$ のとき素数かを返します。範囲外は検査せず未定義動作です。`const` 付きのインスタンスからは呼べません。`get_primes()` は素数の昇順配列への読み取り専用参照を返します。参照の使用中はインスタンスを保持してください。どちらも $O(1)$ 時間です。

## アルゴリズム

エラトステネスのふるいで、素数の倍数を順に除外します。
