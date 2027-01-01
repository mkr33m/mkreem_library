---
title: primitive_root
documentation_of: //Math/primitive_root.hpp
---

## 概要

素数 $p$ の原始根を求めます。原始根の判定と、乗法位数の計算もできます。原始根は位数が $p-1$ の整数 $g$ で、$g^0,g^1,\dots,g^{p-2}$ が $1,\dots,p-1$ をちょうど 1 回ずつ取ります。

| やりたいこと | 使うもの |
| --- | --- |
| 原始根を 1 つ求める | `primitive_root(p)` |
| $g$ が原始根か判定する | `is_primitive_root(g, p)` |
| $a$ の乗法位数（$a^k\equiv1$ となる最小の正の整数 $k$）を求める | `multiplicative_order(a, p)` |
| 同じ $p$ で上の 3 つを繰り返す | `PrimitiveRoot group(p)` の `get()`、`is_primitive_root(g)`、`multiplicative_order(a)` |

対象は $2\le p\le2^{64}-1$ の素数だけです。素数判定はしないので、合成数は対象外です。素数かどうか分からない入力は、先に $p\ge2$ を確かめてから、[prime_factorize_vector](prime_factorize_vector.hpp.html) の結果が `{p, 1}` の 1 要素になるか確かめてください。`prime_factorize_vector(0)` の結果は `{0, 1}` の 1 要素なので、$p\ge2$ の確認を省くと 0 を素数と誤判定します。

`primitive_root(p)` が返すのは、1 以上 $p$ 未満の原始根 1 つです。最小とは限りません。$p=2$ では 1 です。

include は `Math/primitive_root.hpp` で、C++17 以上でコンパイルします。

## 使用例

単発の関数です。$p=7$ の原始根は 3 と 5 だけで、どちらが返るかは決めていません。以下の `assert` は、返る値に依存しない事実だけを確かめています。

```cpp
#include <cassert>
#include <cstdint>
#include <iostream>
#include "Math/primitive_root.hpp"

int main() {
    const std::uint64_t p = 7;
    const std::uint64_t g = primitive_root(p);
    assert(g == 3 || g == 5);
    assert(is_primitive_root(g, p));
    assert(primitive_root(p) == g);  // 同じ p の連続呼び出しは直前の結果を返す

    // a = 0..7 の位数。a は p で還元されるので、7 は 0 と同じ。
    const std::uint64_t expected[] = {0, 1, 3, 6, 3, 6, 2, 0};
    for (std::uint64_t a = 0; a <= 7; ++a) {
        const std::uint64_t order = multiplicative_order(a, p);
        assert(order == expected[a]);
        assert(is_primitive_root(a, p) == (order == p - 1));
        std::cout << order << (a < 7 ? ' ' : '\n');
    }
}
```

出力は次のとおりです。$0\bmod p$ の位数は定義されないので、0 を返す仕様です。

```
0 1 3 6 3 6 2 0
```

法を固定して繰り返すときは `PrimitiveRoot` を使います。$p-1$ の素因数分解は構築時の 1 回だけです。$p=13$ の原始根は $\varphi(12)=4$ 個で、2, 6, 7, 11 です。

```cpp
#include <cassert>
#include <cstdint>
#include <iostream>
#include "Math/primitive_root.hpp"

int main() {
    const PrimitiveRoot group(13);  // 12 = 2^2 * 3 を分解して保持する
    const std::uint64_t g = group.get();
    assert(group.is_primitive_root(g));

    // a = 1..12 の位数
    const std::uint64_t expected[] = {1, 12, 3, 6, 4, 12, 12, 4, 3, 6, 12, 2};
    int roots = 0;
    for (std::uint64_t a = 1; a < 13; ++a) {
        assert(group.multiplicative_order(a) == expected[a - 1]);
        if (group.is_primitive_root(a)) std::cout << (roots++ ? " " : "") << a;
    }
    std::cout << '\n';
    assert(roots == 4);
    assert(group.multiplicative_order(13) == 0);  // 13 は 0 mod 13
}
```

出力は次のとおりです。

```
2 6 7 11
```

原始根 $g$ から、1 の原始 $n$ 乗根（$n\mid p-1$）を $g^{(p-1)/n}$ で作れます。$p=998244353$、$n=8$ の例です。

```cpp
#include <cassert>
#include <cstdint>
#include <iostream>
#include "Math/primitive_root.hpp"

int main() {
    const std::uint64_t p = 998244353;  // p - 1 = 2^23 * 7 * 17
    const std::uint64_t g = primitive_root(p);
    assert(is_primitive_root(3, p));    // 3 も原始根。g と一致するとは限らない

    // w = g^((p-1)/8)
    std::uint64_t w = 1, x = g;
    for (std::uint64_t e = (p - 1) / 8; e; e >>= 1, x = x * x % p)
        if (e & 1) w = w * x % p;
    assert(multiplicative_order(w, p) == 8);
    std::cout << multiplicative_order(w, p) << '\n';
}
```

