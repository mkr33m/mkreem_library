---
title: floor_sum
documentation_of: //Math/floor_sum.hpp
---

## 概要

$\displaystyle\sum_{i=0}^{n-1}\left\lfloor\frac{ai+b}{m}\right\rfloor$（床和）を、時間 $O(1+\log m)$、追加空間 $O(1)$ で求めます。$a,b$ は負でもかまいません。求めたい値に応じて、次の 3 つの関数を使い分けます。引数はどれも `n, m, a, b` の順です。

| 求めたいもの | 使う関数 | 戻り値 |
| --- | --- | --- |
| 床和。`long long` に収まる、または $2^{64}$ を法とした値でよい | `math::floor_sum` | `long long`（厳密値の下位 64 bit） |
| 床和の厳密な値 | `math::floor_sum_128` | `__int128_t` |
| 各項を $[0,m)$ に正規化した余りの和 $\sum((ai+b)\bmod m)$ | `math::mod_sum` | `unsigned long long` |

`Math/floor_sum.hpp` だけで使えます。`math::floor_sum` は、ACL の `atcoder::floor_sum` と同じ引数順で同じ値を返します。

## 使用例

```cpp
#include <cassert>
#include <climits>
#include <cstdio>
#include "Math/floor_sum.hpp"

static_assert(math::floor_sum(4, 5, -3, 2) == -4 && math::mod_sum(4, 5, -3, 2) == 10);

int main() {
    // i = 0..4 のとき 2i+1 は 1, 3, 5, 7, 9。3 で割った商は 0, 1, 1, 2, 3、余りは 1, 0, 2, 1, 0
    assert(math::floor_sum(5, 3, 2, 1) == 7);
    assert(math::floor_sum_128(5, 3, 2, 1) == 7);
    assert(math::mod_sum(5, 3, 2, 1) == 4);

    // a が負。-3i+2 は 2, -1, -4, -7。商は 0, -1, -1, -2（負の方向へ切り捨て）、余りは 2, 4, 1, 3
    assert(math::floor_sum(4, 5, -3, 2) == -4);
    assert(math::mod_sum(4, 5, -3, 2) == 10);

    // 空区間（n = 0）はどれも 0
    assert(math::floor_sum(0, 5, 3, 2) == 0 && math::mod_sum(0, 5, 3, 2) == 0);

    // i = 2, 3, 4 の和は、添字をずらして b に a * 2 を足す。floor(5/3) + floor(7/3) + floor(9/3) = 1 + 2 + 3
    assert(math::floor_sum(3, 3, 2, 2 * 2 + 1) == 6);

    // b = LLONG_MIN でも正規化中にあふれない
    assert(math::floor_sum_128(1, 1, 0, LLONG_MIN) == LLONG_MIN);

    // 答えが long long を超える。2^62 * (0 + 1 + 2 + 3) = 3 * 2^63 = 27670116110564327424
    const long long big = 1LL << 62;
    assert(math::floor_sum_128(4, 1, big, 0) == (__int128_t(3) << 63));
    assert(math::floor_sum(4, 1, big, 0) == LLONG_MIN);  // 3 * 2^63 mod 2^64 = 2^63 を符号付きで読んだ値
    assert(math::mod_sum(4, 1, big, 0) == 0);            // m = 1 なら余りはすべて 0

    std::printf("%lld %llu\n", math::floor_sum(5, 3, 2, 1), math::mod_sum(5, 3, 2, 1));
    std::printf("%lld %llu\n", math::floor_sum(4, 5, -3, 2), math::mod_sum(4, 5, -3, 2));
}
```

出力は次のとおりです。

```
7 4
-4 10
```

`floor_sum_128` の結果を表示するときは、[INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) の `operator<<` を使います。

## 仕様

```cpp
constexpr long long floor_sum(long long n, long long m, long long a, long long b);
constexpr __int128_t floor_sum_128(long long n, long long m, long long a, long long b);
constexpr unsigned long long mod_sum(long long n, long long m, long long a, long long b);
```

