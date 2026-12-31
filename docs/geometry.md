---
title: geometry
documentation_of: //Geometry/geometry.hpp
---

点・直線・線分・円・多角形を実数座標で扱います。直線や線分の共通部分には `intersection`、円周との交点には `cross_point`、凸多角形への内外判定を繰り返すときは `convex_contains` を使います。点がすべて同一直線上にあるかは `is_collinear` で判定できます。

## 使用例

```cpp
#include "Geometry/geometry.hpp"

int main() {
    using namespace geom;
    Polygon hull = convex_hull({ {0, 0}, {3, 0}, {3, 2}, {0, 2}, {1, 1}});
    auto position = convex_contains(hull, Point(1, 1)); // INSIDE

    Segment a({0, 0}, {3, 0}), b({2, 0}, {4, 0});
    auto common = intersection(a, b);
    if (auto overlap = std::get_if<Segment>(&common)) {
        // overlap->a == Point(2, 0), overlap->b == Point(3, 0)
    }

    Segment s({0, 0}, {1, 0});
    auto ends = cross_point(Circle({0.5L, 0}, 0.5L), s);          // (0, 0), (1, 0) の 2 点。端点も含む。
    auto miss = cross_point(Circle({1 + 5e-8L, 0}, 1e-8L), s);    // 空。円周の交点は端点の外側 4e-8 以上離れる。

    Point p(0, 0), q(1, 1), r(2, 2), t(3, 4);
    bool three = is_collinear(p, q, r);       // true
    bool many = is_collinear(p, q, r, t);     // false
    Polygon pts = {p, q, r, q};
    bool all = is_collinear(pts);             // true。重複があってもよい。
    bool list = is_collinear({p, q, r, t});   // false

    Point o = (p + q) / 2.0;                  // (0.5, 0.5)。中点。整数除算にはならない。
    Point twice = o * 2;                      // (1, 1)
    Point again = 2 * o;                      // (1, 1)
}
```

`(p + q) / 2.0` などの倍率との演算は `using namespace geom;` がなくても使えます。

## 型と数値の扱い

型・関数・定数は、後述の `Point` と倍率の演算子 3 つを除き、すべて名前空間 `geom` に属します。`ld` は `long double` です。

| 型・定数 | 意味 |
| --- | --- |
| `Point = std::complex<ld>` | 実部が $x$、虚部が $y$。 |
| `p / k`、`p * k`、`k * p` | `p` は `Point`（`std::complex<long double>`）、`k` は `Point` と異なる算術型（`int`、`double` など）。`k` を `long double` に変換して計算し、結果は `Point` です。`int` の `k` でも整数除算にはなりません。`p / k` の `k` は $0$ 以外。時間・追加空間 $O(1)$。`Point` が `std::complex` の別名のため、この 3 つの演算子だけはグローバルに置いてあり、`using namespace geom;` なしで使えます。`long double` との演算や `Point` 同士の複素数演算は従来どおり標準ライブラリが処理します。整数版 `geom_int::Point` には影響しません。 |
| `Line(a, b)` | 2 点を通る有向直線。`Line(A, B, C)` は $Ax+By=C$ を表し、$A,B$ の少なくとも一方が非零。係数指定では、保持する 2 点を使用する座標精度で区別できること。 |
| `Segment(a, b)` | 両端を含む線分。`Line` を継承しています。`a == b` の直線・線分は一点集合として扱います。 |
| `Circle(p, r)` | 中心 `p` と非負の半径 `r`。既存コンストラクタとの互換のため $-\mathrm{EPS}\le r<0$ は $0$ に丸めます。既定値は原点・半径 $0$。 |
| `Polygon = std::vector<Point>` | 境界を巡回順に並べた頂点列。始点の再掲は不要です。 |
| `Containment` | `OUTSIDE = 0`、`BOUNDARY = 1`、`INSIDE = 2`。 |
| `EPS = 1e-7` | `equal(a, b)` は $\lvert a-b\rvert<\mathrm{EPS}$。 |

入力は有限で、演算途中の差・積・距離と生成される座標が `long double` で表現できる範囲を想定します。交差・内外判定の外積の符号は積の大きさに応じた丸め誤差を許容し、線分の座標範囲は順序比較で判定します。円の距離比較には、比較値の絶対値の最大を $S$ として $\mathrm{EPS}\min(1,S)+8\epsilon S$ を使います。$\epsilon$ は型の機械イプシロンです。ソートは通常の厳密な辞書順で行い、凸包の向き判定は計算した外積を $0$ と直接比較します。厳密な整数座標判定には整数版を使えます。

## 基本演算・直線・線分

以下の関数は時間・追加空間 $O(1)$ です。引数の組は代表的な順序で示しています。`is_intersect`・`distance` は、表記を入れ替えた順序にも対応します。

