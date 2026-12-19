---
title: 約数列の組み立て
documentation_of: //Math/detail/divisors.hpp
---

## 概要

[enum_divisors](../enum_divisors.hpp.html) と [osa_k](../osa_k.hpp.html) の `enum_divisors` が共有する、素因数分解の結果から約数を昇順に並べる実装です。このヘッダーを直接使わず、公開ヘッダーをインクルードしてください。

| やりたいこと | 使うもの |
| --- | --- |
| 単発の整数の約数を昇順に列挙したい | [enum_divisors](../enum_divisors.hpp.html) |
| 上限以下の多数の整数の約数を昇順に列挙したい | [osa_k](../osa_k.hpp.html) の `enum_divisors` |

## 使用例

```cpp
#include <cassert>
#include <vector>
#include "Math/enum_divisors.hpp"
#include "Math/osa_k.hpp"

int main() {
    const std::vector<long long> expected{1, 2, 3, 4, 6, 12};
    assert(enum_divisors(12LL) == expected);
    osa_k table(100);
    assert(table.enum_divisors(12) == expected);
}
```

## 仕様

```cpp
template<class T, class It>
std::vector<T> divisors_detail::sorted_divisors(It first, It last);
```

`[first, last)` は、素数の昇順に並んだ `(素数, 正の指数)` のランダムアクセス範囲です。範囲が空なら $N=1$ として `{1}` を返します。約数はすべて `T` に収まる必要があります。時間は $O(\tau(N))$ です。出力のほかに $O(\tau(N))$ の作業領域を使い、小さいときは固定長の配列、大きいときは最大 $\lfloor\tau(N)/2\rfloor$ 個の動的配列です。$\tau(N)$ は正の約数の個数です。

## アルゴリズム

素因数を小さい順に一つずつ取り込みます。取り込む前の約数の昇順列を $D$、その素数を $p$、指数を $e$ とすると、新しい列は $D,\ pD,\ \ldots,\ p^eD$ の和集合の昇順列です。出力と作業領域を段ごとに交互に使い、最後の書き込み先が出力になるようにします。各段で列の長さは 2 倍以上になるため、作業領域は $\tau(N)/2$ 個で足ります。個数が 1、2、4（異なる素数 2 個）、8（異なる素数 3 個）の場合は、結果を直接書き出します。

### 列が重ならない場合

$D$ の最大値が $p$ より小さければ、$D,\ pD,\ \ldots$ の各ブロックは重ならず、この順にそのまま昇順です。ブロックを順に書き込むだけで済みます。

### 列が重なる場合

$D$ を整数 $M$ の約数全体の昇順列とし、$n=|D|$ とします。約数の対称性から $D_i\cdot D_{n-1-i}=M$ です。$D$ と $sD$（$s$ は掛ける素数冪）をマージするとき、小さい側から決まる要素に対し、それと対になる大きい側の要素は除算なしで求まります。

- 次の小さい要素が $D_i$ なら、対は $sD_{n-1-i}$ です。
- 次の小さい要素が $sD_j$ なら、対は $D_{n-1-j}$ です。

そこで先頭と末尾から同時に書き込み、両側が出会ったら終了します。これが `double_block` で、指数 $e=1$ の場合に使います。

$e\ge2$ の場合は `expand_powers` が、ブロック数 $m=e+1$ について再帰的に作ります。

- $m$ が偶数なら、まず $m/2$ ブロック分 $D,\ pD,\ \ldots,\ p^{m/2-1}D$ を作ります。これを $p^{m/2}$ 倍した列とマージします。
- $m$ が奇数なら、元の $D$ を末尾に退避し、$m-1$ ブロック分を同様に作ります。最後に退避した $D$ の $p^{m-1}$ 倍を、後ろから挿入して昇順を保ちます。$D$ に 1 が含まれるので、挿入の途中で先頭を越えることはありません。

いずれの場合も各要素の移動は定数回で、全体は $O(\tau(N))$ 時間です。
