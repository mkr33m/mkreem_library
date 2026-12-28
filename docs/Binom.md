---
title: Binom
documentation_of: //Math/Binom.hpp
---

## 二項係数をどの方法で求めるか

`Math/Binom.hpp` だけで、整数版・modint 版・実行時の法の版を使えます。どの型も `c(n, k)` で $\binom{n}{k}$ を返し、$k<0$ または $k>n$ なら 0 です。

| 条件 | 選ぶ型・関数 | 戻り値 |
| --- | --- | --- |
| $n\le 66$ で正確な整数を何度も求める | `Binom c(n)` | `long long` |
| 正確な整数を 1 回求める。$n$ が大きくてもよい | `binom_exact(n, k)` または `try_binom_exact(n, k)` | `long long` または `std::optional<long long>` |
| 法がコンパイル時に決まる modint（[ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) の `ModInt998244353` など） | `BinomMod<mint> c(n)` | `mint` |
| 法を実行時に決める（`ModInt` で `set_mod` 済み、または整数で指定） | `BinomMod<ModInt> c(n)` または `BinomModLL c(n, m)` | `mint` または `long long` |
| 法が 64 bit の整数 | `BinomModLL c(n, m)` | `long long` |
| 整数版で $n$ が巨大、$r=\min(k,n-k)$ が小さい | `Binom` の `c.comb_large(n, k)`（`binom_exact` と同じ） | `long long` |
| 法が既知の剰余版（`BinomMod<mint>`、`BinomModLL`）で $n$ が巨大、$r$ が小さい。法は素数でも合成数でもよい | `c.comb_large(n, k)`。$r!$ が法と互いに素であること | `mint` または `long long` |
| 法が不明な型（`T::mod()` を持たない剰余型）で $n$ が巨大 | `c.comb_large(n, k)`。$r!$ の可逆性は呼び出し側で保証 | `T` |
| 法が小さな素数 $p$ で $n\ge p$ | 法が既知の剰余版の `c.lucas(n, k)` | `mint` または `long long` |
| 法が 1。または必要な階乗が法と互いに素でない（`comb` は $n!$、`comb_large` は $r!$） | [BinomAnyMod](https://mkr33m.github.io/mkreem_library/Math/BinomAnyMod.hpp.html) | `long long` |

剰余版は階乗と逆階乗の表を使います。表の上限（`max_n()`）以下の添字なら各問い合わせは $O(1)$ で、超える問い合わせでは表が自動的に拡張されます。階乗が法と互いに素でない範囲へは拡張できません。`comb` は $n!$ の可逆性が必要で、法が素数なら $n<m$ が条件です。`comb_large` が必要とするのは $r!$ だけなので、$n\ge m$ でも使えます。

## 使用例

```cpp
#include <cassert>
#include "Math/Binom.hpp"
#include "Math/ModInt.hpp"

int main() {
    const Binom exact(10);
    assert(exact(5, 2) == 10 && exact.val(3, 4) == 0);
    assert(binom_exact(1000000, 2) == 499999500000LL);
    assert(!try_binom_exact(67, 33));

    using mint = ModInt998244353;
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

実行時に法が決まる場合は、`set_mod` の後に構築します。法は構築後に変更しないでください。

```cpp
#include <cassert>
#include "Math/Binom.hpp"
#include "Math/ModInt.hpp"

int main() {
    using mint = ModInt;
    mint::set_mod(13);
    const BinomMod<mint> c(12);        // 12! まで前計算（13 は素数なので n <= 12）
    assert(c(12, 6).val() == 1);       // 924 mod 13
    assert(c.inv_comb(4, 2).val() == 11);  // 6^{-1} mod 13

    const BinomModLL d(2, 3);          // 法 3。n >= 3 は Lucas の定理を使う
    assert(d.lucas(4, 1) == 1);        // 4 mod 3
    assert(d.lucas(10, 4) == 0);       // 210 mod 3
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

### 前計算の条件

| 版 | 表 | 条件 |
| --- | --- | --- |
| `Binom` | Pascal の三角形（各行の前半） | $n\le66$。超えると `std::overflow_error` |
| `BinomMod<T>`（`T::mod()` あり） | 階乗・逆階乗 | 法 $m>1$。表の上限 $M$ で $\gcd(M!,m)=1$ |
| `BinomMod<T>`（`T::mod()` なし） | 同上 | 要求された位置までだけ拡張。可逆性は呼び出し側が保証 |
| `BinomModLL` | 同上 | 法 $m>1$。条件は `T::mod()` ありの場合と同じ |

法が分かる型では、非可逆になる範囲への拡張を `std::domain_error` で拒否します。この場合、表は拡張前の状態に戻ります。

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
| `comb_large(n, k)` | $R$。$r=\min(k,n-k)$ とする。整数版は `binom_exact(n, k)` と同じ。剰余版は $n$ の下降階乗に $(r!)^{-1}$ を掛ける | $O(r+1)$ |
| `perm_large(n, k)` | $R$。分子だけを掛ける。階乗表は不要 | $O(k+1)$ |
| `hom_large(n, k)` | $R$。$n>0$ なら `comb_large(n+k-1, k)` | $O(\min(k,n-1)+1)$ |
| `lucas(n, k)` | 剰余版。既知の素数 $p$ を法として各桁の二項係数を掛ける | 表の構築後 $O(1+\log_p(n+1))$ |

`comb_large` と `hom_large` の時間は逆階乗表の拡張を除きます。整数版は結果が `long long` に収まらないと `std::overflow_error` です。

剰余版の `comb_large` は、構築時や `ensure` で決めた表の上限に関係なく、必要に応じて表を $r$ まで自動で拡張します。$n$ は法以上でもよく、表が必要なのは $r$ までです。法が既知の型では、$r!$ が法と互いに素でない（$r$ が法の最小の素因数以上）呼び出しは `std::domain_error` で、表は元の状態に戻ります。法が不明な型では検査できず、可逆性は呼び出し側が保証します。

`lucas` の素数条件は呼び出し側で保証してください。必要な桁まで表を構築し、最大で $p-1$ まで使います。大きな素数で桁が大きい場合はメモリ量に注意してください。`T::mod()` がない型では法が分からないため、`std::invalid_argument` になります。

## オーバーフローと例外

| 場面 | 結果 |
| --- | --- |
| `Binom` の表が $n>66$ に及ぶ | `std::overflow_error` |
| `binom_exact` の結果が `long long` に収まらない | `std::overflow_error` |
| `try_binom_exact` の結果が収まらない | `std::nullopt` |
| 整数版の `fact`、`derangement`、`multinomial` などで積や和が収まらない | `std::overflow_error`（例: `fact(21)`） |
| 添字の和（`hom_large(n, k)` の $n+k-1$ など）が `long long` を超える | `std::overflow_error` |
| 階乗表の上限が `int` に収まらない | `std::length_error` |
| 負の表サイズ、負の階乗の引数、法が 1 以下 | `std::invalid_argument` |
| 剰余版の表が非可逆な範囲に及ぶ（`comb_large` の $r!$ を含む）。`inv(n)`（$n\le0$）、範囲外の `inv_comb` | `std::domain_error` |
| 法が不明な型への `lucas` | `std::invalid_argument` |
| 動的 modint の法が構築後に変わり、法の整合性チェックを通った | `std::logic_error`（検出は保証されない。下記） |

法の変更は契約上禁止です。`std::logic_error` は、法を確認する操作（`mod()`、`ensure`、およびそれを経由する `fact`、`inv_fact`、`inv(n)`（$n>0$）、`comb`、`perm`、`comb_large`、`lucas`、`derangement` など）でだけ送出されます。`comb` や `comb_large` の $k<0$ または $k>n$ のような範囲外の早期 return、`inv(n)`（$n\le0$）の `std::domain_error`、`max_n()`、`perm_large` などは法を確認せず、変更を検出しません。

## 制約と計算量

- 整数版は $\binom{n}{k}=\binom{n}{n-k}$ を使い、各行の前半だけを保存します。構築は $O((n+1)^2)$ 時間・空間です。
- `binom_exact(ll n, ll k)` は表を使わず、対称性と 128 bit の途中積で $O(\min(k,n-k)+1)$ 時間、追加空間 $O(1)$ です。範囲外の選択は値 0 です。
- 剰余版では法 $m>1$、階乗表の上限 $M$ に対し $\gcd(M!,m)=1$ が必要です。素数の法なら $M<m$ です。
- 階乗・逆階乗の初期構築は $O(M+1)$ 時間と逆元計算 1 回、空間 $O(M+1)$ です。既知の法では上限を原則倍増し、最小の素因数の直前で止めます。逐次拡張は合計 $O(M+1)$ の表計算と $O(\log(M+2))$ 回の逆元計算です。`BinomModLL` の逆元は拡張 Euclid 法で $O(\log m)$ です。
- `BinomModLL` は 32 bit を超える法でも使えます。
- `T` は整数から構築でき、乗算と `inv()` を提供する型です。投票問題には減算、完全順列には加算も必要です。`T::mod()` がない場合は要求された位置までだけ拡張し、可逆性は呼び出し側で保証します。動的 modint の法は構築後に変更しないでください。
