---
title: osa_k
documentation_of: //Math/osa_k.hpp
---

## 概要

上限以下の整数を何度も素因数分解したり、約数列挙したりするときに使います。上限を指定して前計算し、`prime_factorize` または `enum_divisors` を呼びます。

## 使用例

```cpp
#include "Math/osa_k.hpp"

osa_k table(100);
auto factors = table.prime_factorize(60); // {(2,2), (3,1), (5,1)}
auto divisors = table.enum_divisors(60);   // 12 個の正の約数。
```

## コンストラクタと操作

```cpp
osa_k(ll N);
std::vector<std::pair<ll, ll>> prime_factorize(ll N);
void dfs(std::vector<std::pair<ll, ll>>& pf_N, std::vector<ll>& divs_N, ll div = 1, int idx = 0);
std::vector<ll> enum_divisors(ll N);
```

`ll` は `long long` の別名です。前計算上限を $U$ とすると $0\le U<\texttt{INT\_MAX}$ が必要です。時間・空間は $O(U+1)$ です。`prime_factorize` と `enum_divisors` は $1\le N\le U$ とします。

- `prime_factorize(N)` は相異なる素因数と指数の組を、素因数の昇順で返します。$N=1$ なら空です。時間 $O(1+\log N)$、出力空間 $O(1+\omega(N))$ です。
- `dfs` は `pf_N` の添字 `idx` 以降の $(p,e)$ を使い、各指数 $0,\ldots,e$ を選んで `div` に掛けた全値を `divs_N` に追加します。$0\le\mathrm{idx}\le|\mathrm{pf\_N}|$ で各指数は非負かつ `int` の反復に収まる必要があります。各因子を相異なる素数とし、列挙される値と最後に余分に計算する $p^{e+1}$ も `ll` に収めます。
- `enum_divisors(N)` は $N$ の正の約数を未整列の列で返します。$N=1$ なら `{1}` です。時間 $O(1+\log N+\tau(N))$、出力空間 $O(\tau(N))$ です。素因数分解の作業領域は固定長です。

$\omega(N)$ は相異なる素因数の数、$\tau(N)$ は正の約数の数です。`dfs` 単体は残りの指数がすべて正なら追記数に比例する時間です。指数 $0$ も渡す場合は、残りの因子数を $s$、追記数を $D$ として時間上界 $O((s+1)D)$、再帰空間 $O(s+1)$ です。

## アルゴリズム

線形ふるいで奇数の合成数の最小素因数を前計算します。通常の 32 ビット `int` の環境では、表は奇数 1 個につき 16 ビットを使います。素因数 2 はビット演算で取り除き、約数列挙では大きい素因数から順に、既に求めた約数をその素因数倍して追記します。
