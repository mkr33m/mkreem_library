---
title: osa_k
documentation_of: //Math/osa_k.hpp
---

## 概要

上限以下の整数を何度も素因数分解したり、約数列挙したりするときに使います。上限を指定して前計算し、`prime_factorize` または `enum_divisors` を呼びます。素数だけを列挙するには `primes_up_to` を使います。

約数の並びが不要なら、`enum_divisors_unsorted` が使えます。従来の `dfs` と同じ順で返します。

問い合わせを繰り返すときは、結果を受け取る `std::vector` を使い回せる `prime_factorize_into`、`enum_divisors_into`、`enum_divisors_unsorted_into` が使えます。出力を上書きし、確保済みの容量に収まれば出力用の再確保をしません。

前計算なしで一つの整数だけを分解するなら、64 bit まで扱える [prime_factorize_vector](prime_factorize_vector.hpp.html)、[prime_factorize_map](prime_factorize_map.hpp.html)、[enum_divisors](enum_divisors.hpp.html) が向いています。上限 $U$ の前計算は $O(U)$ なので、$U$ 以下の値を多数問い合わせるときに `osa_k` を使い、少数の問い合わせや値が大きいときは単発用を使います。単発用の `enum_divisors` と `osa_k::enum_divisors` は、どちらも約数を昇順で返します。

## 使用例

```cpp
#include <algorithm>
#include <cassert>
#include <utility>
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

    // *_into は out を上書きする。ループの外に置いた vector を使い回せる。
    std::vector<std::pair<long long, long long>> pf;
    std::vector<long long> divs;
    table.prime_factorize_into(60, pf);           // (2,2), (3,1), (5,1)
    assert(pf.size() == 3 && pf[0] == std::make_pair(2LL, 2LL));
    for (int n : {12, 1, 60}) {
        table.enum_divisors_into(n, divs);        // 昇順。前回の内容は残らない。
        assert(divs.front() == 1 && divs.back() == n);
    }
    table.enum_divisors_unsorted_into(12, divs);  // dfs 順
    assert(divs == std::vector<long long>({1, 3, 2, 6, 4, 12}));
}
```

## コンストラクタと操作

```cpp
osa_k(ll N);
std::vector<int> primes_up_to(int n) const;
void prime_factorize_into(ll N, std::vector<std::pair<ll, ll>>& out) const;
std::vector<std::pair<ll, ll>> prime_factorize(ll N);
void dfs(std::vector<std::pair<ll, ll>>& pf_N, std::vector<ll>& divs_N, ll div = 1, int idx = 0);
void enum_divisors_into(ll N, std::vector<ll>& out) const;
std::vector<ll> enum_divisors(ll N);
void enum_divisors_unsorted_into(ll N, std::vector<ll>& out) const;
std::vector<ll> enum_divisors_unsorted(ll N);
```

`ll` は `long long` の別名です。前計算上限を $U$ とします。

- 構築: $0\le U<$ `INT_MAX` でなければ `std::length_error` を送出します。時間・空間は $O(U+1)$ です。
- `prime_factorize`、`enum_divisors`、`enum_divisors_unsorted` と、それぞれの `_into` 版: $1\le N\le U$ でなければ `std::out_of_range` を送出します。$U=0$ の表では $N=1$ も範囲外です。
- `primes_up_to(n)`: $0\le n\le U$ でなければ `std::out_of_range` を送出します。
- `dfs` は検査しません。

範囲外で `std::out_of_range` を送出した `_into` は、`out` を変更しません。メモリ確保時の例外については保証しません。

- `primes_up_to(n)` は $n$ 以下の素数を昇順に返します。時間 $O(1+n)$、出力空間は素数の個数に比例します。[約数・倍数変換](divisor_transform.hpp.html) でもこの表を再利用できます。
- `prime_factorize(N)` は相異なる素因数と指数の組を、素因数の昇順で返します。$N=1$ なら空です。時間 $O(1+\log N)$、出力空間 $O(1+\omega(N))$ です。
- `prime_factorize_into(N, out)` は同じ結果で `out` を上書きします。以前の内容は残りません。`out` の容量が素因数の個数以上なら、出力用の再確保はしません。
- `dfs` は `pf_N` の添字 `idx` 以降の $(p,e)$ を使い、各指数 $0,\ldots,e$ を選んで `div` に掛けた全値を `divs_N` に追加します。`divs_N` を空にはしません。`idx` は $0$ 以上かつ `pf_N.size()` 以下とし、各指数は非負とし、実際に生成する積が `ll` に収まる必要があります。範囲の検査はありません。
- `enum_divisors(N)` は $N$ の正の約数を昇順に返します。重複はなく、平方根は一度だけ入ります。$N=1$ なら `{1}` です。素因数分解後の列挙は $O(\tau(N))$ 時間で、全体では $O(1+\log N+\tau(N))$ です。
- `enum_divisors_into(N, out)` は同じ昇順の約数で `out` を上書きします。`out` の容量が $\tau(N)$ 以上なら、出力用の再確保はしません。出力の再利用とは別に、列挙の作業用の配列を使います。要素数は最大 $\lfloor\tau(N)/2\rfloor$ で、$\lfloor\tau(N)/2\rfloor\le256$ なら固定長の配列で足り、動的確保しません。超えるときだけ、その要素数の配列を 1 本動的確保します。
- `enum_divisors_unsorted(N)` は同じ約数を `dfs` と同じ順で返します。$N=12$ なら `{1, 3, 2, 6, 4, 12}` です。$N=1$ なら `{1}` です。素因数分解後の列挙は $O(\tau(N))$ 時間で、出力以外の作業領域は固定長です。順序が不要なときの選択肢です。
- `enum_divisors_unsorted_into(N, out)` は同じ `dfs` 順の約数で `out` を上書きします。`out` の容量が $\tau(N)$ 以上なら、出力用の再確保はしません。

昇順なのは `enum_divisors` 系、`dfs` 順なのは `enum_divisors_unsorted` 系です。昇順と `dfs` 順は異なることがありますが、$N=1$ や素数冪では一致します。順序に依存するときは、`_into` でも使い分けてください。

$\omega(N)$ は相異なる素因数の数、$\tau(N)$ は正の約数の数です。`dfs` 単体は残りの指数がすべて正なら追記数に比例する時間です。指数 $0$ も渡す場合は、残りの因子数を $s$、追記数を $D$ として時間上界 $O((s+1)D)$、再帰空間 $O(s+1)$ です。

## アルゴリズム

線形ふるいで奇数の合成数の最小素因数を前計算します。最小素因数が 3 や 5 の奇合成数は、先にまとめて埋めます。通常の 32 ビット `int` の環境では、表は奇数 1 個につき 16 ビットを使います。素因数 2 の指数は、GCC / Clang では末尾の 0 ビット数を求めて一括で右シフトし、それ以外の処理系では偶数である間 1 ビットずつ右シフトして、そのシフト回数とします。

`enum_divisors` と `enum_divisors_into` は素因数分解の結果を [約数列の組み立て](detail/divisors.hpp.html) に渡し、約数を昇順に並べます。`enum_divisors_unsorted` と `enum_divisors_unsorted_into` は出力を $\tau(N)$ 個にしてから、大きい素因数から順に、既に求めた約数をその素因数倍して後ろに書き足します。並びは `dfs` と同じです。従来の API は、対応する `_into` を呼んで結果を返します。`prime_factorize` の素数の昇順と `dfs` の順序は変わりません。
