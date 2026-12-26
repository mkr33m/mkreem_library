---
title: ArgSort
documentation_of: //Geometry/ArgSort.hpp
---

## 概要

整数座標の点を、中心から見た偏角順に並べます。零ベクトルと半平面を判定したあと、外積の符号で偏角を比べます。浮動小数点は使いません。

- 通常の順序は、中心を先頭の独立したグループにし、続けて基準方向を含む角度 $0$ から一周分（$[0,2\pi)$）を並べます。基準方向は既定で $x$ 軸の正方向、回転は反時計回りです。
- 原点中心で `std::sort` の比較関数だけが欲しいときは `argcmp`、ほかは `arg_sort` を使います。
- 中心の移動、元の添字、安定ソート、同偏角の距離順、整列済み列での検索・グループ化・重複除去にも対応します。
- Library Checker の偏角ソート (`atan2` と同じ $(-\pi,\pi]$ の順) には `arg_sort_atan2` を使います。

点の型は `std::pair<T, T>` と `geom_int::Point`（`Geometry/geometry_integer.hpp`）です。同じ整数型の座標 2 つに分解でき、幅が 64 bit 以下であれば、それ以外の型も使えます。

## 使用例

### 基本: argcmp と arg_sort

```cpp
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
#include "Geometry/ArgSort.hpp"

int main() {
    using P = std::pair<int, int>;
    std::vector<P> v = { {0, -1}, {-1, 0}, {0, 1}, {1, 0}, {0, 0} };

    // 関数ポインタとして渡す。pair<int, int> なので T = int を明示する。
    std::sort(v.begin(), v.end(), argcmp<1, 0, false, int>);
    // 零ベクトルが先頭、その後は反時計回り
    assert((v == std::vector<P>{ {0, 0}, {1, 0}, {0, 1}, {-1, 0}, {0, -1} }));

    // 上向きから時計回り
    arg_sort<0, 1, true>(v);
    assert((v == std::vector<P>{ {0, 0}, {0, 1}, {1, 0}, {0, -1}, {-1, 0} }));
}
```

### 同偏角の扱い、元の添字

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Geometry/ArgSort.hpp"

int main() {
    using P = std::pair<int, int>;
    std::vector<P> v = { {3, 0}, {1, 0}, {0, 2}, {0, 0}, {-1, 0} };

    // 同じ偏角は入力順 (arg_sort_index は常に安定)
    assert((arg_sort_index(v) == std::vector<int>{3, 0, 1, 2, 4}));
    // 中心に近い順
    assert((arg_sort_index(v, ArgTie::NearFirst) == std::vector<int>{3, 1, 0, 2, 4}));

    arg_sort(v, ArgTie::FarFirst);  // 遠い順
    assert((v == std::vector<P>{ {0, 0}, {3, 0}, {1, 0}, {0, 2}, {-1, 0} }));
}
```

### 中心・基準方向・時計回りと整列済み列の操作

中心 $(1,1)$、基準方向を上 $(0,1)$、時計回り、同偏角は遠い順にします。

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Geometry/ArgSort.hpp"

int main() {
    using P = std::pair<int, int>;
    std::vector<P> v = { {3, 1}, {-1, 1}, {5, 5}, {1, 3}, {1, 1}, {1, -1}, {2, 2} };
    P center{1, 1}, dir{0, 1};
    ArgOrder opt(center, dir, true, ArgTie::FarFirst);

    arg_sort(v, opt);
    // 中心、上、右上 (遠い順)、右、下、左
    assert((v == std::vector<P>{ {1, 1}, {1, 3}, {5, 5}, {2, 2}, {3, 1}, {1, -1}, {-1, 1} }));
    assert(is_arg_sorted(v, opt));

    // 区間は 0-indexed の半開区間 [l, r)
    assert(arg_equal_range(v, P{9, 9}, opt) == std::make_pair(2, 4));
    assert(arg_lower_bound(v, center, opt) == 0 && arg_upper_bound(v, center, opt) == 1);
    auto groups = arg_group(v, opt);
    assert(groups.size() == 6 && groups[2] == std::make_pair(2, 4));

    arg_unique(v, opt);  // 各偏角の先頭だけ残す
    assert((v == std::vector<P>{ {1, 1}, {1, 3}, {5, 5}, {3, 1}, {1, -1}, {-1, 1} }));
}
```

### geom_int::Point と atan2 順

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Geometry/ArgSort.hpp"
#include "Geometry/geometry_integer.hpp"

