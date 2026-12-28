---
title: BinomPrimeBatch
documentation_of: //Math/BinomPrimeBatch.hpp
---

## 概要

素数 $p$ を法として、$0\le n\le \mathrm{max\_n}<p$ の二項係数 $\binom{n}{k}\bmod p$ を、問い合わせの列からまとめて求めます。`BinomPrimeBatch<Mint> binom(max_n)` を作り、`binom.comb(q)` に `std::pair<int, int>`（$n$, $k$）の列を渡します。結果は同じ順序の `std::vector<Mint>` です。

Library Checker の `binomial_coefficient_prime_mod` のように、問い合わせが 1 回で大量に与えられる場面向けです。次のような場合は [Binom](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html) の `BinomMod` を使ってください。

- 1 件ずつ `c(n, k)` で求める。問い合わせが後から入って表を広げたい。
- 法が素数でない。合成数の法の一般的な二項係数は [BinomAnyMod](https://mkr33m.github.io/mkreem_library/Math/BinomAnyMod.hpp.html) を使います。`BinomMod` は階乗が可逆な場合などに限ります。
- 順列、Catalan 数などの関連する数え上げも使う。

`BinomPrimeBatch` の表は構築時に決まり、後から拡張できません。

include は `Math/BinomPrimeBatch.hpp` です。[Math/ModInt.hpp](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) も読み込まれます。

## 使用例

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "Math/BinomPrimeBatch.hpp"

int main() {
    using mint = ModInt998244353;
    const BinomPrimeBatch<mint> binom(10);
    const std::vector<std::pair<int, int>> q{ {5, 2}, {10, 0}, {3, 5}, {3, -1} };
    for (const mint& x : binom.comb(q)) std::cout << x.val() << '\n';
}
```

出力は次のとおりです。$k>n$ と $k<0$ は 0 になります。

```
10
1
0
0
```

法を実行時に決める場合は、構築の前に `set_mod` を呼びます。範囲外の $n$ は `std::out_of_range` です。

```cpp
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>
#include "Math/BinomPrimeBatch.hpp"

int main() {
    ModInt::set_mod(13);                      // 素数
    const BinomPrimeBatch<ModInt> binom(12);  // max_n < 13
    std::cout << binom.comb({ {12, 6} })[0].val() << '\n';  // 924 mod 13 = 1
    try {
        binom.comb({ {13, 1} });
    } catch (const std::out_of_range&) {
        std::cout << "out of range\n";
    }
}
```

## API

| 操作 | 内容 |
| --- | --- |
| `BinomPrimeBatch<Mint>(int max_n)` | $n\le\mathrm{max\_n}$ の階乗の表を作る。法は構築時の `Mint::mod()` |
| `comb(const std::vector<std::pair<int, int>>& q) const` | `q[i] = (n, k)` に対し $\binom{n}{k}$ を並べた `std::vector<Mint>`。要素数は `q.size()` |

構築は `explicit` です。`comb` は `const` で、空の `q` には空の列を返します。`Mint` は `ModInt` などの法が `Mint::mod()` で分かる型です。`raw(int)`、`val()`、`inv()`、`pow()` が必要で、`tests/modint_series.cpp` では `ModInt`、`ModInt998244353`、`atcoder::modint998244353` で確認しています。

## 仕様

- $k<0$ または $k>n$ の問い合わせは、例外にならず 0 です。
- $n$ が $[0,\mathrm{max\_n}]$ の外にある問い合わせが 1 つでもあれば、`comb` は `std::out_of_range` を送出し、結果は返りません。
- `max_n < 0` または `max_n >= mod` なら構築で `std::invalid_argument` です。上限が法未満なので、$n!$ は法と互いに素です。
- 素数であることは検査しません。法が素数であることは呼び出し側が保証してください。合成数の法では結果が正しい保証がありません。
- 構築後に法を変えてはいけません。`comb` の冒頭で現在の `Mint::mod()` と構築時の値を比べ、違えば `std::logic_error` を送出します。検査は `comb` の呼び出しごとに 1 回だけです。
- 表は $\mathrm{max\_n}$ までです。問い合わせの $n$ の最大値より小さい `max_n` は指定できません。法が小さいときは `std::min(p - 1, 必要な最大の n)` を渡します。

## 実装の方式

### 通常の経路

$0!,\ldots,\mathrm{max\_n}!$ と逆階乗を `std::vector<Mint>` に持ちます。逆元の計算は $(\mathrm{max\_n})!$ の 1 回だけで、逆階乗は末尾から掛けて求めます。問い合わせは `fact[n] * inv_fact[k] * inv_fact[n - k]` です。

### AVX2 の経路

次の条件をすべて満たすと、階乗を全部は持たず、8 項ごとの階乗だけを圧縮した表を使います。

- x86-64 の GCC または Clang で、`MODINT_PORTABLE` を定義していない。
- $\mathrm{max\_n}\ge 65536$。
- 法が奇数で $2^{30}$ 未満。
- 実行時の CPU が AVX2 を使える（`__builtin_cpu_supports("avx2")`）。

条件を満たさなければ通常の経路になります。

1. **表の作成**。表には $(8j)!$ を保存します。$j$ 番目の 8 項の積 $(8j+1)(8j+2)\cdots(8j+8)$ は $j$ の 8 次多項式なので、8 区間に分け、各区間の先頭で前進差分を作り、以後の差分の更新は 8 区間を同時に加算だけで進めます。各 $j$ の積の値は差分の先頭項を Montgomery 乗算で累積して得て、最後に各区間の左端までの積を掛けて補正します。
2. **階乗の復元**。$x!$ は表の $(8\lfloor x/8\rfloor)!$ に、余りの最大 7 項を掛けて求めます。余りの項は両端から対を作って掛け、乗算の回数を減らします。8 つの $x$ を同時に、gather で表を引きながら処理します。
3. **一括逆元**。分母 $k!\,(n-k)!$ を `batch_inv` で逆元にします。問い合わせは 3072 件ずつのブロックに分け、ブロックごとの逆元の計算は 1 回です。ブロックの先頭 64 件を見て、$k<0$ または $k>n$ の問い合わせが 16 件以上あれば（ブロックが 256 件以上のとき）、有効な問い合わせだけを詰めて計算し、結果を元の位置に戻します。有効な問い合わせが 0 件なら `batch_inv` の入力が空になり、逆元の計算は 0 回です。
4. **補正**。表の値には Montgomery 乗算の係数 $R=2^{32}$ が残ります。分子と分母の両方に同じ個数だけ残るため、商で打ち消されます。$k<0$ または $k>n$ の分子は 0 にします。

不正な $n$ で表を引かないよう、gather や先読みの前に範囲を検査します。

## 計算量

$q$ を問い合わせ数とします。

| 経路 | 構築時間 | 表の空間 | `comb` の時間 |
| --- | --- | --- | --- |
| 通常 | $O(\mathrm{max\_n}+\log p)$ | $2(\mathrm{max\_n}+1)$ 個の `Mint` | $O(q)$ |
| AVX2 | $O(\mathrm{max\_n}+\log p)$（8 倍に圧縮した表を SIMD で作る。前計算に `R.inv()` の $O(\log p)$ を含む） | 約 $\mathrm{max\_n}/8$ 個の `int` | $O(q+(q/3072+1)\log p)$ |

どちらの経路も、`comb` は結果の `q.size()` 個の `Mint` を作ります。AVX2 の経路はさらに、ブロックごとに最大 3072 個ぶんの分母と逆元に加え、無効な問い合わせが多いブロックでは詰め直した問い合わせ、元の位置、分子の一時領域も使います。

## 検証

- [`tests/verify/modint/binomial_coefficient_prime_mod.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/modint/binomial_coefficient_prime_mod.test.cpp.html): [Library Checker Binomial Coefficient (Prime Mod)](https://judge.yosupo.jp/problem/binomial_coefficient_prime_mod)。`ModInt::set_mod(p)` の後、`std::min(p - 1, 9999999)` を上限に構築し、最大 16384 件ずつ読み込んで `comb` に渡します。
- `tests/modint_series.cpp`: 範囲外の $k$、範囲外の $n$ の例外、上限の境界（0、65535、65536、65537 など）、法の変更、複数のブロックにまたがる問い合わせを、素朴な計算と比べます。
