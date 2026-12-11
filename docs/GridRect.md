---
title: GridRect
documentation_of: //Others/GridRect.hpp
---

`GridRect{top,bottom,left,right}` は $0$ 始まりの行・列の半開長方形 $[top,bottom)\times[left,right)$ を表します。`Grid` の切り出しと外接長方形、二次元累積和、二次元いもす、二次元ハッシュ、最大長方形・最大正方形で共通に使えます。

`height()` と `width()` は各区間の長さ、`area()` は面積を `long long` で返します。`in_bounds(h,w)` は両区間が昇順で指定したグリッドに収まるかを調べます。幅または高さが $0$ の区間も境界上で指定できます。既定値は全端点が $0$ です。各操作は $O(1)$ です。
