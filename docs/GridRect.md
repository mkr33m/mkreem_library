---
title: GridRect
documentation_of: //Others/GridRect.hpp
---

盤面上の長方形を、行・列とも $0$ 始まりの半開区間 $[top,bottom)\times[left,right)$ で表す構造体です。行が `top` 以上 `bottom` 未満、列が `left` 以上 `right` 未満のマスを指します。端点が分かっているなら `GridRect{top, bottom, left, right}`、左上と大きさなら `from_size`、左上と含まない右下なら `from_corners`、問題文の $1$ 始まりで端を含む範囲なら `from_1based` で作ります。盤面からはみ出しうる範囲は `clipped` で盤面内に切り詰めます。`Grid` の切り出しと外接長方形、二次元累積和、二次元いもす、二次元ハッシュ、最大長方形・最大正方形で共通に使えます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 行の範囲と列の範囲（$0$ 始まり・半開）から作る | `GridRect{top, bottom, left, right}` |
| 左上のマスと、含まない右下の位置から作る | `GridRect::from_corners(top, left, bottom, right)` |
| 左上のマスと高さ・幅から作る | `GridRect::from_size(top, left, h, w)` |
| $1$ 始まりで端を含む範囲（問題文の座標など）から作る | `GridRect::from_1based(top, left, bottom, right)` |
| $0$ 始まりで端を含む範囲から作る | `GridRect::from_corners(top, left, bottom + 1, right + 1)` |
| 盤面からはみ出しうる範囲を盤面内に収める | `rect.clipped(h, w)` |
| 盤面内か調べる。高さ・幅・マス数を求める | `in_bounds(h, w)`、`height()`・`width()`・`area()` |
| `int` に収まらない座標で和・加算をする | `GridRect` は使わず、`Imos2D::add_clipped`・`PrefixSum2D::sum_clipped` の `long long` 版を使う |

## 使用例

```cpp
#include <climits>
#include <iostream>

#include "Others/GridRect.hpp"

// 端点を top bottom left right の順に出力する
void show(const GridRect& r) {
    std::cout << r.top << ' ' << r.bottom << ' ' << r.left << ' ' << r.right << '\n';
}

int main() {
    // 行 1..3、列 2..4 の長方形を 4 通りで作る（出力はすべて 1 4 2 5）
    show(GridRect{1, 4, 2, 5});                // top, bottom, left, right
    show(GridRect::from_corners(1, 2, 4, 5));  // top, left, bottom, right（右下は含まない）
    show(GridRect::from_size(1, 2, 3, 3));     // top, left, 高さ, 幅
    show(GridRect::from_1based(2, 3, 4, 5));   // top, left, bottom, right（1 始まり・端を含む）

    // 4 行 6 列の盤面からはみ出す長方形
    const GridRect r{-2, 6, 3, 9};
    std::cout << r.in_bounds(4, 6) << '\n';    // 0（盤面に収まっていない）
    const GridRect c = r.clipped(4, 6);
    show(c);                                   // 0 4 3 6
    std::cout << c.height() << ' ' << c.width() << ' ' << c.area() << '\n';  // 4 3 12

    // 端点が極端なときは、差を取る前に clipped する
    // （huge.height() は 1 - INT_MIN が int に収まらないので呼べない）
    const GridRect huge{INT_MIN, 1, 1, INT_MAX};
    show(huge.clipped(2, 3));                  // 0 1 1 3
}
```

引数の並びは形式ごとに違います。`GridRect{top, bottom, left, right}` は行の範囲、列の範囲の順です。対角で指定する `from_corners` と `from_1based` は、左上の行・列、右下の行・列の順なので `top, left, bottom, right` になります。`from_size` は左上の行・列に高さ、幅が続きます。同じ長方形でも、`GridRect{1, 4, 2, 5}` と `from_corners(1, 2, 4, 5)` では 2 番目と 3 番目の値が入れ替わります。`u d l r` の順に読んだ $1$ 始まりの値は `from_1based(u, l, d, r)` に並べ替えて渡します（`tests/verify/grid/abc434_d.test.cpp`）。

