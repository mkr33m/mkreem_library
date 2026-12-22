---
title: is_prime
documentation_of: //Math/is_prime.hpp
---

## 概要

$N$ 以下の素数を前計算します。`is_prime(x)` で素数判定、`get_primes()` で $N$ 以下の素数の昇順一覧、`count()` でその個数が得られます。

## 使用例

```cpp
#include <cassert>
#include <cstdio>
#include "Math/is_prime.hpp"

int main() {
    const IsPrime sieve(20);
    assert(sieve.limit() == 20);
    assert(sieve.count() == 8);
    assert(sieve.is_prime(17));
    assert(!sieve.is_prime(18));
    assert(!sieve.is_prime(21));  // 範囲外は false
    assert(!sieve.is_prime(-1));

    for (int p : sieve.get_primes()) std::printf("%d ", p);
    std::printf("\n");
}
```

出力は次のとおりです。

```
2 3 5 7 11 13 17 19
```

## 仕様

```cpp
IsPrime(int N);
bool is_prime(int x) const;
int limit() const;
int count() const;
const std::vector<int>& get_primes() const&;
```

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `IsPrime(N)` | $0\le N$ を渡します。$N=0,1$ なら素数は空です。 | $O(N\log\log(N+2))$ |
| `is_prime(x)` | $0\le x\le N$ なら素数かどうかを返します。それ以外（負数を含む）は `false` です。 | $O(1)$ |
| `limit()` | 構築時の $N$ を返します。 | $O(1)$ |
| `count()` | $N$ 以下の素数の個数を返します。 | $O(1)$ |
| `get_primes()` | $N$ 以下の素数の昇順の `const` 参照を返します。 | $O(1)$ |

- `N` が負だと `assert` に失敗します。`NDEBUG` 下では $N=0$ と同じ扱いです。
- `is_prime`、`limit`、`count` は `const` のインスタンスからも呼べます。
- `get_primes()` の参照はインスタンスが生きている間だけ有効です。`IsPrime(20).get_primes()` のように一時オブジェクトから取った参照は使わないでください。
- 空間は $O(N)$ です。ふるい本体は約 $N/30$ バイトで、素数一覧の `std::vector<int>` が別に必要です。

## アルゴリズム

2, 3, 5 のどれでも割り切れない数は、$30$ ごとの区間で見ると余りが $1,7,11,13,17,19,23,29$ の 8 通りだけです。そこで $30i$ から $30i+29$ までの 8 候補を 1 バイトに圧縮します。2, 3, 5 は個別に扱います。

1. $7,11,13$ の倍数を除いた状態は 1001 バイトの周期になるので、その並びを全体に繰り返しコピーして初期化します。
2. 配列を 32768 バイトずつの区間に区切り、$17$ 以上の素数 $p$ について $p$ の倍数を消します。各素数の次の開始位置を持ち越し、同じ区間をキャッシュに載せたままふるいます。
3. 端の余分なビットを消します。8 バイトずつ立っているビットを数えて個数を確定し、素数一覧の領域を 1 回だけ確保して、小さい順に書き込みます。