- 和を取る添字は $i=0,1,\dots,n-1$ の $n$ 個です。$n=0$ は空の和で、3 つとも 0 を返します。
- 入力は $0\le n<2^{32}$、$1\le m<2^{32}$ です。$a,b$ は `LLONG_MIN` から `LLONG_MAX` までの全域を使えます。$n,m$ が範囲外だと `assert` に失敗します。`NDEBUG` を定義すると検査されず、結果は保証されません。
- 床は負の方向への切り捨てです。$\lfloor -1/5\rfloor=-1$ で、C++ の `/` とは違います。余りは常に $[0,m)$ です。
- `floor_sum` は、厳密値の下位 64 bit を符号付きの `long long` として読んだ値です。厳密値が `long long` に収まれば、それがそのまま返ります。$0\le a,b<m$ なら厳密値は 0 以上 $n(n-1)/2$ 以下で、必ず収まります。$a$ が大きい、または負のときは収まらないことがあり、その場合は $2^{64}$ を法とした値です。収まるか分からないときは `floor_sum_128` を使います。
- `floor_sum_128` は、入力範囲のすべてで厳密な値を返します。厳密値の絶対値は $2^{127}$ 未満です。`__int128_t` は GCC / Clang の拡張型です。
- `mod_sum` の和は $n(m-1)$ 以下で $2^{64}$ 未満なので、`unsigned long long` に必ず収まり、常に厳密です。内部では $a\,n(n-1)/2+bn-m\cdot(\text{床和の下位 64 bit})$ を $2^{64}$ を法として計算します。
- 区間 $i=l,\dots,r-1$ の和は `floor_sum(r - l, m, a, b')`（$b'=al+b$）で求められます。$r-l<2^{32}$ と、$b'$ が `long long` に収まることが必要です。$al+b$ が収まっても、`a * l` 単独が `long long` をあふれることがあります。`__int128_t(a) * l + b` で計算し、`LLONG_MIN` 以上 `LLONG_MAX` 以下であることを確かめてから `long long` に変換してください。$i=1,\dots,n$ なら $l=1$ で、$b'=a+b$ も同じ注意が必要です。
- 3 つとも `constexpr` で、`static_assert` の中でも使えます。$m\ge2^{32}$ や $n<0$ は扱えません。

時間は $O(1+\log m)$ で、追加空間は $O(1)$ です。反復は高々 $\lfloor\log_2 m\rfloor+1$ 回で、1 回あたり通常は 32 bit の除算 3 回と数回の乗算です。転置の途中で法が 12 以下になると、残りの反復は固定表を 1 回引いて終わります。このときの除算は $n\bmod m$ と $\lfloor n/m\rfloor$ だけで、表はコンパイル時に作る 6,084 要素の `uint16_t`（約 12 KiB）です。入力ごとの追加空間は $O(1)$ のままです。$n=0$ や、正規化後の端点の値 $an+b$ が $m$ 未満のときは、反復せずに終わります。

## 仕組み

$F(n,m,a,b)=\sum_{i=0}^{n-1}\lfloor(ai+b)/m\rfloor$ と書きます。

**正規化。** $a,b$ を負の方向への切り捨てで分けます。余りは非負です。

$$F(n,m,a,b)=\left\lfloor\frac am\right\rfloor\frac{n(n-1)}{2}+\left\lfloor\frac bm\right\rfloor n+F(n,m,a\bmod m,b\bmod m)$$

以下は $0\le a,b<m$ とします。$a=0$ なら床和は 0 です。

**転置。** $i=n$ での商と余りを $q=\lfloor(an+b)/m\rfloor$、$r=(an+b)\bmod m$ とします。$F$ は格子点 $(i,j)$（$0\le i<n$、$1\le j\le\lfloor(ai+b)/m\rfloor$）の個数です。これを $j$ ごとに数え直すと、法と傾きが入れ替わります。

$$F(n,m,a,b)=\sum_{j=0}^{q-1}\left\lfloor\frac{mj+r}{a}\right\rfloor=F(q,a,m,r)$$

$m=ka+u$、$r=ta+r'$（$0\le u,r'<a$）と分けると、整数部分が外に出ます。

