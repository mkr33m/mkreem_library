---
title: geometry_integer
documentation_of: //Geometry/geometry_integer.hpp
---

整数座標の向き・交差・内外判定、凸包、最近点対・最遠点対を厳密に求めます。向きだけなら `orientation`、同一直線上の位置まで区別するなら `ccw`、最小包含円の円周上や内外を判定するなら `minimum_enclosing_circle` と `contains` を使います。同じ円に対して多くの点を判定するときは、円の係数を一度だけ求める `CirclePredicate` を使います。

## 使用例

```cpp
#include "Geometry/geometry_integer.hpp"

using namespace geom_int;
Polygon points = {Point{0, 0}, {4, 0}, {4, 3}, {0, 3}, {2, 0}};
Polygon hull = convex_hull(points);
Wide twice = area_twice(hull); // 24
auto [i, j] = farthest_pair(points).value(); // 対角線となる添字対
```

最小包含円を求め、同じ円に対して各点が円周上にあるかを判定します。

```cpp
#include "Geometry/geometry_integer.hpp"

using namespace geom_int;

int main() {
    Polygon points = {Point{0, 0}, {4, 0}, {0, 3}, {1, 1}, {2, 3}};
    auto circle = minimum_enclosing_circle(points).value(); // 中心 (2, 1.5)、半径 2.5
    CirclePredicate classify(circle); // 円の係数は構築時に 1 回だけ求める
    int on_circle = 0;
    for (Point p : points) on_circle += classify(p) == BOUNDARY; // 3
    Containment a = classify(Point{4, 3}); // BOUNDARY（入力にない点でも判定できる）
    Containment b = classify(Point{2, 1}); // INSIDE
    Containment c = classify(Point{5, 5}); // OUTSIDE
}
```

## 型と座標の範囲

名前空間は `geom_int` です。`Point` は `std::int64_t x, y` を持ち、等価比較と $x$、$y$ の順の辞書順を使えます。`Segment{a, b}` は両端を含み、`Polygon` は `std::vector<Point>` です。`Wide` は GCC・Clang の符号付き `__int128_t` です。`dot`・`cross`・`distance_squared`・`orientation` などの基本演算は、座標を `Wide` に広げてから差と積を計算します。凸包・点対・最小包含円だけは、座標が小さければ内部で 64 bit 整数を使います（次節）。

下表は全中間値が収まる **十分条件** です。入力の全座標の絶対値が $B$ 以下とします。頂点数と点数は `int` の範囲内を想定します。

| 対象 | 条件と根拠 |
| --- | --- |
| 内積・外積・二乗距離、向き、交差、内外、凸包、点対 | $B\le 2^{61}$。座標差は最大 $2B$。積の和差は絶対値が最大 $8B^2\le 2^{125}$。 |
| 符号付き面積・面積の 2 倍 | 上記に加え $2NB^2<2^{127}$。頂点ごとの行列式の絶対値は最大 $2B^2$ で、任意の途中和にもこの上界を適用します。 |
| 最小包含円と支持点を用いた円の内外判定（`contains`、`CirclePredicate`） | $B\le 2^{29}$。3 点の円では 4 次の式を評価し、項の絶対値の和は最大 $192B^4<2^{127}$。`contains` は二乗距離と外積の積、`CirclePredicate` は構築時の係数と照会点の積ですが、どちらも同じ上界に収まります。 |

座標の格納範囲と演算の上限は異なります。各関数を呼ぶ側で入力の範囲を確認してください。

### 64 bit 経路

凸包・点対・最小包含円は、座標が小さい入力では内部で符号付き 64 bit 整数を使います。上の十分条件と結果の形式は変わらず、呼び出し側が経路を選ぶ必要もありません。

