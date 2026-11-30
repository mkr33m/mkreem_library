---
title: next_pairing
documentation_of: //Algorithm/next_pairing.hpp
---

## 概要

$2M$ 人を $M$ 組のペアに分ける全パターンを列挙します。各パターンでは `vec[2*i]` と `vec[2*i+1]` が同じペアです。

## 使用例

```cpp
#include "Algorithm/next_pairing.hpp"

std::vector<int> vec{0, 1, 2, 3};
int count = 0;
do {
    // (0,1)(2,3), (0,2)(1,3), (0,3)(1,2) を順に処理。
    ++count;
} while (next_pairing(vec));
// count == 3
```

## 仕様

各ペアの小さい要素を先に置き、その小さい要素の昇順に全ペアを並べた置換を、辞書順に列挙します。

```cpp
template <typename T>
bool next_pairing(std::vector<T>& vec);
```

`vec` は上記の条件を満たす置換で、全列挙時の初期値は $0,\ldots,2M-1$ の昇順です。`T` にはこれらの非負整数を表現できる整数型を用い、$2M$ は `int` に収めます。

次があれば `vec` を更新して `true`、最後なら変更せずに `false` を返します。空列では `false` です。時間・追加空間は $O(M+1)$ です。

## Verify

ソース内に記載された問題です。[AtCoder ABC236 D](https://atcoder.jp/contests/abc236/tasks/abc236_d)