$$F(q,a,m,r)=k\frac{q(q-1)}{2}+tq+F(q,a,u,r')$$

法が $m$ から $a$、傾きが $a$ から $u=m\bmod a$ になるので、ユークリッドの互除法と同じ形です。

**両端の余り。** 新しい問題の始点側の余りは $r'$ で、終点 $j=q$ 側の余りは元の $b$ を $a$ で割った余り $b\bmod a$ です。終点の商も $n-kq-t+\lfloor b/a\rfloor$ と求まります。次の反復の $q$ を、$an+b$ のような 64 bit の値から計算し直す必要はありません。反復内の除算は $m/a$、$r/a$、$b/a$ の 3 つで、すべて 32 bit で互いに独立です。

**折り返し。** $u>a-u$ のときは、添字 $j=1,\dots,q-1$ を $j\mapsto q-j$ と逆順にして、傾きを $u$ から $a-u$ に置き換えます。$j=0$ の項の寄与は 0 なので、折り返す対象に含めません。実装が持つ $H=2F-q(n-1)+n$ は、折り返しの前後で変わりません。補正は反復ごとの加算だけで済みます。このとき始点側と終点側の余りが入れ替わり、終点の商は $q$ から元の終点の商を引いた値になります。次の傾きは $\min(u,a-u)\le a/2$ なので、傾きは反復ごとに半分以下になり、反復は高々 $\lfloor\log_2 m\rfloor+1$ 回で終わります。

**小さい法の打ち切り。** 反復中の法 $m$ が 12 以下になったら、折り返しを続けず固定表で終わらせます。反復中の値 $H(n)=2F(n)-q(n-1)+n$ を $n$ の関数とみなすと（$a,b,m$ は固定、$q=\lfloor(an+b)/m\rfloor$）、$r=(an+b)\bmod m$ は $n$ について周期 $m$ で、次が成り立ちます。

$$H(n+m)-H(n)=r+2F(m)-a(m-1)+m-b$$

右辺は $r$ 以外が $n$ に依存しません。そこで、$1\le m\le12$、$0\le a,b<m$ のすべての組について、$H(0),\dots,H(m-1)$ と、定数部分 $2F(m)-a(m-1)+m-b$ を表に持ちます。値は 8 bit に収まるので、1 要素の下位 8 bit に $H$、上位 8 bit に定数部分を入れます。$n$ を $n\bmod m$ と $\lfloor n/m\rfloor$ に分けると、$H(n)$ は表の $H(n\bmod m)$ に $\lfloor n/m\rfloor$ 周期分の増分 $r+(\text{定数部分})$ を足した値です。ここから $F$ が復元できます。表の全組は `tests/acl_math.cpp` が検査しています。

**値の保持。** 補正式に $1/2$ が現れるので、反復中は $2F$ を $2^{64}$ を法として足し、最後に 2 で割ります。$0\le a,b<m$ なら $2F\le n(n-1)<2^{64}$ なので、法を取っても $2F$ は厳密に復元できます。正規化で足す項は、`floor_sum` と `mod_sum` では $2^{64}$ を法として、`floor_sum_128` では `__int128_t` で足します。

## 検証

- [tests/acl_math.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/acl_math.cpp)（通常の回帰テストで、公開 HTML には含まれません）は、$n\le64$ では愚直な和と、それより大きい $n$ では正規化した係数の `atcoder::floor_sum` と比べます。$a,b$ は `LLONG_MIN`、`LLONG_MAX` などの境界値と乱数、$m$ は 1 から `UINT32_MAX`、$n$ は 0 から $2^{32}-1$ までです。`floor_sum_128` と `mod_sum` の値、`floor_sum` と `atcoder::floor_sum` の一致を確かめます。
- Library Checker の [Sum of Floor of Linear](https://judge.yosupo.jp/problem/sum_of_floor_of_linear) を、[sum_of_floor_of_linear.test.cpp](https://mkr33m.github.io/mkreem_library/tests/verify/math/sum_of_floor_of_linear.test.cpp.html) で `math::floor_sum` を使って検証しています。
