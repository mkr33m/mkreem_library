---
title: StaticRMQ
documentation_of: //DataStructure/StaticRMQ.hpp
---

## 概要

更新のない列に対して、区間 $[l,r)$ の**最小値**と、その**最左の添字**を $O(1)$ で返す表です。最小値が複数あるときは、添字が最も小さい要素を選びます。区間最小値（RMQ）の値だけでなく、どこにあるかも必要なときに使います。

要素の大小は `S` の `operator<` だけで決めます。`<` は狭義弱順序でなければなりません。`double` の `NaN` を含む列は、`<` が狭義弱順序にならないため使えません。

| 状況 | 使うもの |
| --- | --- |
| 静的な列の最小値、最小値の最左位置 | `StaticRMQ` |
| 最大、gcd、AND、OR など最小以外の冪等な演算 | [SparseTable](https://mkr33m.github.io/mkreem_library/DataStructure/SparseTable.hpp.html) |
| 更新がある、または和・XOR などの演算 | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |

`SparseTable` は演算を差し替えられますが、構築の時間と領域は $O(N\log N)$ です。`StaticRMQ` は最小に限る代わりに、構築と新規領域が $O(N+M\log(M+1))$（$M=\lceil N/B\rceil$、$B$ はブロック幅で既定は $64$）で済み、最小値の位置も直接返せます。

C++17 以降で使えます。

## 使用例

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "DataStructure/StaticRMQ.hpp"

int main() {
    std::vector<int> a = {5, 2, 8, 2, 7, 1, 6, 1};
    StaticRMQ<int> rmq(a);                    // a をコピーして構築

    std::cout << rmq.prod(0, 4) << ' ' << rmq.argmin(0, 4) << '\n';              // 2 1
    std::cout << rmq.prod(2, 4) << ' ' << rmq.argmin(2, 4) << '\n';              // 2 3
    std::cout << rmq.all_prod() << ' ' << rmq.argmin(0, rmq.size()) << '\n';     // 1 5
    std::cout << rmq.get(4) << '\n';                                             // 7

    StaticRMQ<int> other;                     // 長さ 0
    other.build(std::move(a));                // 移動して構築
    std::cout << other.argmin(6, 8) << '\n';  // 7
}
```

$[0,4)$ は $[5,2,8,2]$ で、最小値 $2$ が添字 $1$ と $3$ にあるため、`argmin` は左の $1$ を返します。全体 $[0,8)$ では最小値 $1$ が添字 $5$ と $7$ にあり、$5$ を返します。

## 操作早見表

区間は半開 $[l,r)$、添字は $0$ 始まりです。$N$ は長さ、$B$ はブロック幅（既定 $64$）、$M=\lceil N/B\rceil$ です。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `StaticRMQ<S>()` | 長さ $0$ の空の表を作ります。 | $O(1)$ |
| `StaticRMQ<S>(std::vector<S> v)` | `v` から構築します。`explicit` で、値渡しです。 | $O(N+M\log(M+1))$ |
| `build(std::vector<S> v)` | `v` で作り直します。以前の内容は捨てます。 | $O(N+M\log(M+1))$ |
| `size()` / `empty()` | 長さ、長さが $0$ かを返します。 | $O(1)$ |
| `get(i)` | `v[i]` を返します。 | $O(1)$ |
| `prod(l, r)` | 区間 $[l,r)$ の最小値を返します。 | $O(1)$ |
| `argmin(l, r)` | 区間 $[l,r)$ の最小値の最左の添字を返します。 | $O(1)$ |
| `all_prod()` | `prod(0, N)` を返します。 | $O(1)$ |

`size()` と `argmin` の戻り値は `int`、`empty()` は `bool` です。`prod`、`get`、`all_prod` は `S` を値で返します。

## 仕様と注意

```cpp
template<class S, int BlockSize = 64>
class StaticRMQ;
```

- **ブロック幅**: 第 2 テンプレート引数 `BlockSize`（$B$）で指定します。使えるのは $8, 16, 32, 64, 128, 256$ だけで、それ以外は `static_assert` でコンパイルエラーになります。省略すると $64$ です。例えば `StaticRMQ<int, 128>` と書きます。

- **順序**: 比較は `<` だけを使い、`==` は使いません。`a < b` も `b < a` も偽の要素は同値とみなし、その中で添字が最小のものを選びます。
- **戻り値**: `prod(l, r)` は `get(argmin(l, r))` と同じ値です。同値でも見分けられる型（例えば `<` がキーだけを比べる構造体や、`-0.0` と `0.0`）でも、返るのは最左の要素です。
- **`S` の条件**: `prod`、`get`、`all_prod` は値を取り出して返すので、コピー構築可能である必要があります。`argmin` だけを使うなら必須ではありません。デフォルト構築や代入は使いません。
- **渡し方**: コンストラクタと `build` は `std::vector<S>` を値で受けます。左辺値を渡すとコピーされるので、元の列が不要なら `StaticRMQ<int> rmq(std::move(a));` とすると、列を移動できます。表は列の中身を自分で持つので、構築後に元の `vector` を変えても影響しません。
- **範囲**: `get(i)` は $0\le i<N$、`prod(l, r)` と `argmin(l, r)` は $0\le l<r\le N$ が必要です。**長さ $0$ の区間は不正**で、`all_prod()` も $N\ge1$ が必要です。空の表に呼ぶことは `prod(0, 0)` と同じで不正です。いずれも `assert` で検出し、失敗を返す値はありません。
- **長さ**: $N$ は `int` に収まる必要があります（`build` の `assert`）。
- **更新はできません**。値を変えるときは `build` で作り直します。
- **計算量**: 幅 $B$ のブロックに分けると、ブロック数は $M=\lceil N/B\rceil$ です。構築と新しく確保する領域は $O(N+M\log(M+1))$ です。クエリは $B$ を固定した定数として $O(1)$ ですが、長さが $9$ 以上で、区間が同じブロックに収まるときは、最大 $B$ 要素を走査します。$B$ を大きくするとブロック間の表は小さくなりますが、同じブロック内の走査が長くなることがあります。幅ごとの速さの比較は `benchmarks/static_rmq.cpp` で試せます。

## 仕組み

列を幅 $B$（既定 $64$）のブロックに分け、次の 3 つで区間を求めます。

1. 各ブロックの最小値を `SparseTable` と同じ方式の表に載せ、完全に含まれるブロックの範囲の最小を $O(1)$ で求めます。
2. 各位置について、自分のブロック内での「先頭からの最小位置」と「末尾までの最小位置」を覚えておき、区間の両端の不完全なブロックを $O(1)$ で扱います。
3. 長さ $8$ 以下の区間は、両端から重複を許して全要素を覆う $2$ 組の範囲を調べて求めます。同じブロックに収まる長さ $9$ 以上の区間は、直接走査します。

どの段階でも、比較で同値なら左の要素を選ぶので、最左の添字が得られます。

## Verify

- Library Checker Static RMQ: `prod` で最小値を答えます（`tests/verify/static_rmq/staticrmq.test.cpp`）。
- 回帰テスト: `tests/static_rmq.cpp`（短い列の全区間、ブロック境界付近の長さ、大きな列の無作為な区間を素朴な計算と比べます。同値の最小値、`bool`、`-0.0` と `0.0`、デフォルト構築・代入のできない型も確かめます）。
