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
- 区間 $i=l,\dots,r-1$ の和は `floor_sum(r - l, m, a, c)`（$c=al+b$）で求められます。$r-l<2^{32}$ と、$c$ が `long long` に収まることが必要です。$al+b$ が収まっても、`a * l` 単独が `long long` をあふれることがあります。`__int128_t(a) * l + b` で計算し、`LLONG_MIN` 以上 `LLONG_MAX` 以下であることを確かめてから `long long` に変換してください。$i=1,\dots,n$ なら $l=1$ で、$c=a+b$ も同じ注意が必要です。
- 3 つとも `constexpr` で、`static_assert` の中でも使えます。内部で `__uint128_t` を使うため、GCC / Clang が前提です。$m\ge2^{32}$ や $n<0$ は扱えません。

時間は $O(1+\log m)$ で、追加空間は $O(1)$ です。反復ごとに法が半分以下になるので、反復は高々 $\lfloor\log_2 m\rfloor+1$ 回です。1 回の反復は 32 bit の除算 3 回（商と余りを同時に得ます）と数回の乗算で、3 つの除算は互いに独立です。法が 32 以下になると、固定表から 2 要素を読んで除算を使わずに終わります。表はコンパイル時に作る約 11 KiB の定数で、入力ごとの追加空間は $O(1)$ のままです。$n=0$ や、正規化後の端点の値 $an+b$ が $m$ 未満のときは、反復せずに終わります。

## 仕組み

$F(n,m,a,b)=\sum_{i=0}^{n-1}\lfloor(ai+b)/m\rfloor$ と書きます。

**正規化。** $a,b$ を負の方向への切り捨てで分けます。余りは非負です。

$$F(n,m,a,b)=\left\lfloor\frac am\right\rfloor\frac{n(n-1)}{2}+\left\lfloor\frac bm\right\rfloor n+F(n,m,a\bmod m,b\bmod m)$$

以下は $0\le a,b<m$ とします。$a=0$ なら床和は 0 です。状態 $(n,m,a,b)$ について $q=\lfloor(an+b)/m\rfloor$、$r=(an+b)\bmod m$ を持ち、反復は次の順に進みます。

1. $a>m/2$ なら折り返して $a\le m/2$ にします（初回も同じです）。折り返しの後に $q=0$ なら $F=0$ で終わります。
2. $m\le32$ なら、固定表から $F$ を求めて終わります。
3. そうでなければ転置して、法 $a$、傾き $m\bmod a$ の問題に移ります。

**転置。** $q$、$r$ は $i=n$ での商と余りです。$F$ は格子点 $(i,j)$（$0\le i<n$、$1\le j\le\lfloor(ai+b)/m\rfloor$）の個数です。これを $j$ ごとに数え直すと、法と傾きが入れ替わります。

$$F(n,m,a,b)=\sum_{j=0}^{q-1}\left\lfloor\frac{mj+r}{a}\right\rfloor=F(q,a,m,r)$$

$m=ka+u$、$r=ta+s$（$0\le u,s<a$）と分けると、整数部分が外に出ます。

$$F(q,a,m,r)=k\frac{q(q-1)}{2}+tq+F(q,a,u,s)$$

法が $m$ から $a$、傾きが $a$ から $u=m\bmod a$ になるので、ユークリッドの互除法と同じ形です。

**両端の余り。** 新しい問題 $(q,a,u,s)$ の始点側の余りは $s$ です。終点 $j=q$ 側は、$uq+s=mq+r-a(kq+t)=an+b-a(kq+t)$ より、商が $p=n-kq-t+\lfloor b/a\rfloor$、余りが $b\bmod a$ です。次の反復の $q$ を、$an+b$ のような 64 bit の値から計算し直す必要はありません。反復内の除算は $m/a$、$r/a$、$b/a$ の 3 つで、すべて 32 bit で互いに独立です。

**折り返し。** $a>m-a$ のときは、添字 $i=1,\dots,n-1$ を $i\mapsto n-i$ と逆順にして、傾きを $m-a$ に置き換えます。初回の反復も同じです。$an+b=qm+r$ より、次が成り立ちます。

$$\left\lfloor\frac{a(n-i)+b}{m}\right\rfloor=q-i+\left\lfloor\frac{(m-a)i+r}{m}\right\rfloor$$

$i=0$ の項はどちらの問題でも 0 なので、$i=1,\dots,n-1$ で足すと次の式になります。

$$F(n,m,a,b)=q(n-1)-\frac{n(n-1)}{2}+F(n,m,m-a,r)$$

