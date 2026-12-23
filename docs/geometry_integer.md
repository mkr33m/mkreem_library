---
title: geometry_integer
documentation_of: //Geometry/geometry_integer.hpp
---

整数座標の向き・交差・内外判定、凸包、最近点対・最遠点対を厳密に求めます。向きだけなら `orientation`、同一直線上の位置まで区別するなら `ccw`、最小包含円の円周上や内外を判定するなら `minimum_enclosing_circle` と `contains` を使います。凸多角形に対する多数の点の内外判定には、$O(\log N)$ 時間の `convex_contains` を使います。

## 使用例

```cpp
#include "Geometry/geometry_integer.hpp"

using namespace geom_int;
Polygon points = {Point{0, 0}, {4, 0}, {4, 3}, {0, 3}, {2, 0}};
Polygon hull = convex_hull(points);
Wide twice = area_twice(hull); // 24
auto [i, j] = farthest_pair(points).value(); // 対角線となる添字対
Containment a = convex_contains(hull, Point{2, 0}); // BOUNDARY（辺の上）
Containment b = convex_contains(hull, Point{2, 1}); // INSIDE
Containment c = convex_contains(hull, Point{5, 1}); // OUTSIDE
```

## 型と座標の範囲

名前空間は `geom_int` です。`Point` は `std::int64_t x, y` を持ち、等価比較と $x$、$y$ の順の辞書順を使えます。`Segment{a, b}` は両端を含み、`Polygon` は `std::vector<Point>` です。`Wide` は GCC・Clang の符号付き `__int128_t` です。差を計算する前に座標を `Wide` に広げます。

下表は全中間値が収まる **十分条件** です。入力の全座標の絶対値が $B$ 以下とします。頂点数と点数は `int` の範囲内を想定します。

| 対象 | 条件と根拠 |
| --- | --- |
| 内積・外積・二乗距離、向き、交差、内外（`convex_contains` を含む）、凸包、点対 | $B\le 2^{61}$。座標差は最大 $2B$。積の和差は絶対値が最大 $8B^2\le 2^{125}$。 |
| 符号付き面積・面積の 2 倍 | 上記に加え $2NB^2<2^{127}$。頂点ごとの行列式の絶対値は最大 $2B^2$ で、任意の途中和にもこの上界を適用します。 |
| 最小包含円と支持点を用いた円の内外判定 | $B\le 2^{29}$。3 点の円では二乗距離と外積から 4 次の行列式を評価し、途中和の絶対値は最大 $192B^4<2^{127}$。 |

座標の格納範囲と演算の上限は異なります。各関数を呼ぶ側で入力の範囲を確認してください。

## API

| API | 結果 | 時間 |
| --- | --- | --- |
| `dot(a, b)` / `cross(a, b)` | 2 ベクトルの内積 / 外積を `Wide` で返します。 | $O(1)$ |
| `cross(a, b, c)` | $(b-a)\times(c-a)$ を `Wide` で返します。 | $O(1)$ |
| `distance_squared(a, b)` | 2 点間の距離の二乗。 | $O(1)$ |
| `orientation(a, b, c)` | 左・共線・右をそれぞれ $1,0,-1$ で返します。 | $O(1)$ |
| `ccw(a, b, c)` | 左 $1$、右 $-1$、始点より後ろ $-2$、終点より先 $2$、線分上 $3$。`a == b` の場合は `c == a` なら $3$、その他は $2$。 | $O(1)$ |
| `is_intersect(s, p)` / `is_intersect(s, t)` | 線分と点 / 線分同士の共通点があるか。端点の接触、共線の重なり、一点線分に対応します。`(Point, Segment)` にも対応。 | $O(1)$ |
| `signed_area_twice(p)` / `area_twice(p)` | 符号付き面積の 2 倍 / その絶対値。単純多角形を巡回順で指定し、反時計回りを正とします。 | $O(N)$ |
| `contains(polygon, p)` | `OUTSIDE = 0`、`BOUNDARY = 1`、`INSIDE = 2`。単純多角形を巡回順で指定します。空・一点・二点にも対応します。 | $O(N)$ |
| `convex_contains(hull, p)` | `contains` と同じ `OUTSIDE`・`BOUNDARY`・`INSIDE` を返します。`hull` は隣り合う 3 頂点が一直線上にない凸多角形で、時計回りでも反時計回りでも構いません。頂点数が 2 以下なら `contains` に渡します。`convex_hull(points)` の既定値の結果をそのまま渡せます。 | $O(\log N)$ |
| `convex_hull(points, keep_boundary = false)` | 辞書順最小から反時計回り。重複を除きます。`true` なら辺上点を含め、全点が共線のときは異なる全点を辞書順に返します。`false` で全点が共線なら両端のみ。 | $O(N\log N)$ |
| `closest_pair(points)` / `farthest_pair(points)` | 入力順の異なる添字 2 個。最適解が複数ならその一つ。2 点未満は `std::nullopt`。 | $O(N\log N)$ |
| `minimum_enclosing_circle(points, seed)` | 空は `std::nullopt`。その他は `std::optional<CircleSupport>`。シード省略時は `std::random_device` を使用します。 | 期待 $O(N)$、最悪 $O(N^3)$ |
| `contains(circle_support, p)` | 円の内部・円周上・外部を整数だけで判定します。 | $O(1)$ |

`CircleSupport` の `points` は長さ 3 の配列です。先頭 `size` 個が円を定めます。`size == 1` は半径 $0$、`size == 2` は 2 点を直径の両端とする円、`size == 3` は非共線な 3 点を通る円を意味します。円の中心や半径を実数で出力するときは、点円・直径の中点・実数版の `geom::circumcircle` をそれぞれ使えます。

凸包・点対・最小包含円は追加空間 $O(N)$、その他の演算は追加空間 $O(1)$ です。

`convex_contains` は、`keep_boundary = true` で得た辺上の点を含む凸包には使えません。そのような多角形、または凸でない多角形には `contains` を使います。
