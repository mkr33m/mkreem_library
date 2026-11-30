---
title: next_combination
documentation_of: //Algorithm/next_combination.hpp
---

## 概要

$0,\ldots,N-1$ から選ぶ $K$ 個の添字を、昇順に並べたベクトルの辞書順で列挙します。

```cpp
bool next_combination(std::vector<int>& idx, int N);
```

$K=|\mathrm{idx}|$ として $0\le K\le N$、$0\le \mathrm{idx}_0<\cdots<\mathrm{idx}_{K-1}<N$。次があれば `idx` を更新して `true`、最後なら `idx` を保って `false` を返します。$K=0$ の組合せは空列の一通りです。時間 $O(K+1)$、追加空間 $O(1)$ です。

## 使用例

```cpp
std::vector<int> idx{0, 1};
do {
    // idx を使う
} while (next_combination(idx, 4));
```
