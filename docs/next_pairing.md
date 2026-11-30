---
title: next_pairing
documentation_of: //Algorithm/next_pairing.hpp
---

## 概要

$0,\ldots,2M-1$ を $M$ 組のペアに分ける方法を辞書順に列挙します。隣り合う要素 $(\mathrm{vec}_{2i},\mathrm{vec}_{2i+1})$ が一組です。各ペアの小さい方を先に置き、その値が昇順になるようにペアを並べます。

```cpp
template <typename T>
bool next_pairing(std::vector<T>& vec);
```

`vec` は上記の条件を満たす置換で、全列挙時の初期値は $0,\ldots,2M-1$ の昇順です。`T` にはこれらの非負整数を表現できる整数型を用います。ビットの生成に `1 << vec[i]` を使うため、$2M\le\texttt{std::numeric_limits<int>::digits}$ とします。通常の 32 ビット `int` では $M\le15$ です。

次があれば `vec` を更新して `true`、最後なら変更せずに `false` を返します。空列では `false` です。時間 $O(M+1)$、追加空間 $O(1)$ です。

## Verify

ソース内に記載された問題です。[AtCoder ABC236 D](https://atcoder.jp/contests/abc236/tasks/abc236_d)
