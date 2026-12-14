---
title: GridRect
documentation_of: //Others/GridRect.hpp
---

`GridRect{top,bottom,left,right}` は $0$ 始まりの行・列の半開長方形 $[top,bottom)\times[left,right)$ を表します。行が `top` 以上 `bottom` 未満、列が `left` 以上 `right` 未満です。`Grid` の切り出しと外接長方形、二次元累積和、二次元いもす、二次元ハッシュ、最大長方形・最大正方形で共通に使えます。

```cpp
#include "Others/GridRect.hpp"

GridRect r{1, 4, 2, 5};      // 行 1..3、列 2..4
int h = r.height();          // 3
int w = r.width();           // 3
long long a = r.area();      // 9
bool ok = r.in_bounds(4, 6); // true（4 行 6 列の盤面に収まる）
bool ng = r.in_bounds(3, 6); // false（bottom = 4 > 3）
```

| 操作 | 内容 |
| --- | --- |
| `height()` / `width()` | `bottom - top`、`right - left`。 |
| `area()` | 面積 `height() * width()` を `long long` で返す。 |
| `in_bounds(h,w)` | $0\le top\le bottom\le h$ かつ $0\le left\le right\le w$ か判定する。 |

幅または高さが $0$ の区間も境界上（`top == bottom` など）で指定できます。既定値は全端点が $0$ の空長方形です。`in_bounds` は区間の昇順も確認するので、`top > bottom` の長方形は不正です。各操作は $O(1)$ です。
