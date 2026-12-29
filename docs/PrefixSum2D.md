---
title: PrefixSum2D
documentation_of: //DataStructure/PrefixSum2D.hpp
---

二次元累積和です。「固定した盤面について、長方形領域の和を多数求めたい」場合に使います。構築後の長方形和 `sum` は $O(1)$ です。文字盤のある文字の個数（`count`）、盤面を上下左右に敷き詰めた平面での和（`sum_periodic`）、同じ大きさの長方形すべての和（`for_each_window`）も求められます。`__int128` に対応した C++17 以上のコンパイラ（64 ビットの GCC・Clang など）が必要です。

座標は 0 始まりの（行, 列）で、長方形は `top, bottom, left, right` の順に渡す半開区間 $[top,bottom)\times[left,right)$ です（`GridRect{top, bottom, left, right}` も同じ並び）。一方、左上と右下の 2 点で指定する `GridRect::from_corners(top, left, bottom, right)` と `GridRect::from_1based(top, left, bottom, right)` は、点ごとに（行, 列）の順に渡すので並びが異なります。`GridRect::from_size(top, left, h, w)` は左上と高さ・幅で指定します。詳しくは [GridRect](https://mkr33m.github.io/mkreem_library/Others/GridRect.hpp.html) を参照してください。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 固定した数値の盤面で、長方形の和を多数 | `read`・二次元ベクトル・`cell(i, j)`・`Grid` のいずれかで構築し、`sum` |
| 文字盤で、ある文字の個数を長方形ごとに | `count(board, x)`（`std::vector<std::string>` や `Grid<char>`） |
| 値を 0 か 1 などに変換してから長方形の和 | 変換関数付きの構築 `PrefixSum2D<T>(rows, map)` |
| 長方形が盤面からはみ出しうる（外側は 0 とみなす） | `sum_clipped` |
| 盤面を上下左右に敷き詰めた平面での和 | `sum_periodic` |
| 同じ大きさの長方形を、すべての位置で | `for_each_window` |
| 長方形への加算を多数した後の盤面で、長方形の和 | [Imos2D](https://mkr33m.github.io/mkreem_library/DataStructure/Imos2D.hpp.html) の `to_prefix` |
| 加算後の各マスの値そのもの | `Imos2D`（`build`、`for_each_cell`） |
| 値の更新とクエリが交互に混ざる | 更新に対応していないため不向き（その都度作り直しが必要） |

## 使用例

### 数値の盤面と長方形和

2 行 3 列の盤面を読み、長方形の和を求めます。1〜3 番目の出力は同じ長方形（行 0..1、列 1..2）を、順に `top, bottom, left, right`、`from_corners`、`from_1based` で指定したものです。

```cpp
#include <iostream>

#include "DataStructure/PrefixSum2D.hpp"

int main() {
    int h, w;
    std::cin >> h >> w;
    const auto sums = PrefixSum2D<long long>::read(h, w);  // h*w 個を行優先で読む

    std::cout << sums.sum(0, 2, 1, 3) << '\n';                          // top, bottom, left, right
    std::cout << sums.sum(GridRect::from_corners(0, 1, 2, 3)) << '\n';  // 左上 (0, 1)、右下 (2, 3) は含まない
    std::cout << sums.sum(GridRect::from_1based(1, 2, 2, 3)) << '\n';   // 1 始まり、右下 (2, 3) も含む
    std::cout << sums.sum(1, 1, 0, 3) << '\n';                          // 空の長方形
    std::cout << sums.sum_clipped(-1, 5, 1, 9) << '\n';                 // 盤面との共通部分（行 0..1、列 1..2）
    std::cout << sums.total() << ' ' << sums.row_sum(1) << ' ' << sums.column_sum(2) << '\n';
}
```

入力:

```text
2 3
1 2 3
4 5 6
```

出力:

```text
16
16
16
0
16
21 15 9
```

### 文字盤の個数と周期和

文字盤を上下左右に敷き詰めた平面で、長方形内の `B` の個数を数えます。1 行目は文字盤の行数 `h` とクエリ数 `q`、続く `h` 行が文字盤、残りの `q` 行が `top bottom left right` です。右下を含む閉区間で与えられる問題（ABC331 D など）では、左上 $(a,b)$、右下 $(c,d)$ なら `sum_periodic(a, c + 1, b, d + 1)` と終端に 1 を足して半開にします。

```cpp
#include <iostream>
#include <string>
#include <vector>

#include "DataStructure/PrefixSum2D.hpp"

int main() {
    int h, q;
    std::cin >> h >> q;
    std::vector<std::string> tile(h);
    for (auto& row : tile) std::cin >> row;
    const auto black = PrefixSum2D<long long>::count(tile, 'B');  // 'B' を 1、それ以外を 0 と数える
    while (q--) {
        long long top, bottom, left, right;
        std::cin >> top >> bottom >> left >> right;
        std::cout << black.sum_periodic(top, bottom, left, right) << '\n';
    }
}
```

入力:

```text
2 3
BWB
WBW
0 4 0 6
-1 2 -2 4
0 1000000000 0 1000000000
```

出力:

```text
12
8
500000000000000000
```

1 つ目は盤面 4 枚分の $3\times4=12$ 個、2 つ目は原点をまたぐ長方形です。3 つ目は $10^{18}$ マスの長方形で、答えが `int` に収まらないので `long long` が必要です。

## API 早見表

以下の `T` は和の型で、省略すると `long long` です（「構築と型」を参照）。

### 構築

| 構築 | 内容 |
| --- | --- |
| `PrefixSum2D<T>(h, w, cell)` | $H\times W$ の盤面を `cell(i, j)` から構築。戻り値は `T` に変換される。 |
| `PrefixSum2D<T>(rows)` | `std::vector<std::vector<U>>` から構築。全行の幅が等しいことが前提。`T` を省略すると `U`。 |
| `PrefixSum2D<T>(rows, map)` | 各マスを `map(rows[i][j])` として構築。`rows` は `std::vector<std::string>` でもよい。 |
| `PrefixSum2D<T>(grid)` / `PrefixSum2D<T>(grid, map)` | `Grid` や `LazyGrid` など、`height()`、`width()`、`grid(i, j)` を持つ型から構築。配列にコピーせず読む。 |
| `PrefixSum2D<T>::count(board, x)` | `board`（`rows` または `grid`）の各マスを、`x` に等しければ 1、そうでなければ 0 として構築。 |
| `PrefixSum2D<T>::read(h, w, in)` | `in`（省略時は `std::cin`）から `T` の値を行優先で $HW$ 個読んで構築。`in` が `std::cin` のときは [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に従う。 |

### 照会

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `sum(top, bottom, left, right)` / `sum(GridRect)` | 半開長方形 $[top,bottom)\times[left,right)$ の和。盤面内に収める。空なら `T{}`。 | $O(1)$ |
| `prefix(bottom, right)` | 左上からの $[0,bottom)\times[0,right)$ の和（$0\le bottom\le H$、$0\le right\le W$）。 | $O(1)$ |
| `total()` | 盤面全体の和。 | $O(1)$ |
| `row_sum(i)` / `column_sum(j)` | 第 `i` 行、第 `j` 列（盤面内）の和。 | $O(1)$ |
| `sum_clipped(top, bottom, left, right)` / `sum_clipped(GridRect)` | 長方形を盤面に切り詰めた和。盤面外は 0 とみなす。4 引数版の端点は `long long` の全域を使える。 | $O(1)$ |
| `sum_periodic(top, bottom, left, right)` | 盤面を敷き詰めた平面での和。端点は `long long` の全域を使える。 | $O(1)$ |
| `for_each_window(h, w, f)` | 高さ `h`、幅 `w` の窓の和を、`f(i, j, x)` に行優先で渡す。 | 窓の個数に比例 |
| `height()` / `width()` | 盤面の寸法 $H$、$W$。 | $O(1)$ |

## 構築と型

型 `T`（和の型）を省略すると（`PrefixSum2D<>` や、引数から `T` を推論できない構築では）`long long` です。ただし、`std::vector<std::vector<U>>` だけを渡す `PrefixSum2D sums(rows);` は従来どおり、要素型 `U` と推論されます。要素型 `U` で和が収まらないおそれがあるときは、`T` を明示して広げます。

```cpp
std::vector<std::vector<int>> a = { {1, 2}, {3, 4} };
PrefixSum2D narrow(a);           // PrefixSum2D<int>: 要素型。和も int で計算する
PrefixSum2D<long long> wide(a);  // 和を long long で計算する
```

文字列の行や [Grid](https://mkr33m.github.io/mkreem_library/String/Grid.hpp.html)・[LazyGrid](https://mkr33m.github.io/mkreem_library/String/LazyGrid.hpp.html) からは、配列にコピーせず直接読んで構築できます。変換関数 `map` で各マスの値を変えることもできます。

```cpp
#include "String/Grid.hpp"

std::vector<std::string> rows = {"012", "345"};
PrefixSum2D<long long> digits(rows, [](char c) { return c - '0'; });  // 各マスは数字の値。total() == 15

Grid<char> grid({"##.", "..#"});
auto marks = PrefixSum2D<long long>::count(grid, '#');                 // total() == 3、row_sum(0) == 2
```

読み取りの前提は次のとおりです。

- `cell` と `map` は、各マスにつき 1 回だけ、行優先（行の昇順、同じ行では列の昇順）で呼ばれます。
- `rows` 版は全行の幅が等しいことが前提で、`rows` が空なら $0\times0$ の盤面になります。`rows` の 1 引数版は `std::vector<std::vector<U>>` 用なので、`std::vector<std::string>` からは `map` 付きか `count` で作ります。
- `grid` 版は、`height()`、`width()` と、`const` から呼べる `grid(i, j)` を持つ型が対象です。
- `read` は `T` の `operator>>` で $HW$ 個の値を読みます。標準入力（既定の `std::cin`）なら、[Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に連動し、`INT(h, w);` の直後でも続けて読めます。入出力の既定は `cin` / `cout` で、`FastIO.hpp` → `#define INPUT_FASTIO` → `Input.hpp` を先頭で include したときだけ高速になります（直接の `cin` / `cout` と混在させられないのは高速時）。高速時は、整数などは `Input` 経由で直接読み、`double` など直接読めない型も、同じバッファから 1 語を取り出して `operator>>` で変換します。したがって、`FastIO` 本体が直接扱えない型だから `read` で使えない、ということはありません。通常版や、`std::cin` 以外のストリームを渡したときは、従来どおりそのストリームの `operator>>` で読みます。
- 寸法は非負の `int` に収めます。この条件と、`rows` 版の幅の一致、`read` の読み取り成功は `assert` で検出されますが、`NDEBUG` 下では検査されず、動作は保証されません。

## Imos2D と組み合わせる

`Imos2D` に長方形加算を記録した結果から長方形和を求めるには、`to_prefix<U>()` で二次元ベクトルを経由せずに `PrefixSum2D<U>` を作れます。`to_prefix<U>(map)` は各マスの値を `map` で変換してから累積します。各マスの値は `Imos2D` の要素型で復元し、累積和は `U`（省略すると `Imos2D` の要素型）で計算するので、度数は `int`、和は `long long` のようにできます。`map` は各マスにつき 1 回、行優先で呼ばれるため、変換しながら個数を数えることもできます（ABC434 D と同じ使い方）。従来どおり `PrefixSum2D<long long>(imos.build())` と作ることもできます。

```cpp
#include "DataStructure/Imos2D.hpp"

Imos2D<int> imos(3, 4);
imos.add(0, 2, 0, 3);   // 行 0..1、列 0..2 に +1
imos.add(1, 3, 2, 4);   // 行 1..2、列 2..3 に +1
// 各マスの度数  1 1 1 0
//               1 1 2 1
//               0 0 1 1
int zero = 0;
const auto once = imos.to_prefix<long long>([&](int cover) {
    if (cover == 0) ++zero;   // 度数 0 のマスを数える
    return cover == 1;        // ちょうど 1 回覆われたマスを 1 と数える
});
// zero == 3、once.total() == 8、once.sum(0, 2, 0, 3) == 5
```

## 周期和 `sum_periodic`

盤面を原点から上下左右に敷き詰めた平面を考え、マス $(i,j)$ の値を盤面の $(i\bmod H,j\bmod W)$ とします。負の座標も同様です。`sum_periodic(top, bottom, left, right)` は、この平面での半開長方形 $[top,bottom)\times[left,right)$ の和を返します。各辺を、盤面を丸ごと繰り返す部分と端の余り（盤面の境界をまたぐと 2 区間）に分け、盤面内の長方形和を高々 $3\times3$ 個求めて繰り返しの個数を掛けます。座標が大きくても $O(1)$ です。

- 4 つの座標は `long long` の全域を使えます（負も可）。`top <= bottom` と `left <= right` は必要です。
- 空の長方形（`top == bottom` または `left == right`）は、盤面の寸法によらず `T{}` です。
- 空でない長方形には $H\ge1$ かつ $W\ge1$ が必要です（`assert`）。
- 繰り返しの個数との積を取ります。`T` が 64 bit 以下の整数型なら、符号付きは積を `__int128` で計算して `T` に戻し、符号なしは $2^N$（$N$ は `T` のビット数）を法とします。それ以外の型には、`T` 同士の積と、`unsigned long long` から `T` への変換が必要です。
- 繰り返しの個数が `long long` を超えても、各部分の積と、足し合わせる途中の値が `T` に収まれば正しく求まります。たとえば $1\times1$ の盤面の値が $-1$ のとき、`sum_periodic(LLONG_MIN, 0, 0, 1)` は `LLONG_MIN` です。収まらないと結果は保証されません（符号付き整数の和のオーバーフローは未定義動作）。

## 固定窓 `for_each_window`

`for_each_window(h, w, f)` は、高さ `h`、幅 `w` の窓を盤面内のすべての位置に置き、窓の左上を行優先（行の昇順、同じ行では列の昇順）に動かして `f(i, j, x)` を呼びます。`(i, j)` は窓の左上、`x`（型 `T`）は $[i,i+h)\times[j,j+w)$ の和で、呼び出しは $(H-h+1)(W-w+1)$ 回です。`h` と `w` は正にします（`assert`）。`h > H` または `w > W` で窓が盤面に入らなければ、`f` は一度も呼ばれません。ABC005 D のように窓の大きさを全通り試すときは、大きさごとに呼びます。

```cpp
#include <algorithm>

#include "DataStructure/PrefixSum2D.hpp"

// 1 2 3
// 4 5 6
// 7 8 9
const PrefixSum2D<long long> sums(3, 3, [](int i, int j) { return 3 * i + j + 1; });
long long best = 0;
sums.for_each_window(2, 2, [&](int i, int j, long long x) {
    // (i, j, x) は (0, 0, 12)、(0, 1, 16)、(1, 0, 24)、(1, 1, 28) の順
    best = std::max(best, x);
});
// best == 28
sums.for_each_window(4, 1, [](int, int, long long) {
    // 高さ 4 は H = 3 を超えるので、一度も呼ばれない
});
```

## 注意点

- 構築時にだけ値を読みます。構築後に元の配列や `Grid` を変更しても反映されず、それらへの参照も保持しません。更新が必要なら作り直します。
- 長方形は盤面内に収めます。範囲外や `top > bottom` は `assert` で検出されますが、`NDEBUG` 下では検査されず、動作は保証されません。盤面外を許すのは `sum_clipped` と `sum_periodic` だけで、この 2 つも `top <= bottom`、`left <= right` が前提です。空長方形（`top == bottom` または `left == right`）の和は `T{}` ですが、`sum` では座標を盤面内に収めます。
- `T{}` を加法の単位元として使い、加算と減算ができる型を指定します（`sum_periodic` は積も使います）。構築中の各行の左からの部分和と左上からの累積和（`prefix` の値）、`row_sum` / `column_sum` の答え、`sum_periodic` の積と足し合わせる途中の値は、`T` で計算するので `T` に収めます。符号付き整数で収まらないと結果は保証されません（加減算のオーバーフローは未定義動作）。符号なし整数は $2^N$ を法とした値になります。
- `sum`、`sum_clipped`、`for_each_window` は `(prefix(bottom, right) - prefix(top, right)) - (prefix(bottom, left) - prefix(top, left))` を求めます。`T` が `int` や `long long` などの標準の符号付き整数型なら、4 つの `prefix` の値を対応する符号なし型に変換して計算し、最後に `T` に戻します（符号なしから符号付きへの変換は C++17 では処理系定義ですが、GCC・Clang は $2^N$ を法とした値にします）。累積和と最終的な和が `T` に収まっていれば、途中の差が `T` に収まらなくても（`int` で上下の差が `INT_MAX + 1` になる場合など）正しい和が得られます。最終的な和が `T` に収まらないときの結果は保証されません。それ以外の型では、この式を `T` で計算します。
- 元の要素型が `int` でも和が大きくなりうるなら、`T` に `long long` を指定します（`rows` 版は `PrefixSum2D<long long>(rows)` と書けます）。
- $H=0$ または $W=0$ の盤面も作れます。このとき `total()` と `sum_clipped` は `T{}` を返し、`for_each_window` は `f` を呼びません。

## 計算量

構築は時間・空間 $O((H+1)(W+1))$ です（`cell`・`map` は $HW$ 回呼ばれ、それぞれ $O(1)$ とします。`read` は入力の読み取りを含みます）。照会は上の表のとおりで、`for_each_window` は窓の個数 $(H-h+1)(W-w+1)$ に比例します（窓が入らなければ $O(1)$。`f` の時間は含みません）。
