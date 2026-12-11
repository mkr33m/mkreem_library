---
title: LargestRectangle
documentation_of: //Algorithm/LargestRectangle.hpp
---

条件を満たすマスだけで構成した最大面積の長方形を求めます。各行を下端としたときの高さを更新し、単調スタックでヒストグラムの最大長方形を調べます。

```cpp
#include <string>
#include <vector>

#include "Algorithm/LargestRectangle.hpp"

std::vector<std::string> rows = {"..#", "..."};
GridRect best = largest_rectangle(rows, [](char cell) { return cell == '.'; });
auto area = best.area();  // 4
```

`largest_rectangle(rows,predicate)` は長方形の行配列とセル値を受け取る述語を、`largest_rectangle(h,w,allowed)` は寸法と座標を受け取る述語を使います。`largest_rectangle(rows)` は各セルを真偽値に変換します。戻り値は半開区間の `GridRect` です。同面積の最大領域が複数ある場合はいずれかを返します。条件を満たすマスが存在しない場合は `GridRect{}` を返します。

座標版では $O(HW)$ 時間・$O(W)$ 追加空間を使います。行配列版では構築時に各行の幅を確認します。
