---
title: osa_k
documentation_of: //Math/osa_k.hpp
---

## 概要

上限以下の整数を何度も素因数分解したり、約数列挙したりするときに使います。上限を指定して前計算し、`prime_factorize` または `enum_divisors` を呼びます。素数だけを列挙するには `primes_up_to` を使います。

約数の並びが不要なら、`enum_divisors_unsorted` が使えます。従来の `dfs` と同じ順で返します。

前計算なしで一つの整数だけを分解するなら、64 bit まで扱える [prime_factorize_vector](prime_factorize_vector.hpp.html)、[prime_factorize_map](prime_factorize_map.hpp.html)、[enum_divisors](enum_divisors.hpp.html) が向いています。上限 $U$ の前計算は $O(U)$ なので、$U$ 以下の値を多数問い合わせるときに `osa_k` を使い、少数の問い合わせや値が大きいときは単発用を使います。単発用の `enum_divisors` と `osa_k::enum_divisors` は、どちらも約数を昇順で返します。

## 使用例

```cpp
#include <algorithm>
#include <cassert>
#include <vector>
#include "Math/osa_k.hpp"

int main() {
    osa_k table(100);
    auto factors = table.prime_factorize(60); // 2^2 × 3 × 5
    auto divisors = table.enum_divisors(60);
    assert(factors.size() == 3 && divisors.size() == 12);
    assert(table.primes_up_to(10) == std::vector<int>({2, 3, 5, 7}));

    // enum_divisors は昇順、enum_divisors_unsorted は dfs 順
    assert(table.enum_divisors(12) == std::vector<long long>({1, 2, 3, 4, 6, 12}));
    auto unsorted = table.enum_divisors_unsorted(12);
    assert(unsorted == std::vector<long long>({1, 3, 2, 6, 4, 12}));
    std::sort(unsorted.begin(), unsorted.end());
    assert(unsorted == table.enum_divisors(12));
    assert(table.enum_divisors(1) == std::vector<long long>({1}));
}
```

## コンストラクタと操作

```cpp
osa_k(ll N);
std::vector<int> primes_up_to(int n) const;
std::vector<std::pair<ll, ll>> prime_factorize(ll N);
void dfs(std::vector<std::pair<ll, ll>>& pf_N, std::vector<ll>& divs_N, ll div = 1, int idx = 0);
std::vector<ll> enum_divisors(ll N);
std::vector<ll> enum_divisors_unsorted(ll N);
```

`ll` は `long long` の別名です。前計算上限を $U$ とすると $0\le U$ かつ `INT_MAX` 未満であることが必要です。時間・空間は $O(U+1)$ です。`prime_factorize`、`enum_divisors`、`enum_divisors_unsorted` は $1\le N\le U$ とします。この事前条件は検査しません。違反した呼び出しはサポート外で、停止することも、正しい結果や例外を返すことも保証しません。例えば $N=0$ では内部の 2 を取り除くループが終了せず、$N>U$ では表の範囲外を読む入力がある一方、実装上そうならない入力もあります。結果の有無にかかわらず、この挙動に依存しないでください。

- `primes_up_to(n)` は $0\le n\le U$ のとき、$n$ 以下の素数を昇順に返します。範囲外なら `std::out_of_range` を送出します。これは `primes_up_to` だけの仕様で、他の操作は範囲を検査しないため、同じ例外を期待できません。時間 $O(1+n)$、出力空間は素数の個数に比例します。[約数・倍数変換](divisor_transform.hpp.html) でもこの表を再利用できます。
- `prime_factorize(N)` は相異なる素因数と指数の組を、素因数の昇順で返します。$N=1$ なら空です。時間 $O(1+\log N)$、出力空間 $O(1+\omega(N))$ です。
- `dfs` は `pf_N` の添字 `idx` 以降の $(p,e)$ を使い、各指数 $0,\ldots,e$ を選んで `div` に掛けた全値を `divs_N` に追加します。`idx` は $0$ 以上かつ `pf_N.size()` 以下とし、各指数は非負かつ `int` の反復に収まる必要があります。各因子を相異なる素数とし、列挙される値と最後に余分に計算する $p^{e+1}$ も `ll` に収めます。
- `enum_divisors(N)` は $N$ の正の約数を昇順に返します。重複はなく、平方根は一度だけ入ります。$N=1$ なら `{1}` です。素因数分解後の列挙は $O(\tau(N))$ 時間で、全体では $O(1+\log N+\tau(N))$ です。出力のほかに作業用の配列を使いますが、動的確保するのは高々 1 本で、要素数は最大 $\lfloor\tau(N)/2\rfloor$ です。小さいときは固定長の配列で足り、動的確保しません。
- `enum_divisors_unsorted(N)` は同じ約数を `dfs` と同じ順で返します。$N=12$ なら `{1, 3, 2, 6, 4, 12}` です。$N=1$ なら `{1}` です。素因数分解後の列挙は $O(\tau(N))$ 時間で、出力以外の作業領域は固定長です。順序が不要なときの選択肢です。

$\omega(N)$ は相異なる素因数の数、$\tau(N)$ は正の約数の数です。`dfs` 単体は残りの指数がすべて正なら追記数に比例する時間です。指数 $0$ も渡す場合は、残りの因子数を $s$、追記数を $D$ として時間上界 $O((s+1)D)$、再帰空間 $O(s+1)$ です。

## アルゴリズム

線形ふるいで奇数の合成数の最小素因数を前計算します。通常の 32 ビット `int` の環境では、表は奇数 1 個につき 16 ビットを使います。素因数 2 は、偶数である間 1 ビットずつ右シフトし、そのシフト回数を指数とします。

`enum_divisors` は素因数分解の結果を [約数列の組み立て](detail/divisors.hpp.html) に渡し、約数を昇順に並べます。`enum_divisors_unsorted` は出力配列を最初に確保し、大きい素因数から順に、既に求めた約数をその素因数倍して追記します。並びは `dfs` と同じです。上限・事前条件・`prime_factorize` の素数の昇順・`dfs` の順序は変わりません。
