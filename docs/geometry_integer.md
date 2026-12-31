---
title: geometry_integer
documentation_of: //Geometry/geometry_integer.hpp
---

整数座標の向き・交差・内外判定、凸包、最近点対・最遠点対、最小包含円を厳密に求めます。向きだけなら `orientation`、点がすべて同一直線上にあるかだけなら `is_collinear`、同一直線上の位置まで区別するなら `ccw` を使います。凸多角形に対する多数の点の内外判定には、$O(\log N)$ 時間の `convex_contains` を使います。最小包含円は `minimum_enclosing_circle` で求め、1 回だけの内外判定なら `contains`、同じ円に何度も照会するなら `CirclePredicate` を使います。

## 使用例

```cpp
#include "Geometry/geometry_integer.hpp"

#include <cassert>

using namespace geom_int;

int main() {
    Polygon points = {Point{0, 0}, {4, 0}, {4, 3}, {0, 3}, {2, 0}};
    Polygon hull = convex_hull(points);
    assert(hull.size() == 4);
    assert(area_twice(hull) == 24);

    auto [i, j] = farthest_pair(points).value(); // 対角線となる添字対
    assert(distance_squared(points[i], points[j]) == 25);

    assert(convex_contains(hull, Point{2, 0}) == BOUNDARY); // 辺の上
    assert(convex_contains(hull, Point{2, 1}) == INSIDE);
    assert(convex_contains(hull, Point{5, 1}) == OUTSIDE);

    assert(is_collinear(Point{0, 0}, Point{2, 0}, Point{4, 0})); // 3 点
    assert(!is_collinear(points)); // 任意の点列
    assert(is_collinear({Point{0, 0}, {1, 1}, {1, 1}, {3, 3}})); // 重複を含んでもよい

    // 最小包含円: (4, 0) と (0, 3) を直径の両端とする円（中心 (2, 1.5)、半径 2.5）
    Polygon q = {Point{0, 0}, {4, 0}, {0, 3}, {2, 1}};
    CircleSupport circle = minimum_enclosing_circle(q, 12345).value();
    CirclePredicate classify(circle); // 同じ円への繰り返し照会
    assert(classify(Point{0, 0}) == BOUNDARY);
    assert(classify(Point{2, 1}) == INSIDE);
    assert(classify(Point{5, 5}) == OUTSIDE);
    assert(classify(Point{5, 5}) == contains(circle, Point{5, 5}));
}
```

## 型と座標の範囲

名前空間は `geom_int` です。`Point` は `std::int64_t x, y` を持ち、等価比較と $x$、$y$ の順の辞書順を使えます。`Segment{a, b}` は両端を含み、`Polygon` は `std::vector<Point>` です。`Wide` は GCC・Clang の符号付き `__int128_t` です。

汎用の関数は、差を取る前に座標を `Wide` に広げて計算します。ただし、全点の座標が $[-2^{30}, 2^{30})$ に収まる場合、任意の 2 点の二乗距離と外積は符号付き 64 bit に収まります。凸包・最近点対・最遠点対はこの範囲を判定して 64 bit の高速な経路を使い、範囲外なら `Wide` の経路に切り替えます。結果と返却形式は変わりません。

下表は全中間値が収まる **十分条件** です。入力の全座標の絶対値が $B$ 以下とします。頂点数と点数は `int` の範囲内を想定します。

| 対象 | 条件と根拠 |
| --- | --- |
| 内積・外積・二乗距離、向き、共線判定（`is_collinear`）、交差、内外（`convex_contains` を含む）、凸包、点対 | $B\le 2^{61}$。座標差は最大 $2B$。積の和差は絶対値が最大 $8B^2\le 2^{125}$。 |
| 符号付き面積・面積の 2 倍 | 上記に加え $2NB^2<2^{127}$。頂点ごとの行列式の絶対値は最大 $2B^2$ で、任意の途中和にもこの上界を適用します。 |
| 最小包含円と支持点を用いた円の内外判定（`CirclePredicate` を含む） | $B\le 2^{29}$。3 点の円では二乗距離と外積から 4 次の行列式を評価し、途中和の絶対値は最大 $192B^4<2^{127}$。 |

座標の格納範囲と演算の上限は異なります。各関数を呼ぶ側で入力の範囲を確認してください。

## API