int main() {
    using geom_int::Point;
    std::vector<Point> v = { {1, 0}, {0, 0}, {-1, 0}, {0, -1}, {0, 1} };

    arg_sort_atan2(v);
    // (0,-1) が先頭、(0,1) の後に負の x 軸が末尾。
    // 中心と (1,0) は同じ角度 0 で、この 2 つの順序は不定。
    assert((v[0] == Point{0, -1} && v[3] == Point{0, 1} && v[4] == Point{-1, 0}));
    assert(arg_equal_range(v, Point{0, 0}, ArgOrder::atan2()) == std::make_pair(1, 3));

    assert(same_direction(Point{2, 4}, Point{1, 2}));
    assert(opposite_direction(Point{2, 4}, Point{-1, -2}));
    assert(!same_direction(Point{0, 0}, Point{1, 0}));  // 零ベクトルを含むと偽
}
```

## API 早見表

以下の関数は `template <int dx = 1, int dy = 0, bool cw = false, class P, class Order = ArgTie>` です。`P` は `vector<P>` から推論され、`opt` は `ArgTie` または `ArgOrder` です（省略時は `ArgTie::None`）。`(dx, dy)` は基準方向、`cw` が真なら時計回りです。

| 関数 | 戻り値 | 内容 |
| --- | --- | --- |
| `arg_sort(v, opt)` | `void` | `v` を偏角順に並べ替える。安定ではない |
| `arg_sorted(v, opt)` | `vector<P>` | 並べ替えたコピーを返す。`v` は変わらない |
| `stable_arg_sort(v, opt)` | `void` | 安定ソート。同値の要素は入力順を保つ |
| `arg_sort_index(v, opt)` | `vector<int>` | 整列後の `i` 番目が元の何番目かを返す。同値なら入力順。`v` は変わらない |
| `is_arg_sorted(v, opt)` | `bool` | 順序どおりか（`ArgTie` も含めて判定） |
| `arg_lower_bound(v, a, opt)` | `int` | 偏角が `a` 以上になる最初の位置 |
| `arg_upper_bound(v, a, opt)` | `int` | 偏角が `a` より大きくなる最初の位置 |
| `arg_equal_range(v, a, opt)` | `pair<int, int>` | 偏角が `a` と等しい区間 `[l, r)` |
| `arg_unique(v, opt)` | `void` | 偏角が等しい連続区間の先頭だけを残す。`v` を破壊的に変更 |
| `arg_group(v, opt)` | `vector<pair<int, int>>` | 偏角が等しい区間 `[l, r)` を左から順に返す |

以下は上のテンプレート引数を持たない関数・クラスです。

| 名前 | 内容 |
| --- | --- |
| `argcmp<dx, dy, cw, T>(a, b)` | `pair<T, T>` 用の比較関数（原点中心、`ArgTie` なし）。`a` が先なら真。先頭 3 つのテンプレート引数の既定値は `dx = 1`、`dy = 0`、`cw = false`。直接呼び出すときは `T` が引数から推論される。`std::sort` に関数ポインタとして渡すときは推論されないので、`argcmp<1, 0, false, int>` のように型を明示するのを推奨（`T` の既定は `long long`） |
| `arg_sort_atan2(v)` | 原点中心の atan2 順で並べる。`arg_sort(v, ArgOrder::atan2())` と同じ |
| `same_direction(a, b)` | 原点から見て同じ向きなら真。どちらかが零ベクトルなら偽 |
| `opposite_direction(a, b)` | 原点から見て逆向きなら真。どちらかが零ベクトルなら偽 |
| `ArgOrder(center, direction, clockwise, tie)` | 実行時に中心・基準方向・回転方向・`ArgTie` を指定する比較オブジェクト。全引数に既定値あり（原点、$(1,0)$、反時計回り、`None`） |
| `ArgOrder::atan2(center, tie)` | $(-\pi,\pi]$ の順（atan2 順）の `ArgOrder`。中心の既定は原点 |
| `opt.by_angle()` | `ArgOrder` のオブジェクト `opt` の非 static メンバ関数。`ArgTie` を `None` にしたコピーを返す |
| `opt(a, b)` | `ArgOrder` のオブジェクト `opt` は比較関数としても使える。`std::sort(v.begin(), v.end(), opt)` |
| `opt.sort(v)` | `arg_sort(v, opt)` と同じ |

`ArgTie` は同じ偏角（同じ半直線上）の点の順序です。

| 値 | 意味 |
| --- | --- |
| `ArgTie::None` | 同値とする（既定）。`arg_sort` では順序不定 |
| `ArgTie::NearFirst` | 中心に近い順 |
| `ArgTie::FarFirst` | 中心から遠い順 |

### 順序の定義

- **通常**: 中心と一致する点（零ベクトル）が先頭の 1 グループです。以降は基準方向を角度 $0$ とし、$[0,2\pi)$ の順に並べます。基準方向と同じ向きの点は角度 $0$ で、先頭側に入ります。
- **基準方向**: テンプレートの `dx`, `dy` は 0 でない任意の整数ベクトルです（軸方向に限りません）。`dx = dy = 0` はコンパイルエラーです。`ArgOrder` では 0 を渡すと `std::invalid_argument` を投げます。
- **最後の引数**: `ArgTie` を渡すと、中心は原点、方向はテンプレート引数どおりになります。中心・方向を変えたいときは `ArgOrder` を渡します。**非既定の方向テンプレートと `ArgOrder` は併用できません**（`static_assert` で失敗）。方向は `ArgOrder` 側だけで指定します。
- **atan2 順**: 角度は $(-\pi,\pi]$ です。中心は独立せず、正の $x$ 軸（角度 $0$）と同じ偏角になります。負の $x$ 軸（角度 $\pi$）は末尾です。`ArgTie` を指定すると、中心は距離 $0$ の点として扱い、角度 $0$ の中で `NearFirst` なら先頭側、`FarFirst` なら末尾側に入ります。
- **検索・グループ・重複除去**: `ArgTie` と距離を無視し、偏角だけで同値を判定します。`opt` に `ArgTie` が入っていても結果は変わりません。対象は、同じ順序で整列済みの列です。通常の順序では、中心の点は先頭の 1 グループです。
- **`same_direction` と `opposite_direction`**: 中心を持たず、座標を原点からのベクトルとして扱います。距離は無視します。

## 制約・計算量

### 制約

- 基本の対応範囲は、2 つとも同じ整数型で、幅が 64 bit 以下の座標です。
- 符号付き 64 bit の全域に対応します。中心が原点で同偏角の指定（`ArgTie`）がないときは、座標の幅に応じて 64 bit または 128 bit の積を比べます。
- 中心を移すと、座標差の絶対値は最大 $2^{64}-1$ になります。比較方法は次のとおりです。いずれも外積の差自体は作らないため、オーバーフローしません。
  - **比較関数単独**（`opt(a, b)`、`std::sort` に `opt` を渡す場合、`is_arg_sorted`、検索など）と、`ArgTie::NearFirst` / `FarFirst` を指定した `arg_sort`: 座標差の大きさによらず、各積を符号と unsigned 128 bit の絶対値に分けて比べます。
  - **中心が原点でなく `ArgTie::None` の `arg_sort`（未整列のとき）**: 全点の座標差（$x$ と $y$ の両方）が符号付き 64 bit に収まれば、各積を signed 128 bit で作って直接比べます。1 点の 1 成分でも範囲外なら、全点を上の符号と絶対値の比較で並べます。
  - 中心が原点のときは、座標の型に応じた 64 bit または 128 bit の積を比べます。`argcmp` も同じです。

  どの比較でも順序は同じで、結果は変わりません。
- 符号なし型でも使えます。座標は非負として扱います。`ArgOrder` の中心と方向は、符号付き 64 bit に収まる必要があり、超えると `std::out_of_range` を投げます。符号なし 64 bit 座標と負の中心を組み合わせ、座標差の絶対値が $2^{64}-1$ を超える入力は範囲外で、`offset` が `std::out_of_range` を投げます。符号なし型の点には負の座標がないため、`opposite_direction` は常に偽です。
- テンプレートの `dx`, `dy` は `int` で、零ベクトルは指定できません。
- 空列は、すべての関数で正しく扱います。ソート系は何もせず、`is_arg_sorted` は真、`arg_sort_index` と `arg_group` は空、`arg_lower_bound` と `arg_upper_bound` は $0$、`arg_equal_range` は `{0, 0}` を返します。
- `arg_lower_bound`、`arg_upper_bound`、`arg_equal_range`、`arg_unique`、`arg_group` は、**同じ順序で整列済み**であることが前提です。整列されていない列に対する結果は保証しません。
- 位置と区間は `int` の 0-indexed、半開区間 $[l, r)$ です。`std::length_error` は、`arg_sort_index` と `arg_group` では要素数が `int` に収まらないとき、検索では返す位置が `int` に収まらないときに投げます。
- `arg_unique` は各グループの先頭を残し、後ろを削除します。距離順にしたい場合は、先に `ArgTie` を付けて整列します。
- `arg_sort` は、最初に整列済みかを $O(N)$ で確かめ、整列済みならそこで終わります。未整列なら `std::sort` などで並べます。中心が原点でなく `ArgTie::None` のときは、並べる前に全点の座標差が符号付き 64 bit に収まるかを $O(N)$ で追加走査します。

### 計算量

$N$ を要素数とします。比較は 1 回 $O(1)$ です（座標の幅や中心に応じて 64 bit または 128 bit 整数の乗算を使います）。`arg_sort` の整列済み判定と範囲の追加走査は $O(N)$ で、全体の $O(N \log N)$ に含まれます。整列済みなら $O(N)$ で終わります。

| 操作 | 時間 | 追加領域 |
| --- | --- | --- |
| `argcmp`、`same_direction`、`opposite_direction` | $O(1)$ | $O(1)$ |
| `arg_sort`、`arg_sort_atan2` | $O(N \log N)$ | ほぼなし（再帰の $O(\log N)$） |
| `arg_sorted` | $O(N \log N)$ | $O(N)$（コピー） |
| `stable_arg_sort` | $O(N \log N)$ | $O(N)$ |
| `arg_sort_index` | $O(N \log N)$ | $O(N)$ |
| `is_arg_sorted`、`arg_unique`、`arg_group` | $O(N)$ | $O(1)$（`arg_group` は出力 $O(\text{グループ数})$） |
| `arg_lower_bound`、`arg_upper_bound`、`arg_equal_range` | $O(\log N)$ | $O(1)$ |

`stable_arg_sort` と `arg_sort_index` は `std::stable_sort` を使います。追加の作業領域を確保できないときは、時間が $O(N \log^2 N)$ になる場合があります。