出力は次のとおりです。

```
8
```

$p=2$、64 bit で最大の素数、引数の還元の例です。

```cpp
#include <cassert>
#include <cstdint>
#include "Math/primitive_root.hpp"

int main() {
    // p = 2 の原始根は 1 だけ。p = 3 の原始根は 2 だけ。
    assert(primitive_root(2) == 1);
    assert(primitive_root(3) == 2);
    assert(is_primitive_root(1, 2) && !is_primitive_root(0, 2));
    assert(multiplicative_order(1, 2) == 1 && multiplicative_order(2, 2) == 0);

    // 2^64 - 59。64 bit で最大の素数
    const std::uint64_t p = 18446744073709551557ULL;
    const PrimitiveRoot group(p);
    const std::uint64_t g = group.get();
    assert(0 < g && g < p);
    assert(group.is_primitive_root(g));
    assert(group.multiplicative_order(g) == p - 1);
    assert(group.multiplicative_order(p - 1) == 2);

    // 引数は p で還元される。p は 0 と同じ、p + 1 は 1 と同じ。
    assert(group.multiplicative_order(p) == 0);
    assert(group.multiplicative_order(p + 1) == 1);
    assert(!group.is_primitive_root(p));
}
```

## API

| 操作 | 内容 |
| --- | --- |
| `std::uint64_t primitive_root(std::uint64_t p)` | 原始根を 1 つ返す。最小とは限らない。$p=2$ では 1。直前と同じ $p$ なら前回の結果を返す |
| `bool is_primitive_root(std::uint64_t g, std::uint64_t p)` | $g$ を $p$ で還元した値が原始根なら `true`。$0\bmod p$ は `false` |
| `std::uint64_t multiplicative_order(std::uint64_t a, std::uint64_t p)` | $a$ を $p$ で還元した値の乗法位数。$0\bmod p$ は 0 |
| `explicit PrimitiveRoot(std::uint64_t p)` | 法 $p$ を固定し、$p-1$ を素因数分解して保持する |
| `std::uint64_t PrimitiveRoot::get() const` | `primitive_root(p)` と同じ探索で原始根を 1 つ返す。$p=2$ では 1 |
| `bool PrimitiveRoot::is_primitive_root(std::uint64_t g) const` | `is_primitive_root(g, p)` と同じ |
| `std::uint64_t PrimitiveRoot::multiplicative_order(std::uint64_t a) const` | `multiplicative_order(a, p)` と同じ |

## 仕様と注意

- $p$ は素数です。`PrimitiveRoot` の構築も同じで、検査はしません。$0$、$1$、合成数を渡したときの戻り値は保証しません。
- 原始根の値は探索の順序で決まります。最小であることや、特定の値であることに依存しないでください。確かめるなら、`is_primitive_root` か位数が $p-1$ であることを使います。
- 引数 $g$、$a$ は `std::uint64_t` の全範囲を受け取り、$p$ で還元します。$0\bmod p$ の $g$ は原始根ではなく、$0\bmod p$ の $a$ には位数がないので 0 を返します。$a\equiv1$ の位数は 1 です。$p\ge3$ では、$a\equiv-1$ の位数が 2 です。
- 負の整数を渡すと、`std::uint64_t` への変換で $2^{64}$ を法とした値になり、$p$ を法とした値にはなりません。$0\le a<p$ に直してから渡してください。
- `primitive_root(p)` は、直前に求めた 1 つの $p$ とその原始根を、スレッドごとに保持します。同じ $p$ を連続して呼ぶと、分解も探索もしません。$p$ が変わるたびに計算し直すので、複数の法を交互に使うときは、法ごとに `PrimitiveRoot` を作り、`get()` の結果を変数に保存してください。
- `is_primitive_root(g, p)` と `multiplicative_order(a, p)` は、保持した結果を使わず、呼ぶたびに $p-1$ を分解します。同じ $p$ で繰り返すなら `PrimitiveRoot` を使います。
- `PrimitiveRoot::get()` も結果を保持せず、呼ぶたびに探索します。

## 計算量

$F$ を $p-1$ の素因数分解の時間、$k$ を $p-1$ の異なる素因数の個数、$t$ を `get()` が調べた候補 $g$ の個数（見つかった候補を含む）とします。64 bit の範囲では $k\le15$ です。乗算と剰余は 1 回 $O(1)$ とします。

