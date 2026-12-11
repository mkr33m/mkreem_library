---
title: Imos2D
documentation_of: //DataStructure/Imos2D.hpp
---

二次元領域への加算を記録し、必要な時点で全マスの合計を取り出します。

```cpp
#include "DataStructure/Imos2D.hpp"

Imos2D<int> imos(3, 4);
imos.add(0, 2, 1, 4, 5);
imos.add(1, 3, 2, 3, -2);
auto grid = imos.build();  // grid[1][2] == 3
```

`Imos2D<T>(h,w)` の初期値は全マス `T{}` です。`add(top,bottom,left,right,value)` または `add(GridRect,value)` が半開長方形への加算を記録します。空長方形の加算には効果がありません。`T` は途中の加算と減算を表せる型を選びます。

`build()` は累積後の新しい二次元ベクトルを返し、差分の状態を保持します。追加の `add` を行ってから次の結果を作れます。行が存在しない場合、元の幅は `width()` で取得できます。構築は時間・空間 $O((H+1)(W+1))$、各加算は $O(1)$、実体化は時間・結果込みの追加空間 $O(1+H+HW)$ です。
