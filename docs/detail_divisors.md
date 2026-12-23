---
title: 約数列の組み立て
documentation_of: //Math/detail/divisors.hpp
---

## 概要

[enum_divisors](../enum_divisors.hpp.html) と [osa_k](../osa_k.hpp.html) の `enum_divisors` および `enum_divisors_into` が共有する、素因数分解の結果から約数を昇順に並べる実装です。このヘッダーを直接使わず、公開ヘッダーをインクルードしてください。

| やりたいこと | 使うもの |
| --- | --- |
| 単発の整数の約数を昇順に列挙したい | [enum_divisors](../enum_divisors.hpp.html)。出力用の `vector` を使い回すなら `enum_divisors_into` |
| 上限以下の多数の整数の約数を昇順に列挙したい | [osa_k](../osa_k.hpp.html) の `enum_divisors`。出力用の `vector` を使い回すなら `enum_divisors_into` |

`osa_k` の `enum_divisors_unsorted` と `enum_divisors_unsorted_into` は DFS 順に並べます。このヘッダーは使いません。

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

    // 出力用の vector を上書きして使い回す
    std::vector<long long> divisors;
    divisors.reserve(16);
    enum_divisors_into(12LL, divisors);
    assert(divisors == expected);
    table.enum_divisors_into(30, divisors);
    assert(divisors == std::vector<long long>({1, 2, 3, 5, 6, 10, 15, 30}));
}
```

## 仕様

```cpp
template<class T, class It>
void divisors_detail::sorted_divisors_into(It first, It last, std::vector<T>& res);