## API 早見表

`h`、`w` は、`from_size` では長方形の高さ・幅、`clipped` と `in_bounds` では盤面の高さ・幅です。メンバ関数と `from_*` はすべて `constexpr` です。前提の違反を `assert` で検出するのは `from_*` と `clipped` だけで、`NDEBUG` 下ではその検査もなくなり、動作は保証されません。`height()`・`width()`・`area()` は差の範囲を検査しないので、差が `int` に収まらないとオーバーフロー（未定義動作）になります。

| 操作 | 内容 | 前提 |
| --- | --- | --- |
| `GridRect{top, bottom, left, right}` | $[top,bottom)\times[left,right)$ を直接指定する。検査はしない | 長方形として使うには $top\le bottom$、$left\le right$ |
| `GridRect{}` | 全端点が $0$ の空長方形 | なし |
| `from_corners(top, left, bottom, right)` | 左上のマスと、含まない右下 $(bottom,right)$ から作る。`GridRect{top, bottom, left, right}` と同じ長方形 | $top\le bottom$、$left\le right$ |
| `from_1based(top, left, bottom, right)` | $1$ 始まり・両端を含む $[top,bottom]\times[left,right]$ から作る。`GridRect{top - 1, bottom, left - 1, right}` と同じ長方形 | $1\le top\le bottom$、$1\le left\le right$ |
| `from_size(top, left, h, w)` | 左上のマスと、長方形の高さ `h`・幅 `w` から作る。`GridRect{top, top + h, left, left + w}` と同じ長方形 | $h,w\ge0$、`top + h` と `left + w` が `int` に収まる |
| `clipped(h, w)` | 各端点を $[0,h]$、$[0,w]$ に切り詰め、盤面 $h\times w$ に収まる長方形を返す | $top\le bottom$、$left\le right$、$h,w\ge0$ |
| `height()`、`width()` | `bottom - top`、`right - left`（`int`） | 差が `int` に収まる |
| `area()` | `height() * width()`（`long long`） | 同上 |
| `in_bounds(h, w)` | $0\le top\le bottom\le h$ かつ $0\le left\le right\le w$ なら `true` | なし |

## 注意点

- `top == bottom` または `left == right` の長方形は空で、行・列の両方の差（`bottom - top` と `right - left`）が `int` に収まるなら `area()` は $0$ です（`area()` は `height()` と `width()` の両方を計算するので、片方が $0$ でも、もう片方の差が収まらないとオーバーフローして未定義動作です）。空でも、`in_bounds(h, w)` が `true` になるのは端点が盤面の範囲 $[0,h]$、$[0,w]$ に入っているときだけです。たとえば `GridRect{3, 3, 0, 0}.in_bounds(3, 5)` は `true`、`GridRect{5, 5, 0, 0}.in_bounds(3, 5)` は `false` です。`from_1based` は端を含む閉区間なので空にならず、空の長方形は `GridRect{}`、`from_corners`、`from_size`（`h` か `w` が $0$）で作ります。
- 集成体初期化と `from_*` は盤面の大きさを検査しません。`PrefixSum2D::sum` や `Imos2D::add` は、空の長方形も含めて盤面内（`in_bounds`）が前提です。はみ出すかもしれないときは `clipped(h, w)` を通してから渡します。結果は必ず `in_bounds(h, w)` を満たし、盤面と交わらない長方形は高さまたは幅が $0$ の空になります。
- 端点、`h`、`w`、`height()`、`width()` は `int` です。`height()` と `width()` は `bottom - top`、`right - left` を `int` で計算するので、`top` が負で `bottom` が大きいなど、差が `int` に収まらない長方形ではオーバーフロー（未定義動作）になります。端点が極端な値になりうるときは、差を取る前に `clipped(h, w)` で盤面内に切り詰めます。`clipped` は端点を `long long` で比べるので、`INT_MIN` や `INT_MAX` の端点でも安全です。盤面内の長方形なら差は `int` に収まり、`area()` は `long long` なのでオーバーフローしません。`int` に収まらない座標は `GridRect` では表せません。
- `==` や `<` は定義されていません。端点ごとに比べます。構造化束縛は `auto [top, bottom, left, right] = rect;` の順です。