折り返した問題の始点の余りは $r$ です。終点は $(m-a)n+r=m(n-q)+b$ より、商が $n-q$、余りが $b$ です。つまり両端の余りが入れ替わります。この入れ替えは実際には行わず、入れ替わっているかどうかの向きだけを持ちます。向きは折り返すたびに反転し、転置では変わりません。

補正には $H(n,m,a,b)=2F(n,m,a,b)-q(n-1)+n$ を使います。上の式を代入すると $H(n,m,m-a,r)=H(n,m,a,b)$ で、折り返しの前後で $H$ は変わりません。補正は反復ごとの加算だけで済みます。折り返しで次の法 $a$ は $m/2$ 以下になるので、法は反復ごとに半分以下になり、反復は高々 $\lfloor\log_2 m\rfloor+1$ 回で終わります。

**転置の補正。** 転置 $(n,m,a,b)\to(q,a,u,s)$ では、$H(q,a,u,s)=2F(q,a,u,s)-p(q-1)+q$ です。$F(n,m,a,b)=kq(q-1)/2+tq+F(q,a,u,s)$ を $H(n,m,a,b)$ に代入して差を取ると、$kq(q-1)$ と $n$ を含む項が打ち消し合って、$v=\lfloor b/a\rfloor$ として次が残ります。

$$H(n,m,a,b)-H(q,a,u,s)=2tq-(t-v)(q-1)=q(v+t)+(t-v)$$

そこで、元の問題の $2F$ が累積 $T$ と現在の状態の $H$ の和 $2F=T+H$ になるように $T$ を持ちます。初期値は $H$ の定義から $T=q(n-1)-n$ で、転置のたびに上の差を足します。折り返しでは $H$ が変わらないので $T$ も変わりません。$q=0$ なら $F=0$ で $H=n$ です。$m\le32$ のときの $H$ は、次の「小さい法の打ち切り」で求めます。

向きが逆のときは、始点の余りが $r$、終点の余りが $b$ なので、$t$ と $v$ の役割が入れ替わります。差は $q(v+t)-(t-v)$、終点の商は $p=n-kq+t-v$ となり、$t-v$ の符号だけが反転します。ここで $t=\lfloor r/a\rfloor$、$v=\lfloor b/a\rfloor$ は、保持している余りから計算した値です。

**小さい法の打ち切り。** 折り返しの後に法 $m$ が 32 以下なら、転置を続けず固定表で終わらせます。このとき $1\le a\le\lfloor m/2\rfloor$ です。余りの列を $x_i=(ai+b)\bmod m$ とします（$x_0=b$、$x_n=r$）。$mF=an(n-1)/2+nb-\sum_{i=0}^{n-1}x_i$ に $an=qm+r-b$ を代入して整理すると、次の式になります。

$$mH=mn+(n+1)b+(n-1)r-2\sum_{i=0}^{n-1}x_i$$

和を両端の値だけで表します。$g=\gcd(a,m)$、$c=b\bmod g$ とします。$g$ は $a$ と $m$ を割り切るので、すべての $x_i$ は $c$ と $g$ を法として合同です。$a/g$ と $m/g$ は互いに素なので、$x\mapsto(x+a)\bmod m$ は $c,c+g,\dots,c+m-g$ の $m/g$ 個をちょうど 1 周します。この周の上で、関数 $D$ を $D(c)=512$ と次の差分で定めます。

$$D(x_{i+1})-D(x_i)=x_i+x_{i+1}-2c+g-m$$

周上の余りの和は $\frac{m}{g}\cdot\frac{2c+m-g}{2}$ なので、1 周の差分の総和は 0 で、$D$ は矛盾なく定まります。差分を $i=0,\dots,n-1$ で足すと次の式を得ます。

$$D(r)-D(b)=2\sum_{i=0}^{n-1}x_i+r-b-n(2c-g+m)$$

これを先の式に代入すると和が消えます。$C(x)=2(x-c)+g$ とすると、次のとおりです。

$$mH=n(b+r-2c+g)+D(b)-D(r)=\frac{n\bigl(C(b)+C(r)\bigr)}{2}+D(b)-D(r)$$

向きが逆のときは始点の余りが $r$、終点の余りが $b$ なので、$D$ の差の符号が反転します（$C$ の項は対称です）。

**表と除算。** $C(x)$ と $D(x)$ は端点 1 つの余りだけで決まるので、$(m,a,x)$ ごとに表に持てます。対象は $2\le m\le32$、$1\le a\le\lfloor m/2\rfloor$、$0\le x<m$ で、法ごとに $m\lfloor m/2\rfloor$ 要素です。1 要素は 16 bit で、上位 6 bit が $C$、下位 10 bit が $D$ です。$g=1$ のとき $C(x)$ は最大 $2m-1$ になり、6 bit（63 以下）に収まる最大の法が 32 です。これが打ち切りの上限です。$D$ の範囲 $0\le D<1024$ は、表の構築時に `assert` で確かめられます。

