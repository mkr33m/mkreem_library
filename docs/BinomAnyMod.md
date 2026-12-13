---
title: BinomAnyMod
documentation_of: //Math/BinomAnyMod.hpp
---

## 任意の法での二項係数

`BinomAnyMod c(m)` で、法が合成数でも $\binom{n}{k}\bmod m$ を求められます。$m=1$ の答えは常に 0 です。法が素数冪と分かっていれば `BinomPrimePower` を直接使えます。階乗が可逆で $n$ まで前計算できる場合は [Binom の剰余版](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html) で各問い合わせを $O(1)$ にできます。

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

## 操作

`ll` は `long long` です。両クラスとも構築後は内部の表を変更しません。

| 操作 | 戻り値・意味 |
| --- | --- |
| `BinomAnyMod(ll m, int table_limit = 1000000)` | 正の法 $m$ を素数冪に分解し、各表と中国剰余定理の係数を構築 |
| `BinomPrimePower(ll p, int e, int table_limit = 1000000)` | 素数 $p$ と正の整数 $e$ から法 $p^e$ の表を構築 |
| `comb(ll n, ll k)`, `operator()(ll n, ll k)`, `val(ll n, ll k)` | `ll`。$0$ 以上、法未満の二項係数。$k<0$ または $k>n$ なら 0 |
| `mod()` | `ll`。構築時の法 |
| `factorial_valuation(ll n, ll p)` | `ll`。素数 $p$ に対して $n!$ に含まれる $p$ の指数。$O(1+\log_p(n+1))$ 時間 |

## 表のサイズと計算量

素数冪 $q=p^e$ ごとに方式を選び、各素数冪の時間・空間を合計します。$r=\min(k,n-k)$ とします。

| 条件 | 前計算の時間と空間 | 1 回の問い合わせ |
| --- | --- | --- |
| $q$ が `table_limit` 以下 | $O(q)$ | $O(1+\log_p(n+1))$ |
| $q$ が `table_limit` を超える | $O(e)$ | $O(r+\log_p(n+1)+\log q)$ |

上限は素数冪 **ごと** に適用します。表方式では 32 bit の値をおよそ $2q$ 個保存します。`table_limit = 0` で直接計算だけにできます。大きな素数冪で $r$ も大きいと直接計算は遅いため、メモリに収まるなら上限を引き上げてください。

`BinomAnyMod` はこのほかに法の素因数分解と、各素数冪につき $O(\log q)$ の逆元計算を行います。32 bit に収まる部分は試し割り、より大きな部分は Miller–Rabin 法と Pollard の $\rho$ 法を使います。後者の実行時間は法に依存します。`BinomPrimePower` の構築時にも素数判定を行います。

## 計算方法と制約

$n!$ の $p$ の指数は $\sum_{i\ge1}\lfloor n/p^i\rfloor$ です。分子と分母の指数差が $e$ 以上なら答えは 0 です。それ以外では $p$ を取り除いた部分だけを逆元で割り、最後に指数差の分だけ $p$ を掛けます。表方式では $p$ の倍数を除いた積を長さ $q$ の周期に分け、残りを $p$ で割って次の桁に進みます。複数の素数冪で求めた結果は中国剰余定理で合成します。

- 法と引数は符号付き 64 bit に収まる範囲です。法が正でない場合、`table_limit` が負の場合、`BinomPrimePower` の底が素数でない場合や指数が正でない場合は `std::invalid_argument` です。素数冪が範囲を超えると `std::overflow_error` です。
- `factorial_valuation` は $n\ge0$、$p\ge2$ を検査し、それ以外では `std::invalid_argument` を送出します。$p$ の素数性は呼び出し側で保証してください。