## 関連ヘッダーでの使い方

| ヘッダー | `GridRect` を使う API |
| --- | --- |
| [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) | `sum(rect)`、`sum_clipped(rect)` |
| [Imos2D](https://mkr33m.github.io/mkreem_library/DataStructure/Imos2D.hpp.html) | `add(rect, value)`、`add_clipped(rect, value)` |
| [Grid](https://mkr33m.github.io/mkreem_library/String/Grid.hpp.html) | `subgrid(rect)`、`bounding_box(x)`（`std::optional<GridRect>` を返す） |
| [RollingHash2D](https://mkr33m.github.io/mkreem_library/String/RollingHash2D.hpp.html)、[DynamicRollingHash2D](https://mkr33m.github.io/mkreem_library/String/DynamicRollingHash2D.hpp.html) | `get(rect)`、`value(rect)`、`equal(a, b)` |
| [LargestRectangle](https://mkr33m.github.io/mkreem_library/Algorithm/LargestRectangle.hpp.html)、[LargestSquare](https://mkr33m.github.io/mkreem_library/Algorithm/LargestSquare.hpp.html) | 戻り値が `GridRect`。見つからないときは `GridRect{}` |

これらのヘッダーは `Others/GridRect.hpp` を読み込むので、別に include する必要はありません。`GridRect` を受け取る関数には `{top, bottom, left, right}` もそのまま渡せます（`imos.add({0, 1, 0, 1})` など）。次の例は、各ヘッダーを include 済みとした断片です。

```cpp
// PrefixSum2D: 1 2 3 / 4 5 6 の長方形和
PrefixSum2D<long long> sums(2, 3, [](int i, int j) { return 3 * i + j + 1; });
sums.sum(GridRect::from_1based(1, 2, 2, 3));  // 行 0..1、列 1..2: 2 + 3 + 5 + 6 = 16
sums.sum_clipped(GridRect{-1, 9, 2, 9});      // 盤面内の行 0..1、列 2: 3 + 6 = 9

// Imos2D: 長方形への加算
Imos2D<int> imos(3, 4);
imos.add(GridRect::from_1based(1, 2, 2, 3));  // 行 0..1、列 1..2 に +1
imos.add_clipped(GridRect{2, 9, -3, 2});      // 盤面内の行 2、列 0..1 に +1
// imos.build() は { {0, 1, 1, 0}, {0, 1, 1, 0}, {1, 1, 0, 0} }

// Grid: 外接長方形で切り出す
Grid<char> shape({"......", "..###.", "...#..", "....#."});
GridRect box = *shape.bounding_box('#');      // top=1, bottom=4, left=2, right=5
Grid<char> core = shape.subgrid(box);         // "###", ".#.", "..#"

// RollingHash2D: 2 つの部分長方形の内容が同じか
RollingHash2D image({"abab", "cdcd"});
bool same = image.equal(GridRect::from_size(0, 0, 2, 2), GridRect::from_size(0, 2, 2, 2));  // true

// LargestRectangle: 結果は GridRect
std::vector<std::string> rows = {"..#", "..."};
GridRect best = largest_rectangle(rows, [](char c) { return c == '.'; });  // {0, 2, 0, 2}、area() は 4
```

端点が `int` を超える問題では `GridRect` を使いません。`Imos2D::add_clipped(top, bottom, left, right, value)` と `PrefixSum2D::sum_clipped(top, bottom, left, right)` は、`long long` の端点を受け取って盤面に切り詰めます。`PrefixSum2D::sum_periodic(top, bottom, left, right)` は、原点から盤面を上下左右に敷き詰めた座標での長方形和を、`long long` の端点で求めます。いずれも $top\le bottom$、$left\le right$ が前提で、`sum_periodic` にはこのほかの条件もあるので PrefixSum2D のページで確認してください。

## 計算量

すべての操作が $O(1)$ 時間で、動的な確保はありません。
