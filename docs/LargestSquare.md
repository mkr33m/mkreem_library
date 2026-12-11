---
title: LargestSquare
documentation_of: //Algorithm/LargestSquare.hpp
---

条件を満たすマスだけで構成した最大面積の正方形を求めます。各マスを右下とする正方形の最大辺長を、上・左・左上の辺長から計算します。

```cpp
#include <vector>

#include "Algorithm/LargestSquare.hpp"

std::vector<std::vector<bool>> open(3, std::vector<bool>(4, true));
open[0][0] = false;
GridRect best = largest_square(open);
auto side = best.height();  // 3
```

`largest_square(rows,predicate)` は長方形の行配列とセル値を受け取る述語を、`largest_square(h,w,allowed)` は寸法と座標を受け取る述語を使います。`largest_square(rows)` は各セルを真偽値に変換します。戻り値は半開区間の `GridRect` です。同面積の最大領域が複数ある場合はいずれかを返します。条件を満たすマスが存在しない場合は `GridRect{}` を返します。

座標版では $O(HW)$ 時間・$O(W)$ 追加空間を使います。行配列版では構築時に各行の幅を確認します。