| API | 結果 | 時間 |
| --- | --- | --- |
| `dot(a, b)` / `cross(a, b)` | 2 ベクトルの内積 / 外積を `Wide` で返します。 | $O(1)$ |
| `cross(a, b, c)` | $(b-a)\times(c-a)$ を `Wide` で返します。 | $O(1)$ |
| `distance_squared(a, b)` | 2 点間の距離の二乗。 | $O(1)$ |
| `orientation(a, b, c)` | 左・共線・右をそれぞれ $1,0,-1$ で返します。 | $O(1)$ |
| `is_collinear(a, b, c)` | 3 点が同一直線上なら `true`。`orientation(a, b, c) == 0` と同じです。 | $O(1)$ |
| `is_collinear(a, b, c, d, ...)` / `is_collinear(points)` / `is_collinear({a, b, c, ...})` | 点がすべて同一直線上なら `true`。個別に 4 点以上渡す形、`Polygon`、`std::initializer_list<Point>` に対応します。重複を含んでもよく、空・1 点・2 点、異なる点が 2 個以下なら `true`。それ以外は先頭と最初の異なる点を基準に `orientation` が 0 か調べます。入力は変更しません。 | $O(N)$ |
| `ccw(a, b, c)` | 左 $1$、右 $-1$、始点より後ろ $-2$、終点より先 $2$、線分上 $3$。`a == b` の場合は `c == a` なら $3$、その他は $2$。 | $O(1)$ |
| `is_intersect(s, p)` / `is_intersect(s, t)` | 線分と点 / 線分同士の共通点があるか。端点の接触、共線の重なり、一点線分に対応します。`(Point, Segment)` にも対応。 | $O(1)$ |
| `signed_area_twice(p)` / `area_twice(p)` | 符号付き面積の 2 倍 / その絶対値。単純多角形を巡回順で指定し、反時計回りを正とします。 | $O(N)$ |
| `contains(polygon, p)` | `OUTSIDE = 0`、`BOUNDARY = 1`、`INSIDE = 2`。単純多角形を巡回順で指定します。空・一点・二点にも対応します。 | $O(N)$ |
| `convex_contains(hull, p)` | `contains` と同じ `OUTSIDE`・`BOUNDARY`・`INSIDE` を返します。`hull` は隣り合う 3 頂点が一直線上にない凸多角形で、時計回りでも反時計回りでも構いません。頂点数が 2 以下なら `contains` に渡します。`convex_hull(points)` の既定値の結果をそのまま渡せます。 | $O(\log N)$ |
| `convex_hull(points, keep_boundary = false)` | 辞書順最小から反時計回り。重複を除きます。`true` なら辺上点を含め、全点が共線のときは異なる全点を辞書順に返します。`false` で全点が共線なら両端のみ。 | 最悪 $O(N\log N)$ |
| `closest_pair(points)` / `farthest_pair(points)` | 入力順の異なる添字 2 個。最適解が複数ならその一つ。2 点未満は `std::nullopt`。 | 最悪 $O(N\log N)$ |
| `minimum_enclosing_circle(points, seed)` | 空は `std::nullopt`。その他は `std::optional<CircleSupport>`。シード省略時は `std::random_device` を使用します。 | 期待 $O(N)$、最悪 $O(N^3)$ |
| `contains(circle_support, p)` | 円の内部・円周上・外部を整数だけで判定します。 | $O(1)$ |
| `CirclePredicate(circle_support)` | 同じ円に対する内外判定器。`operator()(Point) const` が `contains(circle_support, p)` と同じ `Containment` を返します。 | 構築 $O(1)$、照会 $O(1)$ |

`CircleSupport` の `points` は長さ 3 の配列です。先頭 `size` 個が円を定めます。`size == 1` は半径 $0$、`size == 2` は 2 点を直径の両端とする円、`size == 3` は非共線な 3 点を通る円を意味します。円の中心や半径を実数で出力するときは、点円・直径の中点・実数版の `geom::circumcircle` をそれぞれ使えます。

凸包・点対・最小包含円は追加空間 $O(N)$、その他の演算は追加空間 $O(1)$ です。ただし `is_collinear` の `Polygon` 版と初期化リスト版の追加空間は $O(1)$ ですが、4 点以上を個別に渡す版は内部で $N$ 個の `Point` の初期化リストを一時的に作るため $O(N)$ です。3 点版は $O(1)$ です。