$mH$ は 64 bit に収まります。$1\le i\le n-1$ について、$x=(ai+b)/m$、$y=(a(n-i)+b)/m$ とします。$\lfloor x\rfloor+\lfloor y\rfloor\le\lfloor x+y\rfloor\le\lfloor x\rfloor+\lfloor y\rfloor+1$ で、$x+y=q+(r+b)/m$、$0\le(r+b)/m<2$ なので、$\lfloor x\rfloor+\lfloor y\rfloor$ は $q-1$ 以上 $q+1$ 以下です。$i=1,\dots,n-1$ で足すと $(n-1)(q-1)\le2F\le(n-1)(q+1)$ なので、$1\le H\le2n-1$ です。$n<2^{32}$、$m\le32$ より $0<mH<2^{38}$ です。

$mH$ は $m$ の倍数なので、除算は $\lceil2^{64}/m\rceil$ の乗算で置き換えられます。$\lceil2^{64}/m\rceil=(2^{64}+e)/m$（$0\le e<m$）とすると、$mH$ を掛けた値は $H(2^{64}+e)$ です。$He<mH<2^{64}$ なので、積の上位 64 bit はちょうど $H$ になります。表の 2 要素と乗算だけで $H$ が厳密に求まり、$F=(T+H)/2$ が得られます。

**値の保持。** $2F$ の形のまま累積 $T$ を $2^{64}$ を法として足し、最後に 2 で割ります。$0\le a,b<m$ なら $2F\le n(n-1)<2^{64}$ なので、法を取っても $2F$ は厳密に復元できます。折り返しの商 $n-q$ や転置後の商 $p$ は、真の値が 32 bit に収まるので、32 bit の符号なし演算が $2^{32}$ を法としてあふれても（$n=2^{32}-1$ の折り返しで $n+1$ があふれる場合を含みます）正しい値になります。正規化で足す項は、`floor_sum` と `mod_sum` では $2^{64}$ を法として、`floor_sum_128` では `__int128_t` で足します。

**計算例。** 使用例の `floor_sum(5, 3, 2, 1)`（$n=5$、$m=3$、$a=2$、$b=1$）を追います。$an+b=11$ より $q=3$、$r=2$ で、$T=q(n-1)-n=7$ です。$a=2>m-a=1$ なので折り返し、$a=1$、$q=n-q=2$ になり、向きは逆です。$m=3\le32$ なので表に進みます。$m=3$、$a=1$ では $g=1$、$c=0$、$C(x)=2x+1$、$D(0)=512$、$D(1)=511$、$D(2)=512$ です。始点の余りは $r=2$、終点の余りは $b=1$ なので $mH=5\cdot(C(2)+C(1))/2+D(2)-D(1)=5\cdot4+1=21$、$H=7$ です。$2F=T+H=14$ より $F=7$ で、使用例の値と一致します。

## 検証

- [tests/acl_math.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/acl_math.cpp)（通常の回帰テストで、公開 HTML には含まれません）は、$n\le64$ では愚直な和と、それより大きい $n$ では正規化した係数の `atcoder::floor_sum` と比べます。$a,b$ は `LLONG_MIN`、`LLONG_MAX` などの境界値と乱数、$m$ は 1 から `UINT32_MAX`、$n$ は 0 から $2^{32}-1$ までです。`floor_sum_128` と `mod_sum` の値、`floor_sum` と `atcoder::floor_sum` の一致を確かめます。
- 表を使う範囲では、$1\le m\le33$ のすべての $(a,b)$（$a>m/2$ の折り返しを含みます）と $n\bmod m$ について、$n=2m+d$ と $n$ が $2^{32}$ 付近の 2 通りで検査します。$m=33$ は表の直後で、通常の転置に進みます。$m=32$ と $33$ の境界は `static_assert` でも確かめます。
- $n=2^{32}-1$ で折り返しの $n+1$ があふれる入力、初回から折り返す入力、折り返しが続いて向きが切り替わる入力も検査します。
- Library Checker の [Sum of Floor of Linear](https://judge.yosupo.jp/problem/sum_of_floor_of_linear) を、[sum_of_floor_of_linear.test.cpp](https://mkr33m.github.io/mkreem_library/tests/verify/math/sum_of_floor_of_linear.test.cpp.html) で `math::floor_sum` を使って検証しています。
