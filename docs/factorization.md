---
title: 素因数分解の共通実装
documentation_of: //Math/detail/factorization.hpp
---

## 概要

[prime_factorize_vector](../prime_factorize_vector.hpp.html)、[prime_factorize_map](../prime_factorize_map.hpp.html)、[enum_divisors](../enum_divisors.hpp.html)、[BinomAnyMod](../BinomAnyMod.hpp.html) が共有する、前計算なしで単発の整数を素因数分解する実装です。正の整数を $2^{64}-1$ まで高速に分解します。このヘッダーを直接使わず、用途に合う公開ヘッダーをインクルードしてください。

| やりたいこと | 使うもの |
| --- | --- |
| 素数の昇順に `{素数, 指数}` の列がほしい | [prime_factorize_vector](../prime_factorize_vector.hpp.html) |
| 同上を、繰り返し呼ぶ際に出力の `vector` を使い回したい | [prime_factorize_vector](../prime_factorize_vector.hpp.html) の `prime_factorize_into` |
| 素数をキーに指数を参照したい | [prime_factorize_map](../prime_factorize_map.hpp.html) |
| 正の約数をすべて昇順に列挙したい | [enum_divisors](../enum_divisors.hpp.html) |
| 同上を、出力の `vector` を使い回して列挙したい | [enum_divisors](../enum_divisors.hpp.html) の `enum_divisors_into` |
| 上限以下の多数の整数を分解したい（約数も昇順、または順序不要で列挙できる） | 前計算表の [osa_k](../osa_k.hpp.html) |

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
2. 以降は、小さい素因数を除いた奇数 $n$ に対する再帰の各段階の処理です。$n$ が平方数なら平方根を一度だけ分解し、指数を 2 倍します。
3. 平方数でない $n$ には平方差を試します。$A=\lfloor\sqrt n\rfloor+1$ から始め、$A^2-n$ が平方数 $B^2$ なら $n=(A-B)(A+B)$ と分けます。$n$ が奇数なので、$A$ の偶奇は $n \bmod 4$ に合わせ、以後は 2 ずつ増やします。試す $A$ は $n<2^{40}$ では 1 個、それ以上では最大 64 個です。$n$ の二つの因子が近いほど見つかりやすくなります。
4. 見つからなければ決定的な Miller–Rabin 法で素数判定します。底は $n<2^{32}$ で 2, 7, 61、それ以上では 64 bit 用の 7 個（まず 2、続けて残り 6 個）です。複数の底は並行して計算します。途中で 1 の非自明な平方根が見つかれば、gcd で得た因子をそのまま分割に使います。64 bit の範囲では素数判定が確定します。
5. 合成数が未分割なら、範囲に応じた方法で分割します。
    - $2^{45}\le n<2^{60}$ のときだけ、Pollard の $p-1$ 法、続けて楕円曲線法 (ECM) を試します。$p-1$ 法は第 1 段階の上限 320、第 2 段階の上限 9100 です。ECM は曲線 31 本、第 1 段階の上限 165、第 2 段階の上限 7770 です。いずれも回数と上限が固定で、因子が見つからないこともあります。
    - 未解決の合成数には、全範囲で Brent 版の Pollard の $\rho$ 法を使います。基準点を更新しながら、差の積をまとめて gcd を取り、gcd の回数を減らします。
6. 得られた因子は 2 に戻って再帰的に分解します。

剰余計算は Montgomery 乗算です。$n<2^{60}$ では正規化を遅延し、乗算の結果を $[0,2n)$ に収めます。加減算を経た乗算の入力は $4n$ 未満です。比較するときだけ正規化します。$n\ge2^{60}$ では通常の Montgomery 乗算です。

素数判定は確定的ですが、因子の探索は乱数を使い、時間は入力と乱数に依存します。$p$ を合成数の小さい素因数とすると、$\rho$ 法が非自明な因子を一つ得るまでの反復回数は $O(\sqrt p)$ 回が目安です。これは平均的な目安で、最悪時間の保証ではありません。$p-1$ 法は素因数 $p$ に対する $p-1$ が、ECM は $p$ を法とした曲線上の点の位数が、小さい素因数に分解されると有利です。どちらも固定した上限内で因子を得られなければ、$\rho$ 法に進みます。結果の正しさは変わりません。

実装は [qandori/cp-library](https://github.com/qandori/cp-library/blob/d85dce39dd38262f9753be5faf0ef500d6268253/math/factorize.hpp)（CC0-1.0）の $p-1$ 法と ECM を基に、C++17 向けに改変したものです。

$p-1$ 法と ECM が第 2 段階で使う固定の表は、コンパイル時に作る際の上限ではなく、実際に使う要素数だけを保持します。分解の方式、対象範囲、各定数は変わりません。

64 bit の範囲では、相異なる素因数が最大 15 個で、再帰スタックの深さも定数に収まります。そのため追加空間は $O(1)$ です。