`convex_contains` は、`keep_boundary = true` で得た辺上の点を含む凸包には使えません。そのような多角形、または凸でない多角形には `contains` を使います。

## CirclePredicate

`CirclePredicate` は、支持点から計算した係数を値として保持します。構築時に一度だけ中心と符号を決めるため、同じ円に対する多数の点の判定を、支持点を毎回評価し直さずに行えます。元の `CircleSupport` への参照は保持しないので、構築後に元の値が破棄されても使えます。`size` が 1、2、非共線の 3 点の円に対応します。`size == 3` で 3 点が共線なら不正です。構築と照会はどちらも $O(1)$ で、支持点と照会点の座標は絶対値 $2^{29}$ 以下にしてください。

```cpp
CircleSupport circle{ {Point{0, 0}, Point{4, 0}, Point{0, 3}}, 3 };
CirclePredicate classify(circle);
assert(classify(Point{4, 3}) == BOUNDARY); // 直角三角形の外接円の上
assert(classify(Point{2, 1}) == INSIDE);
assert(classify(Point{5, 5}) == OUTSIDE);
```

## アルゴリズムの要点

凸包・最近点対・最遠点対の高速化は、座標がすべて $[-2^{30}, 2^{30})$ にある場合の経路です。範囲外の入力には従来の `Wide` を使う経路が使われます。最小包含円の入力条件はこれとは別で、引き続き全座標の絶対値が $2^{29}$ 以下です。

- `closest_pair`: 先頭から一部の接頭部分で最近点対を求めて距離の上界を作ります。その距離を一辺の目安とする格子に全点を入れて近傍だけを調べます。比較回数が上限を超えるなど効果が薄い場合は、分割統治に切り替えます。距離の平方根は整数で補正するため、丸め誤差で答えを取り逃しません。
- `convex_hull`（辺上点を除く場合）: 斜め 4 方向の極点を結んだ四角形の外側にある点と極点だけを候補に残します。候補は入力全体から標本化して、削減の効果が薄そうな場合は省略します。省略しても候補が増えるだけで結果は変わりません。候補が多いときは $x$ の区間で分け、各区間を比較ソートします。`keep_boundary = true` の場合の仕様は変わりません。
- `farthest_pair`: 凸包を求めて回転キャリパー法で直径を調べます。全点が同一点なら `{0, 1}` を返します。
- `minimum_enclosing_circle`: 63 点以下は乱択増分法で直接求めます。64 点以上では 8 方向の極点を初期の候補集合とし、その最小円から最も遠い外部の点を候補に加える操作を、全点を覆うまで最大 8 回繰り返します。8 回で終わらなければ、全点に対する乱択増分法に切り替えます。円周上の点は外部とみなしません。最遠の外部の点が同率なら入力順で先の点を加えます。最遠の外部の点の探索は、点集合の幅と高さで次のように使い分けます。
  - 幅と高さがともに $28000$ 以下: 判定式の途中和が $12M^4$（$M$ は幅と高さの大きい方）以下なので、従来どおり 64 bit だけで計算します。
  - それ以外: 円の中心を表す係数を、除数 $d>0$ による商と剰余に分けます。商を使った 64 bit の見積もりで外部の点になり得ない点を除き、残った点だけを `Wide`（128 bit）で厳密に補正します。両方の剰余が $0$ なら見積もりが厳密なので、正の共通因子 $d$ を省いて 64 bit のまま比べます。商の絶対値が $2^{31}$ を超えるときなどは、従来式で全点を `Wide` で評価します。

  どの経路でも探索結果は同じで、公開 API と返却形式、計算量は変わりません。

いずれも最悪計算量は上の表のとおりです。凸包・最近点対・最遠点対は最悪 $O(N\log N)$、最小包含円は期待 $O(N)$、最悪 $O(N^3)$、追加空間はどれも $O(N)$ です。

## 検証

最小包含円は Library Checker の Minimum Enclosing Circle で検証しています。`tests/perf_geometry_integer.cpp` は、64 点前後や幅・高さ $28000$ の前後、座標の絶対値が $2^{29}$ の入力、8 回の走査で終わらない入力などを全探索の結果と照合し、最遠の外部の点の探索が `Wide` だけの計算と同じ点を返すことも確認します。この検査は CI で実行されます。
