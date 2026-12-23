---
title: prime_factorize_vector
documentation_of: //Math/prime_factorize_vector.hpp
---

## 概要

正整数を素因数分解し、`{素数, 指数}` の列を素数の昇順で返します。全素因数を順に処理したいときに使います。前計算なしで、単発の整数を 64 bit まで高速に分解できます。上限以下の多数の整数には [osa_k](osa_k.hpp.html) も使えます。

多数の整数を順に分解するときは、結果を受け取る `std::vector` を使い回せる `prime_factorize_into` が使えます。約数列挙の対応する関数は [enum_divisors](enum_divisors.hpp.html) の `enum_divisors_into` です。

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

    // 出力を使い回す。64 bit 以下なら相異なる素因数は高々 15 個なので、先に確保できる。
    std::vector<std::pair<long long, int>> factors;
    factors.reserve(15);
    for (long long n : {60LL, 1LL, 1000000LL}) {
        prime_factorize_into(n, factors);  // 前回の内容は消える。
        long long product = 1;
        for (auto [p, e] : factors)
            for (int i = 0; i < e; ++i) product *= p;
        assert(product == n);
    }
    prime_factorize_into(1LL, factors);
    assert(factors.empty());
}
```

## 仕様

```cpp
template<typename T>
std::vector<std::pair<T, int>> prime_factorize_vector(T N);

template<typename T>
void prime_factorize_into(T N, std::vector<std::pair<T, int>>& out);
```

各組は素数とその指数です。素数の昇順で返し、$N=1$ では空です。`T` は整数型、$N\ge1$ とします。非正値は対象外で、実装は `{N, 1}` を返しますが、この挙動に依存しないでください。各指数は `int` に収まります。

`prime_factorize_into` は `prime_factorize_vector(N)` と同じ列で `out` を上書きします。戻り値は `void` で、以前の内容は残りません。$N=1$ では `out` が空になり、非正値では `{N, 1}` の 1 要素になります。`out` の容量が足りていれば、出力用の再確保はしません。`N` と `out` の要素型 `T` は一致させてください。`prime_factorize_into(60, v)` の `v` が `long long` 用なら、型が合わずコンパイルできません。64 bit を超える型では、内部で一時的な vector を作るため、出力以外の追加空間が必要です。

$N\le2^{64}-1$ なら、小素数の試し割り、平方数・近い二因子の平方差、決定的 Miller–Rabin 法、Montgomery 乗算で分解します。以下では、いま分解中の奇数を $n$ とします。

- まず $2$ の指数を取り除きます。残りが $2^{16}$ 未満の奇数なら、その時点で、または試し割りで割り切れた直後に、コンパイル時に作る 32 KiB の最小素因数表で残りを分解します。
- 表を使わない再帰の段階では、$127$ 以下の素因数が既に除かれているので、$n<128^2$ なら素数と確定して終了します。再帰の中では表を使いません。
- 近い二因子の平方差の探索範囲は $n$ の大きさで変わります。$n<2^{40}$ では 1 個だけ調べ、$n\ge2^{40}$ では最大 64 個を調べます。後者は平方数の $\bmod 64$ の性質（平方剰余）で候補を絞ります。
- $2^{45}\le n$ の未分割の合成数には、64 bit 全域で固定回数の Pollard の $p-1$ 法と楕円曲線法 (ECM) も試します。$2^{60}$ は Montgomery 乗算の正規化方式の境界で、$n<2^{60}$ では遅延正規化を使い、乗算の結果を $[0,2n)$ に保ちます。加減算の後に乗算へ渡す入力は $4n$ 未満になり得ます。
- 残った合成数は Brent 版の Pollard の $\rho$ 法で分割します。素数判定は確定的です。

因子探索の時間は入力と乱数に依存し、$\rho$ 法の反復回数 $O(\sqrt p)$（$p$ は小さい素因数）は平均的な目安で、最悪時間は保証しません。64 bit を超える型は値が 64 bit に収まるまで試し割りで、高速化の対象外です。詳細は [素因数分解の共通実装](detail/factorization.hpp.html) を参照してください。

出力空間は $O(\omega(N))$ です。$\omega(N)$ は相異なる素因数の数です。64 bit 以下の型では、`prime_factorize_vector` と `prime_factorize_into` のどちらも、出力以外の追加空間は $O(1)$ です。64 bit より幅の広い型では、`prime_factorize_vector` は `factorize` が作った vector をそのまま返すので、出力用のベクタ以外は $O(1)$ です。`prime_factorize_into` はこの型で一時 vector から `out` に転記するため、追加で $O(1+\omega(N))$ の空間を使います。
