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
| `A * B`、右辺が疎 | 各項 $(i,k)$ に対し $B$ の第 $k$ 行の項だけをたどる | $O(1+N+NL+z+\sum_{(i,k)} z_k)$ |

## 制約と注意点

`Ops` は [半環](https://mkr33m.github.io/mkreem_library/Others/Ops.hpp.html) を指定します。寸法は非負の `int`、行・列は 0 始まりの有効な添字とします。入力順は任意です。同じ位置を複数回登録すると各項が加法で重なります。明示的な零や重複も格納します。構築後の更新はありません。

$z_k$ は右辺の第 $k$ 行の登録数です。本体は $O(1+N+z)$、ベクトル積の結果は $O(1+N)$、行列積の結果は $O(1+NL)$ 空間を使います。