| 操作 | 時間 |
| --- | --- |
| `PrimitiveRoot(p)` | $O(F)$ |
| `get()` | $O(t(1+k\log p))$。$p=2$ は $O(1)$ |
| `is_primitive_root(g)`、`multiplicative_order(a)` | $O(1+k\log p)$ |
| `primitive_root(p)`（前回と別の $p$） | $O(F+t(1+k\log p))$ |
| `primitive_root(p)`（前回と同じ $p$） | $O(1)$ |
| `is_primitive_root(g, p)`、`multiplicative_order(a, p)` | $O(F+k\log p)$ |

- 1 候補の検査は $O(1+k\log p)$ です。平方非剰余の判定が $O(\log p)$、奇素因数の検査が $O(k\log p)$ です。$p=2$ だけ $k=0$ になるので $1$ を足しています。
- 位数も $O(1+k\log p)$ です。素因数 $q$ ごとに、指数の長い累乗が 1 回（$O(\log p)$）と、$q$ 乗が高々 $e-1$ 回（$O(e\log q)\subseteq O(\log p)$）かかります。$e$ は $p-1$ に含まれる $q$ の指数です。
- $F$ は [素因数分解の共通実装](detail/factorization.hpp.html)（`Math/detail/factorization.hpp`）を再利用しています。素数判定は確定的ですが、因子の探索は乱数を使うので、最悪時間は保証されません。
- $p>2$ では $t\le p-2$ です。素数には原始根が $\varphi(p-1)$ 個あり、探索は $[2,p)$ を一巡するので、必ず終了します。$p=2$ は探索しません。これより強い、平均や最悪の $t$ の保証はありません。
- 探索自体は乱数を使いません。乱数を使うのは分解の内部だけで、得られる素因数は変わりません。
- 空間は $O(1)$ です。素因数は最大 15 組の `{素数, 指数}` の固定長配列で、素因数の積の表も 16 要素の固定長配列です。どちらも 64 bit の範囲に合わせた大きさで、$p$ によって増えません。

## アルゴリズム

### 原始根の条件

以下の累乗と等式は、すべて法 $p$ で考えます。

$g\not\equiv0\pmod p$ で、$p-1$ の異なる素因数 $q$ のすべてについて $g^{(p-1)/q}\not\equiv1$ なら、$g$ は原始根です。逆も成り立ちます。$g$ の位数 $d$ は $p-1$ の約数で、$d<p-1$ なら、ある素因数 $q$ で $d\mid(p-1)/q$ になるからです。$g\equiv0$ には位数がないので、原始根の条件には $g\not\equiv0$ が必要です。

$p=2$ は別扱いで、$p-1=1$ に素因数がないため、原始根は $g\equiv1$ だけです。以下の $q=2$ の検査と奇素因数の検査は、$p$ が奇素数の場合です。実装は $q=2$ と奇素因数を別々に検査します。

### 素因数 2: 平方非剰余

奇素数 $p$ では、$q=2$ の条件は $g^{(p-1)/2}\equiv-1$、つまり $g$ が平方非剰余であることです。平方非剰余が必要なのは奇素数のときだけです。累乗はせず、平方剰余の相互法則（ヤコビ記号の計算）で判定します。ユークリッドの互除法と同じ形で、剰余演算は $O(\log p)$ 回です。小さい候補ほど早く終わります。

$p-1$ が 2 の冪（$p=5$ や $65537$ など）なら、奇素因数がないので、平方非剰余であれば原始根です。

### NTT 用の平方非剰余との違い

平方非剰余は、原始根の必要条件にすぎません。畳み込みの NTT（`Math/detail/ntt.hpp` の `generator`）は、長さが 2 の冪の変換にだけ根を使います。位数の 2 冪部分が最大になる最小の平方非剰余で足りるので、位数が $p-1$ になるとは限りません。

たとえば $p=41$ の 3 は平方非剰余ですが、$3^8\equiv1$ で位数は 8 なので、原始根ではありません（$p-1=40=2^3\cdot5$ の素因数 5 の条件を満たしません）。`primitive_root` は奇素因数の条件まで検査し、位数が $p-1$ の元だけを返します。

### 奇素因数: 累乗の共有

奇素因数を小さい順に $q_1<\dots<q_m$ とし、$P_j=q_1q_2\cdots q_j$、$P_0=1$ とします。$m=0$（$p-1$ が 2 の冪）なら奇素因数の検査は不要です。$m\ge1$ で $g^{(p-1)/q_j}$ を $j$ ごとに別々に求めると、毎回 $g$ からの累乗になります。実装は前の累乗の結果を次の検査に使い回します。