| API | 結果・退化時の動作 |
| --- | --- |
| `dot(a, b)` / `cross(a, b)` | 内積 / 外積の符号付きスカラー $a_xb_y-a_yb_x$。 |
| `rotate(p, theta)` | 原点のまわりに反時計回りに `theta` ラジアン回転。 |
| `ccw(p, q, r)` | $u=q-p, v=r-p$ として、外積が $\mathrm{EPS}$ より大なら `COUNTER_CLOCKWISE = 1`、$-\mathrm{EPS}$ 未満なら `CLOCKWISE = -1`。続いて内積が負なら `ONLINE_BACK = -2`、$\lvert u\rvert^2<\lvert v\rvert^2$ なら `ONLINE_FRONT = 2`、その他は `ON_SEGMENT = 3`。従来の戻り値を維持します。 |
| `projection(line, p)` / `projection(segment, p)` | 支持直線への射影。端点の等しいときはその端点。 |
| `reflection(line, p)` / `refrection(line, p)` | 直線に関する鏡映。同一点を両端に持つ直線ではその点に関する点対称。従来の綴りは別名です。 |
| `is_parallel(line, line)` / `is_orthogonal(line, line)` | 平行 / 直交の判定。長さ $0$ の方向はどちらも `false`。 |
| `intersection(Line, Line)` / `intersection(Line, Segment)` / `intersection(Segment, Segment)` | `Intersection = std::variant<std::monostate, Point, Segment, Line>`。順に空集合、一点、端点が辞書順の重複線分（二線分の場合）、一致する直線。直線と線分が重なるときは線分をそのまま返します。`(Segment, Line)` にも対応します。 |
| `cross_point(Line, Line)` | 一点ならその点、一致する二直線なら第 2 引数の `a`。共通点がなければ `std::domain_error`。 |
| `cross_point(Segment, Segment)` | 線分の共通点が一点ならその点。重なりでは第 2 線分の `a` が重なりに属する場合はその点、その他は重なりの辞書順先頭。線分に共通点がなければ支持直線版 `cross_point(Line, Line)` に委譲し、`intersection(Line, Line)` の結果に従います。支持直線が一点で交わるなら線分の外にあるその交点、平行でも一致する直線なら第 2 引数の `a`（例: `s=(0,0)-(1,0)`, `t=(2,0)-(3,0)` なら `(2,0)`）を返します。一点線分を含む場合も同様で、支持集合（一点線分ではその点）に共通点がなければ `std::domain_error` です。線分上に共通点があるかまで調べる場合は `intersection` を使います。 |
| `is_intersect` | 点と直線、点と線分、または上記の直線・線分の各組に共通点があるか判定。 |
| `distance` | 点同士、点と直線、点と線分、または上記の直線・線分の各組の最短距離。線分と点の距離では、射影が線分の外に出る場合は近い端点までの距離です。 |
| `distance_squared(a, b)` | 2 点間の距離の二乗。 |
| `p / k` / `p * k` / `k * p` | `Point` を算術型の倍率 `k` で割る・掛ける。例: `(p + q) / 2.0` で中点。型の説明の表を参照。 |

## 多角形と点集合

一般の多角形 API では単純多角形を使います。頂点数は `int` の範囲内を想定します。

| API | 結果・前提 | 時間 |
| --- | --- | --- |
| `signed_area(p)` / `area(p)` | 符号付き面積（反時計回りが正） / 面積の絶対値。3 点未満なら $0$。 | $O(N)$ |
| `perimeter(p)` | 閉じた周長。空・一点なら $0$、二点なら線分長の 2 倍。 | $O(N)$ |
| `is_convex(p)` | 回転方向が一貫しているか。時計回り・反時計回り、連続重複、共線な連続辺を許容し、座標の丸めでほぼ一直線になった曲がりも共線として扱います。空・一点・二点では `true`。 | $O(N)$ |
| `contains(p, x)` | 内外または境界。空なら外部、一点・二点なら一致する範囲が境界。 | $O(N)$ |
| `is_collinear(a, b, c)` / `is_collinear(a, b, c, d, ...)` / `is_collinear(points)` / `is_collinear({a, b, c, ...})` | すべての点が同一直線上にあるか。`Point` を 3 点、または 4 点以上個別に渡せます。`points` は `Polygon`（`std::vector<Point>`）、波括弧は `std::initializer_list<Point>`。重複を含んでもよく、空・一点・二点、または異なる点が 2 個以下なら `true`。入力は変更しません。辞書順最小の点と最大の点を基準に、`is_intersect(Line, Point)` と同じ `detail::side` で判定します。積の大きさに応じた丸め誤差を許容し、`ccw` の固定 `EPS` とは異なります。 | 3 点 $O(1)$、一般に $O(N)$ |
| `convex_hull(points, keep_boundary = false)` | 辞書順最小を先頭とする反時計回りの頂点列。重複を除きます。`true` は辺上の点も残します。全点共線なら `false` は両端、`true` は全ての異なる点を辞書順に返します。 | $O(N\log N)$ |
| `convex_diameter(hull)` | 巡回順の凸多角形の最大頂点間距離。両方の向き、連続重複、共線な辺上点を許容し、座標の丸めでほぼ一直線になった中間点も取り除きます。空・一点では $0$。 | $O(N)$ |
| `convex_cut(hull, line)` | 有向直線の左側とその境界を残します。結果が一点・線分・空になる場合もあります。線を指定する 2 点が同一なら全体を残します。 | $O(N)$ |
| `convex_contains(hull, x)` | `convex_hull(points)` のように、辺上の中間点・重複を除いた凸多角形での内外判定。時計回りにも対応。頂点数 $0$～$2$ も使用可。 | $O(\log N)$ |
| `closest_pair(points)` / `farthest_pair(points)` | 入力順の相異なる添字対を `std::optional<std::pair<int, int>>` で返します。2 点未満は `std::nullopt`。重複や同率の候補を許容します。 | $O(N\log N)$ |
| `minimum_enclosing_circle(points, seed)` | 最小包含円を `std::optional<Circle>` で返します。空は `std::nullopt`、一点や全点一致は半径 $0$。任意の乱数シードを指定でき、省略時は `std::random_device` を使用。最後に計算された中心で全点を含むよう半径を丸めます。 | 期待 $O(N)$、最悪 $O(N^3)$ |

