---
title: prime_factorize_vector
documentation_of: //Math/prime_factorize_vector.hpp
---

## 概要

正整数を素因数分解し、`{素数, 指数}` の列を素数の昇順で返します。全素因数を順に処理したいときに使います。前計算なしで、単発の整数を 64 bit まで高速に分解できます。上限以下の多数の整数には [osa_k](osa_k.hpp.html) も使えます。

## 使用例

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Math/prime_factorize_vector.hpp"

int main() {
    auto p = prime_factorize_vector(60LL);  // (2,2), (3,1), (5,1) の順。
    auto [prime, exponent] = p.front();     // 2, 2
    assert(p.size() == 3 && prime == 2 && exponent == 2);
    assert(prime_factorize_vector(1).empty());

    // 64 bit の合成数
    const long long a = 1000000007, b = 1000000009;
    const std::vector<std::pair<long long, int>> expected{ {a, 1}, {b, 1} };
    assert(prime_factorize_vector(a * b) == expected);
}
```

## 仕様

```cpp
template<typename T>
std::vector<std::pair<T, int>> prime_factorize_vector(T N);
```

各組は素数とその指数です。素数の昇順で返し、$N=1$ では空です。`T` は整数型、$N\ge1$ とします。非正値は対象外で、実装は `{N, 1}` を返しますが、この挙動に依存しないでください。各指数は `int` に収まります。

$N\le2^{64}-1$ なら、小素数の試し割り、平方数・近い二因子の平方差、決定的 Miller–Rabin 法、Montgomery 乗算で分解します。

まず 2 の指数を取り除きます。残った奇数が $2^{16}$ 未満なら、最初に、または試し割りで割り切れた直後に、固定の最小素因数表で残りを分解します。表は 32 KiB でコンパイル時に生成され、呼び出し側の準備は不要です。この表を使うのは再帰に入る前だけで、再帰中には使いません。

小さい素因数を除いた後は、再帰の各段階でいま分解中の奇数を $n$ とします。近い二因子の平方差は、探索範囲を変えずに、$n$ が大きい場合は平方数の下位 6 bit (mod 64) で平方数になり得る候補だけを調べます。$n\ge2^{45}$ の未分割の合成数には、固定回数の Pollard の $p-1$ 法と楕円曲線法 (ECM) を試します。この条件は $2^{60}$ 以上の $n$ も含みます。$n<2^{60}$ かどうかは、Montgomery 乗算の正規化方式を切り替える境界です。残った合成数は Brent 版の Pollard の $\rho$ 法で分割します。

素数判定は確定的です。因子探索の時間は入力と乱数に依存し、$\rho$ 法の反復回数 $O(\sqrt p)$（$p$ は小さい素因数）は平均的な目安で、最悪時間は保証しません。64 bit を超える型は値が 64 bit に収まるまで試し割りで、高速化の対象外です。詳細は [素因数分解の共通実装](detail/factorization.hpp.html) を参照してください。

出力空間 $O(\omega(N))$ です。出力以外の追加空間は、64 bit 以下の型では $O(1)$ です。64 bit より幅の広い型では、素因数の組を一時的に vector に保持するため $O(1+\omega(N))$ です。$\omega(N)$ は相異なる素因数の数です。