1. $x=g^{(p-1)/P_m}$ を求める。
2. $j=m,m-1,\dots,2$ の順に、$x^{P_{j-1}}=g^{(p-1)/q_j}$ が 1 なら原始根ではない。検査のあとで $x\leftarrow x^{q_j}$ とすると、$x=g^{(p-1)/P_{j-1}}$ になる。
3. 最後の $x=g^{(p-1)/q_1}$ が 1 なら原始根ではない。

各検査は、直前の累乗の結果 $x$ を $P_{j-1}$ 乗や $q_j$ 乗して求めます。ただし $q_j$ や $P_{j-1}$ が大きい場合は、これらの累乗も長くなり得ます。いずれかの検査で 1 になれば、その場で打ち切ります。

### p ≡ 3 (mod 4) のとき

$-1$ が平方非剰余なので、$g$ と $p-g$ の片方は必ず平方非剰余です。さらに $p-1=2\cdot(\text{奇数})$ なので、奇素因数 $q$ について $(p-1)/q$ は偶数です。したがって $(p-g)^{(p-1)/q}=g^{(p-1)/q}$ で、奇素因数の検査は符号に依存しません。実装は、奇素因数の検査を通った $g$ について、平方非剰余のほうを返します。1 回の検査で $g$ と $p-g$ の両方を見ていることになります。

$p\equiv1\pmod4$ のときは、安価な平方非剰余の判定を先に行い、落ちた候補では累乗をしません。

### 探索の順序

$g=2,3,\dots,7$（ただし $g<p$）を順に調べます。見つからなければ、$p>8$ のとき $[8,p)$ を調べます。最小の原始根が大きい法を考慮し、8 から順には進みません。$p$ から計算した開始位置から $p-1$ まで進み、8 に戻って開始位置の手前までを一巡します。最初に条件を満たした候補を返すので、最小の原始根とは限りません。$p\equiv3\pmod4$ では、候補 $g$ の代わりに $p-g$ を返すことがあります。

### 乗法位数

位数は $p-1$ の約数です。$a\not\equiv0$ のとき、$p-1$ の素因数 $q$（指数 $e$）を小さい順に、位数の $q$ の部分を次のように決めます。$d$ の初期値は $p-1$ で、各素因数の処理の前と後では $a^d\equiv1$ が成り立ちます。処理の途中、特に $q^e$ を外した直後は、成り立つとは限りません。

1. $d$ から $q^e$ をすべて外し、$y=a^d$ を 1 回の累乗で求める。
2. $y\ne1$ の間、$d\leftarrow dq$、$y\leftarrow y^q$ と進める。$q$ を $e$ 回戻せば元の $d$ になり $a^d\equiv1$ なので、そこで止める。実装は、$e$ 回目に戻した時点で最後の累乗 $y\leftarrow y^q$ を省略します。

すべての素因数を処理した $d$ が位数です。$q$ を 1 つ外すたびに長い累乗をやり直す方法と違い、長い指数の累乗は素因数ごとに 1 回で済みます。$a\equiv0,\pm1$ は累乗をせずに答えます。

剰余の乗算は Montgomery 乗算です。$p<2^{60}$ では遅延正規化の版を使います。分解のコストは [素因数分解の共通実装](detail/factorization.hpp.html) を参照してください。

## Verify

- [Library Checker Primitive Root](https://judge.yosupo.jp/problem/primitive_root): [`tests/verify/primitive_root/primitive_root.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/primitive_root/primitive_root.test.cpp.html)。クエリ数と素数 $p$ を読み、`primitive_root(p)` を 1 行ずつ出力します。検証するのは原始根の取得だけです。`is_primitive_root` と `multiplicative_order` は、この問題では呼びません。
- `tests/primitive_root.cpp`: $p\le503$ のすべての素数で、$0\le a\le2p$ の `multiplicative_order` と `is_primitive_root` を、累乗を 1 つずつ回す素朴な計算と比べます。`primitive_root(p)` と `get()` の結果の位数が $p-1$ であることも確かめます。
- 同じファイルの大きい法（65537、998244353、1000000007、$2^{64}-2^{32}+1$、$2^{64}$ 未満で最大の素数）の検査は、次のとおりです。
    - $p-1$ の素因数 $q$ ごとに、$g^{(p-1)/q}$ の位数が $q$ で、原始根ではない。
    - 乱数の指数 $k$ について、$g^k$ の位数が $(p-1)/\gcd(p-1,k)$ になる。
    - `UINT64_MAX` と $p$ を渡した結果が、$p$ で還元した値の結果と一致する。
- 同じファイルで、41 の 3 が平方非剰余でも原始根ではないことも確かめます。
