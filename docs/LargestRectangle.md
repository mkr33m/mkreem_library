---
title: LargestRectangle
documentation_of: //Algorithm/LargestRectangle.hpp
---

「条件を満たすマスだけでできた、面積最大の長方形」を求めます。正方形に限る場合は `LargestSquare` を使います。各行を下端としたときの高さを更新し、単調スタックでヒストグラムの最大長方形を調べます。

## 使用例

```cpp
#include <string>
#include <vector>

#include "Algorithm/LargestRectangle.hpp"

std::vector<std::string> rows = {"..#", "..."};
GridRect best = largest_rectangle(rows, [](char cell) { return cell == '.'; });
// best = {top 0, bottom 2, left 0, right 2}
auto area = best.area();  // 4

// 寸法と座標を受け取る述語でも書ける
GridRect same = largest_rectangle(2, 3, [&](int i, int j) { return rows[i][j] == '.'; });
```

## 入力と戻り値

| 呼び方 | 入力 |
| --- | --- |
| `largest_rectangle(rows, predicate)` | 長方形の行配列（`std::vector<std::string>` や `std::vector<std::vector<int>>` など。`rows.size()`、`rows.empty()`、`rows.front().size()`、range-for による各 `row.size()`、`rows[i][j]` が使える型）と、**セルの値**を受け取る述語。 |
| `largest_rectangle(h, w, allowed)` | 寸法と、**座標 `(i, j)`** を受け取る述語。 |
| `largest_rectangle(rows)` | セルを `bool` に変換して判定する。`true` / 非 $0$ が使用可能なマス。 |

述語が `true` を返すマスだけを使えます。戻り値は半開区間の `GridRect{top,bottom,left,right}` で、`area()` で面積、`height()` と `width()` で縦横を取り出せます。

- 同面積の最大領域が複数ある場合は、そのうちのいずれか一つを返します。どれを返すかには依存しないでください。
- 使えるマスが一つもない場合、および $H=0$ または $W=0$ の場合は、全端点が $0$ の `GridRect{}`（面積 $0$）を返します。
- 面積が $0$ の戻り値は「見つからなかった」ことを表します。区別が必要なら `area() == 0` を調べます。
- 行配列版では全行の幅が等しいことが前提です。幅は先頭行から決まり、全行の幅の確認は `assert` で行われます（`NDEBUG` 下では検査されず、動作は保証されません）。`rows` が空なら $H=0$ として扱います。
- 座標版では $H,W\ge0$ が前提で、負の寸法は `assert` で検出されます（`NDEBUG` 下では検査されず、動作は保証されません）。$H=0$ または $W=0$ では述語を呼ばずにすぐ返します。

## 計算量

時間 $O(HW)$、追加空間 $O(W)$ です。述語の呼び出しは各マスにつき 1 回です。行配列版は先に `rectangular_width` が全行の幅を確認するため、これに $O(H)$ が加わり、全体で $O(H+HW)$ です。座標版で $H=0$ または $W=0$ のときは $O(1)$ です。
