---
title: 素因数分解の共通実装
documentation_of: //Math/detail/factorization.hpp
---

## 概要

[prime_factorize_vector](../prime_factorize_vector.hpp.html)、[prime_factorize_map](../prime_factorize_map.hpp.html)、[enum_divisors](../enum_divisors.hpp.html)、[BinomAnyMod](../BinomAnyMod.hpp.html) が共有する、前計算なしで単発の整数を素因数分解する実装です。正の整数を $2^{64}-1$ まで高速に分解します。このヘッダーを直接使わず、用途に合う公開ヘッダーをインクルードしてください。

| やりたいこと | 使うもの |
| --- | --- |
| 素数の昇順に `{素数, 指数}` の列がほしい | [prime_factorize_vector](../prime_factorize_vector.hpp.html) |
| 素数をキーに指数を参照したい | [prime_factorize_map](../prime_factorize_map.hpp.html) |
| 正の約数をすべて列挙したい | [enum_divisors](../enum_divisors.hpp.html) |
| 上限以下の多数の整数を分解したい | 前計算表の [osa_k](../osa_k.hpp.html) |

## 使用例

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Math/prime_factorize_vector.hpp"

int main() {
    using F = std::vector<std::pair<unsigned long long, int>>;
    // 64 bit 最大の素数
    const F prime{ {18446744073709551557ULL, 1} };
    assert(prime_factorize_vector(18446744073709551557ULL) == prime);
    // 2^64 - 1 = 3 * 5 * 17 * 257 * 641 * 65537 * 6700417
    const F all_ones{ {3, 1}, {5, 1}, {17, 1}, {257, 1}, {641, 1}, {65537, 1}, {6700417, 1} };
    assert(prime_factorize_vector(18446744073709551615ULL) == all_ones);
}
```

## 対象と結果

- 対象は $1\le N\le2^{64}-1$ です。結果は素数の昇順で、指数は `int` に収まります。$N=1$ は空です。非正値は素因数分解の対象外です。
- 幅が 64 bit 以下の整数型は 64 bit 符号なしに変換して処理します。
- 64 bit を超える型（`__int128` など）は、値が 64 bit に収まるまで小さい数から試し割りをします。この範囲は高速化の対象外です。大きな素因数が残る入力では、現実的な時間で終わらないことがあります。

## アルゴリズム

次の順に処理します。

1. 2 と小さな奇素数（127 以下）を試し割りします。残りが $2^{20}$ 未満なら、平方根以下の素数まで試し割りして終えます。
2. 残りが平方数なら平方根を一度だけ分解します。平方数でない奇数 $n$ が残ったときは、$A=\lfloor\sqrt n\rfloor+1$ を一つだけ試します。差 $A^2-n$ がちょうど平方数 $B^2$ なら、$n=(A-B)(A+B)$ と分けます。試す $A$ は一つだけで、$n$ の二つの因子が近いほど成功しやすくなります。分けた後は、それぞれを 2 から再帰的に分解します。
3. それ以外は決定的な Miller–Rabin 法で素数判定します。$2^{32}$ 未満は底 2, 7, 61、それ以上は 64 bit 用の 7 個の底を使い、64 bit の範囲では判定が確定します。
4. 合成数は Pollard の $\rho$ 法で分割します。Montgomery 乗算で剰余計算を速くし、Brent 法で基準点を更新します。差の積をまとめて gcd を取り、gcd の回数を減らします。得られた因子は 2 に戻って再帰的に分解します。

素数判定は確定的ですが、因子の探索は乱数を使い、時間は入力と乱数に依存します。$p$ を合成数の小さい素因数とすると、非自明な因子を一つ得るまでの反復回数は $O(\sqrt p)$ 回が目安です。これは平均的な目安で、最悪時間の保証ではありません。

64 bit の範囲では、相異なる素因数が最大 15 個で、再帰スタックの深さも定数に収まります。そのため追加空間は $O(1)$ です。