全座標が $[-2^{30}, 2^{30})$ にあれば、任意の 2 点の座標差は $2^{31}-1$ 以下です。点対の二乗距離も外積も絶対値が $2^{63}$ 未満で、符号付き 64 bit に収まります。この範囲から外れる座標が 1 つでもあれば、その呼び出しは従来の `Wide` 経路で計算します。

| API | 64 bit 経路に入る条件 | 条件外 |
| --- | --- | --- |
| `convex_hull(points)`（`keep_boundary = false`）、`farthest_pair` | 全座標が $[-2^{30}, 2^{30})$ | `Wide` の外積による従来の凸包と回転キャリパー法 |
| `closest_pair` | 全座標が $[-2^{30}, 2^{30})$ | `Wide` の分割統治 |
| `minimum_enclosing_circle` の全体走査（点が多いとき） | $x$ と $y$ の座標幅（最大値 − 最小値）がともに 28000 以下 | `Wide` の判定式 |

`convex_hull(points, true)` は常に従来の `Wide` 経路です。辺上点を残すときの仕様は変わりません。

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
| `convex_hull(points, keep_boundary = false)` | 辞書順最小から反時計回り。重複を除きます。`true` なら辺上点を含め、全点が共線のときは異なる全点を辞書順に返します。`false` で全点が共線なら両端のみ。 | 最悪 $O(N\log N)$ |
| `closest_pair(points)` / `farthest_pair(points)` | 入力順の異なる添字 2 個。最適解が複数ならその一つ。2 点未満は `std::nullopt`。 | 最悪 $O(N\log N)$ |
| `minimum_enclosing_circle(points, seed)` | 空は `std::nullopt`。その他は `std::optional<CircleSupport>`。シード省略時は `std::random_device` を使用します。 | 期待 $O(N)$、最悪 $O(N^3)$ |
| `contains(circle_support, p)` | 円の内部・円周上・外部を整数だけで判定します。 | $O(1)$ |
| `CirclePredicate classify(circle_support)` | 円の係数を求めて保持します。 | $O(1)$ |
| `classify(p)` | `contains(circle_support, p)` と同じ `Containment` を返します。`const` メンバ関数です。 | $O(1)$ |

`CircleSupport` の `points` は長さ 3 の配列です。先頭 `size` 個が円を定めます。`size == 1` は半径 $0$、`size == 2` は 2 点を直径の両端とする円、`size == 3` は非共線な 3 点を通る円を意味します。円の中心や半径を実数で出力するときは、点円・直径の中点・実数版の `geom::circumcircle` をそれぞれ使えます。同じ円でも、`minimum_enclosing_circle` が返す支持点の組は入力順やシードで変わることがあります。

`contains` と `CirclePredicate` には、`minimum_enclosing_circle` の結果のほか、上の規則で組み立てた `CircleSupport` も渡せます。`size` は 1、2、3 のいずれかで、3 のときは 3 点が時計回りでも反時計回りでも構いません。支持点と照会点の座標の絶対値は $2^{29}$ 以下にしてください。

`CirclePredicate` は元の `CircleSupport` への参照を持たず、係数を値で保持します。構築後は元の変数が破棄されても使えます。同じ円に対して何度も判定するときに使い、1 回だけなら `contains` を直接呼べます。

凸包・点対・最小包含円は追加空間 $O(N)$、`CirclePredicate` を含むその他の演算は追加空間 $O(1)$ です。

## 計算方法

### 凸包と最遠点対

`convex_hull(points)`（`keep_boundary = false`）と `farthest_pair` は、64 bit 経路では頂点だけの凸包を作ります。

1. 点が多いときは、$x+y$ の最小・最大と $x-y$ の最小・最大をとる 4 点（斜め 4 方向の極点）を求めます。この 4 点を結ぶ四角形（潰れていてもよい）の角と、辺のどれかの外側に厳密にある点だけを候補に残します。辺上と内部の点は頂点になり得ません。
2. 候補を $(x, y)$ の辞書順に整列し、重複を除きます。候補が多いときは、観測した $x$ の範囲を等間隔の区間に分けて点を振り分け、各区間を比較ソートします。$x$ が重複していても偏っていても、最悪 $O(N\log N)$ です。
3. 単調鎖で共線点を除き、反時計回りの頂点列を作ります。

