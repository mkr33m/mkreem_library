---
title: PrefixSum2D
documentation_of: //DataStructure/PrefixSum2D.hpp
---

二次元累積和を構築し、半開長方形の和を求めます。

```cpp
#include "DataStructure/PrefixSum2D.hpp"

PrefixSum2D<long long> sums(2, 3, [](int i, int j) { return 3 * i + j + 1; });
auto total = sums.sum(0, 2, 1, 3);  // 2 + 3 + 5 + 6 = 16
```

`PrefixSum2D<T>(rows)` は長方形の二次元ベクトルを受け取ります。`PrefixSum2D<T>(h,w,cell)` は指定寸法で `cell(i,j)` の値から構築します。`T{}` を加法の単位元として使い、各セルと途中の和・差を表せる型を指定してください。`height()` と `width()` は入力の寸法を返します。

`sum(top,bottom,left,right)` または `sum(GridRect)` は $[top,bottom)\times[left,right)$ の和を返します。空長方形の和は `T{}` です。構築には時間・空間 $O((H+1)(W+1))$、クエリには $O(1)$ 時間を使います。