凸包の構築、直径、切断、最近・最遠点対、最小包含円は追加空間 $O(N)$ を使用します。他の多角形クエリは追加空間 $O(1)$ です。`is_collinear` も `Polygon` と `std::initializer_list` を渡す版は追加空間 $O(1)$ で、3 点版は $O(1)$ です。4 点以上を個別に渡す版は内部で $N$ 個の `Point` の初期化リストを一時的に作るため、追加空間 $O(N)$ です。

## 円と三角形

円の交差・交点 API は **円周** を対象とします。線分全体が円の内部にある場合、円周と線分に共通点はありません。`contains` は内部・境界・外部を区別します。

円と線分では、まず支持直線との交点を求め、線分に沿った位置が $[0,L]$（$L$ は線分長）から許容幅 $\mathrm{tol}$ 以内に収まる交点だけを残します。$\mathrm{tol}=\mathrm{EPS}\min(1,L,r)+8\epsilon(L+r+D)$ で、$r$ は円の半径、$D$ は線分の両端点から円の中心までの距離の大きい方、$\epsilon$ は `long double` の機械イプシロンです。端点付近の交点を拾うための幅で、小さな円や短い線分では $\mathrm{EPS}$ の項が $r$ や $L$ に比例して小さくなります。端点を入れ替えても同じ幅です。許容幅の内側にある交点は、座標を線分上に丸めずにそのまま返します。`is_intersect(Circle, Segment)` は、この交点が 1 つ以上あるかの判定です。

| API | 結果 |
| --- | --- |
| `contains(Circle, Point)` | 円の内外・境界。半径 $0$ では中心のみ境界。 |
| `circle_relation(a, b)` | `CircleRelation` の `CONTAINED`（一方が他方の内側）、`INTERNALLY_TANGENT`、`SECANT`、`EXTERNALLY_TANGENT`、`SEPARATE`、`COINCIDENT`。中心と半径の双方が等しい円は一致。点円が正半径の円周上にある場合は内接扱い。 |
| `is_intersect(Circle, Line/Segment/Circle)` | 円周と直線・線分・円周に共通点があるか。`(Line/Segment, Circle)` にも対応。円が一致する場合も `true`。 |
| `cross_point(Circle, Line/Segment/Circle)` | `std::vector<Point>` で交点を返します。空・接点 1 個・交点 2 個。直線・線分版は有向直線に沿う順序で、円同士の順序は任意です。正半径の一致する円の円周には無限個の共通点があり、空ベクトルを返します。一致する点円はその一点を返します。`(Line/Segment, Circle)` にも対応。 |
| `tangent_points(c, p)` | 点から円に引ける接線の接点。内部・境界・外部からはそれぞれ 0、1、2 個。点円では中心 1 個。 |
| `common_tangents(a, b)` | 共通接線の `std::vector<Line>`。`line.a` が第 1 円の接点。接線が無限にある同心・同半径では空。同心・異半径でも空。正半径の二円の本数は、離れていれば 4、外接なら 3、交われば 2、内接なら 1、内包なら 0 です。異なる点円同士は両中心を通る 1 本、片方が点円ならその点を通るもう一方の円の接線。 |
| `circumcenter(a, b, c)` / `gaisin(a, b, c)` / `circumcircle(a, b, c)` | 三角形の外心 / 従来名 / 外接円。共線または重複により三角形が退化する場合は `std::domain_error`。 |
| `incenter(a, b, c)` / `incircle(a, b, c)` | 三角形の内心 / 内接円。退化時は `std::domain_error`。 |
| `intersection_area(Circle, Circle)` / `intersection_area(Circle, Polygon)` | 円盤の共通面積 / 円盤と単純多角形の共通面積。時間はそれぞれ $O(1)$、$O(N)$。 |

共通面積の多角形版を除き、円と三角形の演算はいずれも時間 $O(1)$ です。追加空間はいずれも $O(1)$ です。