`farthest_pair` は続けて、この頂点列の下側鎖の辺と、向きを反転した上側鎖の辺を、向きの順にマージしながら 2 本のポインタを進めます（回転キャリパー法）。平行な支持線で挟まれる頂点対の距離を比べ、最大のものを返します。

### 最近点対

全座標が $[-2^{30}, 2^{30})$ にあるとき、`closest_pair` は格子を使います。

1. 先頭の $\max(16, \lfloor N/64\rfloor)$ 点を同じ手順で再帰的に解き、距離の二乗の上界 $d$ を得ます。小さい入力は全探索です。$d=0$ なら終了します。
2. 一辺が $\sqrt d$ 以上で最小の 2 冪の正方形で平面を区切り、点を先頭から順に調べます。各点について、自分のセルと、座標差 $r$ 以内に入りうる隣のセルにある、挿入済みの点とだけ距離を比べます。
3. $r$ は $r^2<d$ を満たす最大の整数で、これより離れた点は答えを改善できません。$d$ が更新されるたびに $r$ も更新します。$r$ は `std::sqrt` の結果を整数で補正して決めるため、丸め誤差で取りこぼしません。
4. セルはハッシュ表に入れます。衝突は比較する点が増えるだけで、距離は必ず実際の座標で比べます。
5. 比較回数が上限（$32N$ 回）を超えたら中断し、`Wide` の分割統治に切り替えます。先頭部分の見積りが悪い入力や、衝突が多い入力が対象です。

上限内で終われば線形時間で、切り替えても最悪 $O(N\log N)$ です。

### 最小包含円

点が少ないとき（64 点未満）は、全点に乱択増分法を使います。多いときは、乱択増分法を適用する点を減らします。

1. 全点が同じなら、その点だけの円（`size == 1`）を返します。
2. $x$、$y$、$x+y$、$x-y$ のそれぞれの最小と最大をとる 8 点を、候補集合の初期値にします。
3. 候補集合の最小円を乱択増分法で求めます。全点を走査し、この円の外部にある点のうち中心から最も遠いものを候補に加えます。外部の点がなければ、候補集合の最小円が全点を覆っているため、全体の最小円として確定します。
4. 全体走査は 8 回までです。確定しなければ、全点に対して乱択増分法を行います。

走査の判定には、除算を使わない整数の式（次節の $F$）を使います。$F$ は外部で正、円周上で $0$、内部で負で、外部では中心から遠いほど大きくなります。座標幅が $M\le 28000$ なら項の絶対値の和は $12M^4<2^{63}$ なので 64 bit で計算し、そうでなければ `Wide` で計算します。候補集合の最小円と乱択増分法の判定は、常に `contains`（`Wide`）です。

### 円の内外判定

支持点 `points[0]` を原点とする座標 $(x, y)$ で、円の中心を整数 $s,t$ と $d>0$ により $(s, t)/(2d)$ と表します。このとき

$$F = d\,(x^2+y^2) - s\,x - t\,y$$

の符号が、内部で負、円周上で $0$、外部で正です。$F/d$ は点の円に関する方べきで、除算は不要です。`size == 1` は $d=1$、$s=t=0$、`size == 2` は $d=1$ で $(s, t)$ が 2 点目との差です。`size == 3` では外接円の中心の公式から求め、$d$ が正になるように向きをそろえます。`CirclePredicate` は $d, s, t$ と原点を構築時に求めて保持し、`classify(p)` は $F$ の符号だけを調べます。

## 計測

計測用のプログラムは `benchmarks/geometry.cpp.in` です。旧版と同じ入力で比べる手順は、先頭のコメントにあります。