template<class T, class It>
std::vector<T> divisors_detail::sorted_divisors(It first, It last);
```

`[first, last)` は、素数の昇順に並んだ `(素数, 正の指数)` のランダムアクセス範囲です。各要素は `std::pair` のように、構造化束縛で素数と指数に分けられる型にします。範囲が空なら $N=1$ として `{1}` にします。約数はすべて `T` に収まる必要があります。$\tau(N)$ は正の約数の個数です。

`sorted_divisors_into` は `res` を約数の昇順列で上書きします。`res` の容量が $\tau(N)$ 以上なら、出力用の再確保は不要です。足りないときは再確保します。`sorted_divisors` は新しい `std::vector` に `sorted_divisors_into` で書き込んで返します。素因数分解後の時間は $O(\tau(N))$ です。

作業用の配列は、出力とは別です。後述の直接書き出しでは使いません。それ以外では要素数が最大 $\lfloor\tau(N)/2\rfloor$ の配列を使い、$\lfloor\tau(N)/2\rfloor$ が `sizeof(T) <= 4` なら 512 以下、それ以外の `T` なら 256 以下のときは固定長の配列で足ります。このときは動的確保しません。これを超えるときだけ、動的確保を 1 本行います。出力の再利用は出力用の確保にだけ関わり、作業用の配列は呼び出しごとに用意します。

`tests/factorization.cpp` は、公開 API を通して、確保済みの `vector` のデータの先頭が変わらないことを確認します。

## アルゴリズム

素因数を小さい順に一つずつ取り込みます。取り込む前の約数の昇順列を $D$、その素数を $p$、指数を $e$ とすると、新しい列は $D,\ pD,\ \ldots,\ p^eD$ の和集合の昇順列です。出力と作業領域を段ごとに交互に使い、最後の書き込み先が出力になるようにします。素数の個数が偶数のときは、最初の段を作業領域に書きます。各段で列の長さは 2 倍以上になるため、作業領域は $\lfloor\tau(N)/2\rfloor$ 個で足ります。個数が 1、2、4（異なる素数 2 個）、6（異なる素数 2 個で指数が 1 と 2）、8（異なる素数 3 個）の場合は、作業領域を使わず結果を直接書き出します。

### 列が重ならない場合

$D$ の最大値が $p$ より小さければ、$D,\ pD,\ \ldots$ の各ブロックは値域が重ならず、この順にそのまま昇順です。ブロックを順に書き込むだけで済みます。

### 列が重なる場合

$D$ を整数 $M$ の約数全体の昇順列とし、その長さを $n$ とします。約数の対称性から $D_i\cdot D_{n-1-i}=M$ です。$D$ と $sD$（$s$ は掛ける素数冪）をマージするとき、小さい側から決まる要素に対し、それと対になる大きい側の要素は除算なしで求まります。

- 次の小さい要素が $D_i$ なら、対は $sD_{n-1-i}$ です。
- 次の小さい要素が $sD_j$ なら、対は $D_{n-1-j}$ です。

そこで先頭と末尾から同時に書き込み、両側が出会ったら終了します。出力長は $2n$ なので、$n$ 組を決めれば終わります。これが `double_block` です。指数 $e=1$ ならこの 1 回で済みます。

#### 長い列の分割

$n\ge128$ の `double_block` は、$h=\lfloor n/2\rfloor$ として、$n$ 組を前半の $h$ 組と後半の $h$ 組に分けます。前後の 2 本は互いに独立なマージで、同じループの中で交互に進めます。スレッドは使いません。

- 前半は $D$ と $sD$ の先頭から始め、小さい側から $k=0,\ldots,h-1$ 番目の要素とその対を決めます。
- 後半は $k=h,\ldots,2h-1$ 番目を決めます。開始位置は、小さい側 $h$ 個のうち $D$ 由来の個数で決まります。$sD_j>D_j$ なので $D$ 由来は少なくとも半数あり、$\lfloor h/2\rfloor$ から $h$ の範囲を二分探索します。$D$ と $sD$ は共通の要素を持たないため、位置は一意に決まります。
- $n$ が奇数なら、後半のマージをもう 1 組だけ進めます。

$n<128$ では、1 本のマージで $n$ 組を決めます。

#### 指数が 2 以上の場合

$e\ge2$ の場合は `expand_powers` が、ブロック数 $m=e+1$ について再帰的に作ります。$m=2$ は `double_block` 1 回です。

- $m$ が偶数なら、まず $m/2$ ブロック分 $D,\ pD,\ \ldots,\ p^{m/2-1}D$ を作ります。これを $p^{m/2}$ 倍した列と `double_block` でマージします。
- $m$ が奇数なら、元の $D$ を出力の末尾に退避し、$m-1$ ブロック分を同様に作ります。作業領域は再帰の途中で書き換わるので、$D$ を戻してから、$D$ の $p^{m-1}$ 倍を後ろから挿入して昇順を保ちます。$m=3$ は作業領域が変わらないので、退避しません。$D$ に 1 が含まれるので、挿入の途中で先頭を越えることはありません。

実装が比較するのは値域の重なりです。$D$ は $p$ を因数に持たない約数だけからなるので、$p^iD$ の各ブロックに同じ値は含まれず、マージで値が等しい要素の処理は不要です。

計算量は次のとおりです。個々の要素の移動回数は定数ではありません。たとえば $1$ のような小さい要素は、複数の段で繰り返し移動します。

- 1 回のマージや挿入にかかる時間は、その出力長に比例します。長い列の二分探索は $O(\log n)$ で、この時間に含まれます。退避と復元の複写は、元の列の長さに比例します。
- ブロック数 $m$ は、再帰を高々 2 段降りると $m/2$ 以下になります。$m$ が偶数なら次の段で $m/2$、奇数なら $m-1$ を経て $(m-1)/2$ です。各段の出力長はブロック数に比例するので、全段の出力長の和は最上段の出力長の定数倍です。
- よって、素因数 1 個の追加にかかる時間は、追加後の約数個数に比例します。
- 素因数を追加するたびに列の長さは 2 倍以上になります。各追加後の長さの和は、最後の長さ $\tau(N)$ の 2 倍以下です。

したがって、素因数分解後の全体は $O(\tau(N))$ 時間です。
