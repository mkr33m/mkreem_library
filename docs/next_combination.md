---
title: next_combination
documentation_of: //Algorithm/next_combination.hpp
---

## 概要

$N$ 個から $K$ 個を選ぶ組合せを列挙します。最初の選び方を `{0, 1, ..., K-1}` とし、`next_combination` が真を返す間、次の組合せを使えます。

## 使用例

```cpp
#include "Algorithm/next_combination.hpp"

std::vector<int> idx{0, 1};
do {
    // idx を使う。{0,1}, {0,2}, {0,3}, {1,2}, {1,3}, {2,3} の順。
} while (next_combination(idx, 4));
```

## 仕様

選び方は辞書順に進みます。

```cpp
bool next_combination(std::vector<int>& idx, int N);
```

$K=\lvert \mathrm{idx}\rvert$ として $0\le K\le N$、$0\le \mathrm{idx}_0<\cdots<\mathrm{idx}_{K-1}<N$。次があれば `idx` を更新して `true`、最後なら `idx` を保って `false` を返します。$K=0$ の組合せは空列の一通りです。時間 $O(K+1)$、追加空間 $O(1)$ です。
