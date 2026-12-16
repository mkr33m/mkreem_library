---
title: BinomAnyMod
documentation_of: //Math/BinomAnyMod.hpp
---

## 任意の法での二項係数

`BinomAnyMod c(m)` で、法 $m$ が合成数でも $\binom{n}{k}\bmod m$ を求められます。$n,k$ は `long long` の範囲で、$m=1$ の答えは常に 0 です。法が素数冪 $p^e$ と分かっていれば `BinomPrimePower` を直接使えます。

どれを使うかは法と $n$ の大きさで決めます。

| 条件 | 使うもの |
| --- | --- |
| 法が素数で $n$ が法未満、何度も問い合わせる | [Binom の剰余版](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html)（`BinomMod<mint>`、`BinomModLL`）。表の上限以下なら問い合わせ $O(1)$ |
| 法が素数で $n$ が法以上、法が小さい | Binom の `lucas(n, k)` |
| $n$ が巨大で $r=\min(k,n-k)$ が小さく、$r!$ が法と互いに素（法は素数でも合成数でもよい） | Binom の `comb_large(n, k)`。または `BinomAnyMod` |
| 法が合成数で、$n!$ が法と互いに素でない。$n<m$ でも、$n$ が法の最小の素因数以上なら該当する | `BinomAnyMod c(m)` |
| 法が素数で、$r\ge m$ のため $r!$ も可逆でない | `BinomAnyMod c(m)` |
| 法が $p^e$ と分かっている | `BinomPrimePower c(p, e)` |

合成数の法では、$n<m$ でも $n!$ が可逆とは限りません。例えば $m=12$ なら $n\ge2$ で $n!$ は 12 と互いに素でなくなり、Binom の `comb` は使えません。

`BinomAnyMod` は問い合わせ 1 回が $O(1)$ とは限りません。法の素数冪が大きく、さらに $r=\min(k,n-k)$ も大きいと遅くなります（後述）。

## 使用例

```cpp
#include <cassert>
#include "Math/BinomAnyMod.hpp"

int main() {
    const BinomAnyMod c(8);
    assert(c(6, 2) == 7);        // 15 mod 8
    assert(c.comb(10, 3) == 0);  // 120 mod 8
    assert(c.val(100, 2) == 6);  // 4950 mod 8

    const BinomAnyMod d(12);
    assert(d(10, 2) == 9);       // 45 mod 12
    assert(BinomAnyMod(1)(0, 0) == 0);
    const BinomPrimePower q(3, 2);
    assert(q(6, 2) == 6);        // 15 mod 9
    assert(factorial_valuation(10, 2) == 8);
}
```

$n$ が巨大な場合や、法が 64 bit の場合も同じ書き方です。

```cpp
#include <cassert>
#include "Math/BinomAnyMod.hpp"

int main() {
    // 素数の法で n が巨大。Binom の comb_large と同じ値
    const BinomAnyMod p(998244353);
    assert(p(1000000000000000000LL, 5) == 846429405);

    // 2 つの素数の積（64 bit の法）。表は作らず直接計算する
    const BinomAnyMod pq(1000000007LL * 1000000009LL);
    assert(pq(1000000000000000000LL, 5) == 988142659918905455LL);

    // table_limit = 0 で表を使わない
    const BinomAnyMod direct(720720, 0);
    const BinomAnyMod table(720720);
    assert(direct(100, 50) == table(100, 50));
}
```

## 操作

`ll` は `long long` です。両クラスとも構築後は内部の表を変更せず、`const` オブジェクトから呼べます。

| 操作 | 戻り値・意味 |
| --- | --- |
| `BinomAnyMod(ll m, int table_limit = 1000000)` | 正の法 $m$ を素数冪に分解し、各表と中国剰余定理の係数を構築 |
| `BinomPrimePower(ll p, int e, int table_limit = 1000000)` | 素数 $p$ と正の整数 $e$ から法 $p^e$ の表を構築 |
| `comb(ll n, ll k)`, `operator()(ll n, ll k)`, `val(ll n, ll k)` | `ll`。$0$ 以上、法未満の二項係数。$k<0$ または $k>n$ なら 0 |
| `mod()` | `ll`。構築時の法 |
| `factorial_valuation(ll n, ll p)` | `ll`。素数 $p$ に対して $n!$ に含まれる $p$ の指数。$O(1+\log_p(n+1))$ 時間 |

引数の `table_limit` は素数冪ごとの表の最大サイズです（`table_limit` 以下なら表方式）。`BinomAnyMod` の `val` は `Binom` と違い、引数が `ll` です。

## 表のサイズと計算量

素数冪 $q=p^e$ ごとに方式を選び、各素数冪の時間・空間を合計します。$r=\min(k,n-k)$ とします。

| 条件 | 前計算の時間と空間 | 1 回の問い合わせ |
| --- | --- | --- |
| $q$ が `table_limit` 以下 | $O(q)$ | $O(1+\log_p(n+1))$ |
| $q$ が `table_limit` を超える | $O(e)$ | $O(r+\log_p(n+1)+\log q)$ |

上限は素数冪 **ごと** に適用します。表方式では 32 bit の値をおよそ $2q$ 個保存します。`table_limit = 0` で直接計算だけにできます。大きな素数冪で $r$ も大きいと直接計算は遅いため、メモリに収まるなら上限を引き上げてください。法が複数の素数冪からなるとき、問い合わせは素数冪の個数だけ繰り返します。

`BinomAnyMod` はこのほかに法の素因数分解と、各素数冪につき $O(\log q)$ の逆元計算を行います。法の分解は [prime_factorize_vector](prime_factorize_vector.hpp.html) に共通化しており、64 bit の法まで高速です。素数判定は決定的な Miller–Rabin 法で、因子探索は Pollard の $\rho$ 法を使うため、その時間は法と乱数に依存します。`BinomPrimePower` の構築時にも同じ素数判定を行います。

## 計算方法

$n!$ の $p$ の指数は $\sum_{i\ge1}\lfloor n/p^i\rfloor$ です（Legendre の公式）。法の素数冪を $p^e$ とします。$\binom{n}{k}$ に含まれる $p$ の指数を $v$ とすると

$$v = v_p(n!)-v_p(k!)-v_p((n-k)!)$$

で、$v\ge e$ なら答えは 0 です。それ以外では $p$ を取り除いた部分だけを逆元で割り、最後に $p^v$ を掛けます。表方式では $p$ の倍数を除いた積を長さ $q$ の周期に分け、残りを $p$ で割って次の桁に進みます。複数の素数冪で求めた結果は中国剰余定理で合成します。

## 制約と例外

- 法と引数は符号付き 64 bit に収まる範囲です。素数冪 $p^e$ が範囲を超えると `std::overflow_error` です。
- 法が正でない場合、`table_limit` が負の場合、`BinomPrimePower` の底が素数でない場合や指数が正でない場合は `std::invalid_argument` です。
- `factorial_valuation` は $n\ge0$、$p\ge2$ を検査し、それ以外では `std::invalid_argument` を送出します。$p$ の素数性は呼び出し側で保証してください。
- 階乗が可逆でない範囲でも例外にはならず、正しい値を返します。表の拡張や型の切り替えは不要です。
- 引数が大きく $k$ も大きい場合（例: 素数の法 $10^{18}$ 近くで $k\approx10^{9}$）は、直接計算が $O(r)$ で時間がかかります。
