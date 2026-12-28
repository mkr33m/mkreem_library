---
title: SparseMatrix
documentation_of: //Math/SparseMatrix.hpp
---

非零成分だけを列挙できる行列を行ごとにまとめて保存します。同じ行列をベクトルに何度も掛ける場合に適しています。行列同士の積は密になることがあるので、結果を [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) で返します。

## 使用例

```cpp
#include "Math/SparseMatrix.hpp"
#include <cassert>

int main() {
    using S = SparseMatrix<AddMulOps<int>>;
    S a(2, 3, { {0, 2, 3}, {0, 2, 1}, {1, 0, 2} });
    auto v = a.apply({5, 0, 7});
    assert(v[0] == 28 && v[1] == 10);
    S b(3, 2, { {2, 0, 2}, {0, 1, 1} });
    auto c = a * b;
    assert(c(0, 0) == 8 && c(1, 1) == 2);
}
```

## API

$A$ は $N\times M$、登録した項数を $z$ とします。

| 呼び出し | 戻り値・内容 | 時間 |
| --- | --- | --- |
| `SparseMatrix<Ops>(n,m,entries)` | `Entry{row,col,value}` の vector から CSR 形式を構築 | $O(1+N+z)$ |
| `rows()`, `cols()` | 行数、列数 | $O(1)$ |
| `apply(x)` | 長さ $M$ の列ベクトルから長さ $N$ の `std::vector<T>` を返す | $O(1+N+z)$ |
| `A * B`、右辺が密 | $M\times L$ 行列との積 | $O(1+N+z+(N+z)L)$ |
| 同上、`AddMulOps<T>` で `T` が自前の `StaticModInt<M>`（`ModInt998244353` など）、または同等の演算を持つ固定法の型 | 遅延剰余で計算。条件を満たすと `Matrix` にして通常の積に任せる | 同上 |
| `A * B`、右辺が疎 | 各項 $(i,k)$ に対し $B$ の第 $k$ 行の項だけをたどる | $O(1+N+NL+z+\sum_{(i,k)} z_k)$ |

## 制約と注意点

`Ops` は [半環](https://mkr33m.github.io/mkreem_library/Others/Ops.hpp.html) を指定します。寸法は非負の `int` で、負なら `std::length_error` です。行・列は 0 始まりの有効な添字とし、範囲外は `assert` で検査するだけです。積は $a_{ik}\otimes b_{kj}$ の順を保ち、乗法の可換性は不要です。

演算は $A$ が左辺の `A.apply(x)`, `A*B` だけで、`Matrix * SparseMatrix`、累乗、更新はありません。$A^kv$ が必要なら `apply` を $k$ 回呼びます。積は常に `Matrix` を返します。ベクトル長は $M$、右辺の行数は $M$ で、一致しなければ `assert` で検査するだけです。入力順は任意です。同じ位置を複数回登録すると各項が加法で重なります。明示的な零や重複も格納します。構築後の更新はありません。

$z_k$ は右辺の第 $k$ 行の登録数です。本体は $O(1+N+z)$、ベクトル積の結果は $O(1+N)$、行列積の結果は $O(1+NL)$ 空間を使います。

## 固定法の剰余整数型での疎 × 密

`Ops` が `AddMulOps<T>` で、`T` が自前の [`StaticModInt<M>`](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) のときに、右辺が密な積を次のように計算します。`Math/detail/modint_traits.hpp` が要求する演算（`mod()`、`raw`、`val()`、`inv()`、`pow` など）がそろう固定法の外部型（ACL の `static_modint` を含む）も同じ経路です。実行時に法を決める `DynamicModInt<Id>` は対象外で、一般の `Ops` として計算します。`apply` と疎 × 疎、それ以外の `Ops` は上の表のとおりです。

- 各行の項を、$L$ 要素の 64 ビット累積配列に `値 * 右辺の成分` として加えます。法で割るのは最後の 1 回だけで、途中は `LazyMod` の `batch` 項（最大 256）ごとに $2^{63}$ 未満へ戻します。項がない行は零のままです。
- 重複を含む格納数を $z$ とし、$N\ge16$、$M\ge8$、$L\ge16$、かつ $z\ge\lceil NM/4\rceil$ のときは、重複を加算して $N\times M$ の `Matrix` に移し、`Matrix` の積（[MatrixProduct](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html) の高速化を含む）に任せます。密にする領域は $O(NM)=O(z)$ なので、計算量の次数は変わりません。

どちらの経路を通っても結果は同じです。`tests/matrix.cpp` は $N=16\sim21$、$M=67$ で格納数を変えて、密行列積と比較しています。
