---
title: StaticMatrix
documentation_of: //Math/StaticMatrix.hpp
---

2 次や 3 次などの小さな行列を大量に扱うときに使います。各行を `std::array` に格納するため行列本体の動的確保がありません。サイズが入力で決まる場合や大きな modint 行列では [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) が適しています。

## 使用例

```cpp
#include "Math/StaticMatrix.hpp"
#include <cassert>

int main() {
    StaticMatrix<AddMulOps<long long>, 2> a;
    a[0] = {1, 1};
    a[1] = {1, 0};
    auto v = a.pow(5).apply({1, 0});
    assert(v[0] == 8 && v[1] == 5);
}
```

## API

| 呼び出し | 戻り値・更新内容 |
| --- | --- |
| `StaticMatrix<Ops,N,M> a` | $N\times M$ の零行列。`M` は既定で `N` |
| `rows()`, `cols()` | コンパイル時の行数、列数 |
| `a[i][j]` | 成分の読み書き。行の型は `std::array<T,M>` |
| `identity()` | 正方行列の乗法単位元。寸法を渡す場合は `N` のみ |
| `a*b`, `a*=b` | $M\times K$ 行列との積。`*=` では $K=M$ で左辺を更新 |
| `a.apply(v)` | 長さ $M$ の配列に左から掛け、`std::array<T,N>` を返す |
| `a.pow(k)` | 正方行列の非負整数乗。指数 0 は単位行列 |

## 条件と計算量

提供するのは上の表の操作だけです。和・差・比較・転置・入出力・消去法はありません。積の寸法は型で検査され、$M$ が合わないとコンパイルエラーになります。`pow` は正方行列のみで、負の指数は `std::invalid_argument` です。`a[i]` は範囲検査をしません。積は `Matrix` のような零省略や遅延剰余を使わず、$i,k,j$ の順に `Ops::add`, `Ops::mul` を呼びます。

`Ops` は [半環](https://mkr33m.github.io/mkreem_library/Others/Ops.hpp.html) を指定します。要素型はデフォルト構築可能とし、寸法は非負の `int` 定数です。添字は 0 始まりで範囲内とします。正の寸法では格納と初期化が $O(NM)$、積が $O(NMK)$、ベクトル積が $O(NM)$、累乗が $O(N^2+N^3\log(k+1))$ です。自動変数や一時行列が大きくなるとスタックを消費します。
