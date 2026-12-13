---
title: Binom
documentation_of: //Math/Binom.hpp
---

## 二項係数をどの方法で求めるか

`Math/Binom.hpp` だけで整数版と 2 種類の剰余版を使えます。どの型も `c(n, k)` で $\binom{n}{k}$ を返します。

| 条件 | 選ぶ型・関数 | 戻り値 |
| --- | --- | --- |
| $n\le 66$ で正確な整数を何度も求める | `Binom c(n)` | `long long` |
| 正確な整数を 1 回求める。$n$ が大きくてもよい | `binom_exact(n, k)` または `try_binom_exact(n, k)` | `long long` または `std::optional<long long>` |
| ACL の modint などを使う | `BinomMod<mint> c(n)` | `mint` |
| 法を整数で指定する。64 bit の法も可 | `BinomModLL c(n, m)` | `long long` |
| $n$ が巨大で $k$ または $n-k$ が小さい | `c.comb_large(n, k)` | 各型の値 |
| 小さな素数 $p$ が法で $n\ge p$ | 剰余版の `c.lucas(n, k)` | 各型の値 |
| 階乗が可逆でない、または法が 1 | [BinomAnyMod](https://mkr33m.github.io/mkreem_library/Math/BinomAnyMod.hpp.html) | `long long` |

## 使用例

```cpp
#include <cassert>
#include <atcoder/modint>
#include "Math/Binom.hpp"

int main() {
    const Binom exact(10);
    assert(exact(5, 2) == 10 && exact.val(3, 4) == 0);
    assert(binom_exact(1000000, 2) == 499999500000LL);
    assert(!try_binom_exact(67, 33));

    using mint = atcoder::modint998244353;
    BinomMod<mint> c(10);
    c.ensure(100);
    assert(c.max_n() >= 100 && c.comb(10, 3).val() == 120);
    assert(c.perm(5, 2) == 20 && c.hom(3, 2) == 6);
    assert(c.multinomial({2, 3, 1}) == 60 && c.catalan(4) == 14);
    assert(c.comb_large(1000000000000000000LL, 5) == 846429405);

    const BinomModLL d(0, 7);
    assert(d.lucas(10, 3) == 1);  // 120 mod 7
    assert(d.derangement(4) == 2);
}
```

## 構築と表の管理

`ll` は `long long` の別名です。`Binom()`、`BinomMod<T>()`、`BinomModLL()` はいずれも 0 番目だけ用意します。`BinomModLL` の既定の法は $998244353$ です。従来の引数なし構築で行っていた $10^7$ までの前計算は、必要なら `BinomModLL c(10000000)` と明示します。

| 操作 | 内容 |
| --- | --- |
| `Binom(int n)` | $0\le n\le66$ の Pascal の三角形を構築 |
| `BinomMod<T>(int n = 0)` | 剰余型 `T` で階乗・逆階乗を構築 |
| `BinomModLL(int n = 0, ll mod = 998244353)` | 整数の法で階乗・逆階乗を構築 |
| `ensure(n)` | `void`。少なくとも $n$ まで拡張し、縮小しない |
| `max_n()` | 現在の表の上限を `int` で返す |
| `mod()` | 剰余版の法を `ll` で返す。`T::mod()` がない型では 0 |

全操作は `const` オブジェクトから呼べます。通常の問い合わせは必要に応じて内部の表を伸ばすため、同じオブジェクトを並行して拡張しないでください。表の添字は 0 以上 `INT_MAX` 以下で、実際にメモリに収まることが必要です。

## 基本操作

以下の $R$ は整数版・`BinomModLL` では `ll`、`BinomMod<T>` では `T` です。数の引数は特記しない限り `ll` です。組合せや順列の個数は負の引数や不可能な選び方に対して 0 を返します。空の選択は 1 通りです。

| 操作 | 戻り値・意味 |
| --- | --- |
| `comb(n, k)`, `operator()(n, k)`, `val(int n, int k)` | $R$。$\binom{n}{k}$。`val` は従来の呼び方 |
| `perm(n, k)`, `falling(n, k)` | $R$。下降階乗 $n(n-1)\cdots(n-k+1)$ |
| `rising(n, k)` | $R$。上昇階乗 $n(n+1)\cdots(n+k-1)$ |
| `hom(n, k)` | $R$。$n$ 種類から重複を許して $k$ 個選ぶ。$n>0$ なら $\binom{n+k-1}{k}$ |
| `fact(n)` | $R$。$n!$。$n\ge0$ |
| `inv_fact(n)` | 剰余版。$R$。$(n!)^{-1}$ |
| `inv(n)` | 剰余版。$R$。$n^{-1}$。$n>0$ |
| `inv_comb(n, k)` | 剰余版。$R$。$\binom{n}{k}^{-1}$。$0\le k\le n$ |

剰余版の基本操作は表の構築後 $O(1)$ です。整数版の順列・上昇階乗は $O(k)$、階乗は $O(n)$、それ以外は表の構築後 $O(1)$ です。`hom(0, 0)` は 1、正の $k$ に対する `hom(0, k)` は 0 です。

## 数え上げ

| 操作 | 戻り値・意味 | 時間（表の拡張を除く） |
| --- | --- | --- |
| `multinomial(const std::vector<int>& counts)` | $R$。個数 $a_i$ の多項係数 $(\sum a_i)!/\prod a_i!$ | $O(\mathrm{counts.size()})$ |
| `ballot(a, b)` | $R$。A が $a$ 票、B が $b$ 票で、どの時点でも A の票が B 以上になる開票順 | $O(1)$ |
| `catalan(n)` | $R$。第 $n$ Catalan 数。`ballot(n, n)` と同じ | $O(1)$ |
| `lattice_paths(x, y)` | $R$。右に $x$ 回、上に $y$ 回進む経路数 | $O(1)$ |
| `stars_and_bars(n, k)` | $R$。和が $n$ の非負整数 $k$ 個の順序付きの組。`hom(k, n)` | $O(1)$ |
| `positive_compositions(n, k)` | $R$。和が $n$ の正整数 $k$ 個の順序付きの組 | $O(1)$ |
| `derangement(int n)` | $R$。固定点を持たない順列数。専用の表を拡張 | 計算済みなら $O(1)$ |
| `row(int n)` | `std::vector<R>`。添字 $k=0,\ldots,n$ に $\binom{n}{k}$ | $O(n+1)$ |
| `column(int k, int n)` | `std::vector<R>`。添字 $i=0,\ldots,n$ に $\binom{i}{k}$。先頭の 0 も含む | $O(n+1)$ |

投票問題では $a\ge b$ のとき反射原理で $\binom{a+b}{b}-\binom{a+b}{b-1}$ を求めます。Catalan 数の計算にも $2n$ までの表が必要です。多項係数は総和まで、格子経路は $x+y$ までの表を使います。`row` と `column` は $n<0$ なら空です。完全順列は $D_0=1$、$D_i=iD_{i-1}+(-1)^i$ を使い、最大の $n$ まで合計 $O(n+1)$ 時間・空間です。階乗表の上限には影響せず、合成数の法でも利用できます。

## 巨大な引数

| 操作 | 戻り値・条件 | 時間 |
| --- | --- | --- |
| `comb_large(n, k)` | $R$。$r=\min(k,n-k)$ として剰余版では $r!$ の逆元を使用 | $O(r+1)$ |
| `perm_large(n, k)` | $R$。分子だけを掛ける。階乗表は不要 | $O(k+1)$ |
| `hom_large(n, k)` | $R$。$n>0$ なら `comb_large(n+k-1, k)` | $O(\min(k,n-1)+1)$ |
| `lucas(n, k)` | 剰余版。既知の素数 $p$ を法として各桁の二項係数を掛ける | 表の構築後 $O(1+\log_p(n+1))$ |

`comb_large` と `hom_large` の時間は逆階乗表の拡張を除きます。`lucas` の素数条件は呼び出し側で保証してください。必要な桁まで表を構築し、最大で $p-1$ まで使います。大きな素数で桁が大きい場合はメモリ量に注意してください。

## 制約と境界

- 整数版は $\binom{n}{k}=\binom{n}{n-k}$ を使い、各行の前半だけを保存します。構築は $O((n+1)^2)$ 時間・空間です。表が 66 を超える場合や整数の積が収まらない場合は `std::overflow_error` を送出します。
- `binom_exact(ll n, ll k)` は表を使わず、対称性と 128 bit の途中積で $O(\min(k,n-k)+1)$ 時間、追加空間 $O(1)$ です。結果が収まらない場合、`binom_exact` は `std::overflow_error`、`try_binom_exact` は `std::nullopt` です。どちらも範囲外の選択は値 0 です。
- 剰余版では法 $m>1$、階乗表の上限 $M$ に対し $\gcd(M!,m)=1$ が必要です。素数の法なら $M<m$ です。法が分かる場合は非可逆な範囲への拡張を `std::domain_error` で拒否します。`inv(0)` や範囲外の `inv_comb` も同じ例外です。
- 階乗・逆階乗の初期構築は $O(M+1)$ 時間と逆元計算 1 回、空間 $O(M+1)$ です。既知の法では上限を原則倍増し、最小の素因数の直前で止めます。逐次拡張は合計 $O(M+1)$ の表計算と $O(\log(M+2))$ 回の逆元計算です。`BinomModLL` の逆元は拡張 Euclid 法で $O(\log m)$ です。
- `T` は整数から構築でき、乗算と `inv()` を提供する型です。投票問題には減算、完全順列には加算も必要です。`T::mod()` がない場合は要求された位置までだけ拡張し、可逆性は呼び出し側で保証します。動的 modint の法は構築後に変更しないでください。
- 添字の和が `long long` を超えれば `std::overflow_error`、階乗表の上限が `int` に収まらなければ `std::length_error` です。負の表サイズや負の階乗の引数には `std::invalid_argument` を送出します。
