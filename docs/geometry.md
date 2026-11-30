---
title: geometry
documentation_of: //Geometry/geometry.hpp
---

## 概要

平面上の点、直線、線分、円を扱う関数群です。以下の宣言は名前空間 `geom` に属します。`ld` は `long double` です。

## 型とコンストラクタ

```cpp
using Point = std::complex<ld>;
const ld EPS = 1e-7;

struct Line {
    Point a, b;
    Line() = default;
    Line(Point a, Point b);
    Line(ld A, ld B, ld C);
};

struct Segment : Line {
    Segment() = default;
    Segment(Point a, Point b);
};

struct Circle {
    Point p;
    ld r;
    Circle() = default;
    Circle(Point p, ld r);
};
```

- `Point` の実部を $x$、虚部を $y$ とします。
- `Line` の `a`, `b` は直線上の異なる二点です。係数指定では $Ax+By=C$ を表します。`equal` で $A$ または $B$ がゼロと判定されるとその項を無視するため、少なくとも一方はゼロと判定されない必要があります。両係数がゼロ扱いされない場合は、切片で作る二点が異なることが必要です。例えば $C=0$ では二点が一致します。
- `Segment` は両端点 `a`, `b` を持つ線分です。直線に委譲する演算では端点が異なることが必要です。
- `Circle` は中心 `p` と半径 `r` を持ちます。半径は $r\ge0$ を指定します。実装のアサートは $r\ge-\mathrm{EPS}$ です。デフォルト構築時は `r` を使う前に設定します。

## 関数

```cpp
inline bool equal(const ld& a, const ld& b);
ld dot(const Point& a, const Point& b);
ld cross(const Point& a, const Point& b);
Point rotate(const Point& p, const ld& theta);
int ccw(const Point& p, Point q, Point r);
Point projection(const Line& l, const Point& p);
Point projection(const Segment &l, const Point &p);
Point refrection(const Line& l, const Point& p);
bool is_orthogonal(const Line& s, const Line& t);
bool is_parallel(const Line& s, const Line& t);
Point cross_point(const Line& s, const Line& t);
Point cross_point(const Segment& s, const Segment& t);
Point gaisin(Point p, Point q, Point r);
```

- `equal` は $|a-b|<\mathrm{EPS}$ を判定します。`dot` は内積、`cross` は外積の符号付きスカラー $a_xb_y-a_yb_x$、`rotate` は原点のまわりに反時計回りに $\theta$ ラジアン回転した点を返します。
- `ccw` は $u=q-p,\ v=r-p$ として、外積が $\mathrm{EPS}$ より大きければ $1$、$-\mathrm{EPS}$ 未満なら $-1$、次に内積が負なら $-2$、$|u|^2<|v|^2$ なら $2$、それ以外は $3$ を返します。$p\ne q$ の厳密な共線の場合、最後の値は $r$ が線分 $pq$ 上にあることを表します。
- `projection` は点 `p` から直線への垂線の足を返します。線分を渡した場合も支持直線に射影し、端点への丸めは行いません。`refrection` は直線に関する鏡映を返します。
- `is_orthogonal` と `is_parallel` は方向ベクトルの内積または外積を `equal` でゼロと比較します。いずれも二点が異なる直線を用います。
- `cross_point` は二直線の交点を返します。分母の外積と対応する分子がともにゼロとみなされると `t.a` を返します。平行で別の直線の場合は一意な交点が存在しないため使用できません。線分版は支持直線の交点を計算し、線分上にあるかを検査しません。
- `gaisin` は三点を通る円の外心を返します。三点は相異なり、非共線で、垂直二等分線の交点を数値的に計算できる必要があります。

すべて時間・追加空間 $O(1)$ です。比較に絶対誤差を用いるため、座標や方向ベクトルのスケールにより近接判定の結果は変わります。
