---
title: WaveletMatrixSum
documentation_of: //DataStructure/WaveletMatrixSum.hpp
---

## 概要

配列の区間 $[l, r)$ で、キーが条件を満たす要素の重みの和を求めます。キー列は構築後に変えられず、重みだけを `Dynamic = true` で一点更新できます。

- `WaveletMatrixSum<T, S, Dynamic>`: キー $a_i$ と重み $w_i$ の列について、キーが `x` 未満（以下）の要素の個数と重みの和、キーが `lo` 以上 `hi` 未満の要素の重みの和、キーの小さい（大きい）方から $k$ 個の重みの和を求めます。キーだけで構築すると重みがキー自身になり、$\sum\lvert a_i-x\rvert$（`abs_sum`）と、区間の値を 1 つにそろえるときの $\lvert a_i-c\rvert$ の和の最小値（`median_cost`）も求められます。
- `RectangleSum<T, S, Dynamic>`: 重み付きの点 $(x, y)$ の集合について、長方形 $[x_l, x_r)\times[y_l, y_r)$ に入る点の個数と重みの和を求めます。

`#include "DataStructure/WaveletMatrixSum.hpp"` で両方使えます（内部で使う `WaveletMatrix.hpp` も読み込まれます）。C++17 以上で、GCC / Clang を想定しています。添字と順位は 0 始まり、区間は半開区間です。

### 使い分け

| やりたいこと | 使うもの |
| --- | --- |
| 区間のキーの個数、$k$ 番目の値、頻度だけでよい | [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html)。重みの表がない分、軽い |
| キーの条件つきの区間の重みの和（重みは変えない） | `WaveletMatrixSum<T, S>` |
| 同上で、重みを一点更新する | `WaveletMatrixSum<T, S, true>` |
| 平面上の点の、長方形に入る個数と重みの和（重みは変えない） | `RectangleSum<T, S>` |
| 同上で、重みを一点更新する | `RectangleSum<T, S, true>` |
| 値の変更や要素の挿入・削除をしながら、個数と順位を求める | [DynamicWaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicWaveletMatrix.hpp.html)。重みの和は持たない |

`Dynamic` が表すのは重みの更新だけです。キーや点の追加・削除・変更はできません。重みを更新しないなら、既定の `Dynamic = false` を使います。各段の表が累積和なので、区間の和を $O(1)$ で取れます。`Dynamic = true` は Fenwick 木なので、クエリが $\log n$ 倍ほど遅くなります。使う領域は同じです。

## 使用例

`std::cout` の行末のコメントが出力で、全角の括弧の中は補足です。

### 区間とキーの条件（静的）

`l`、`r` は添字の区間、`x`、`lo`、`hi` はキーの値です。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/WaveletMatrixSum.hpp"

int main() {
    std::vector<int> key = {3, 1, 4, 1, 5, 9};
    std::vector<long long> weight = {10, 20, 30, 40, 50, 60};
    WaveletMatrixSum<int> wm(key, weight);  // S は既定の long long

    // 区間 [1, 5) は添字 1〜4。キーは 1, 4, 1, 5、重みは 20, 30, 40, 50
    std::cout << wm.sum(1, 5) << '\n';  // 140

    // キーが 4 以下の要素は添字 1, 2, 3
    auto [cnt, total] = wm.count_sum_le(1, 5, 4);
    std::cout << cnt << ' ' << total << '\n';  // 3 90

    std::cout << wm.sum_lt(1, 5, 4) << '\n';        // 60（キーが 4 未満。添字 1, 3）
    std::cout << wm.range_sum(1, 5, 4, 6) << '\n';  // 80（キーが 4 以上 6 未満。添字 2, 4）

    // キー 1 の要素は添字 1 と 3。同じキーは添字の小さい方を先に数える
    std::cout << wm.sum_smallest(1, 5, 1) << '\n';  // 20（添字 1）
    std::cout << wm.sum_largest(1, 5, 3) << '\n';   // 100（添字 4, 2, 1 の 50 + 30 + 20）
    std::cout << wm.sum_kth(1, 5, 1, 3) << '\n';    // 70（小さい方から 1, 2 番目は添字 3, 2 の 40 + 30）

    // キーだけで構築すると、重みはキー自身
    WaveletMatrixSum<int> arr(key);
    std::cout << arr.sum_smallest(1, 5, 2) << '\n';  // 2（1 + 1）
    std::cout << arr.abs_sum(1, 5, 5) << '\n';       // 9（4 + 1 + 4 + 0）
    std::cout << arr.median_cost(1, 5) << '\n';      // 7（1, 4, 1, 5 を 1 にそろえて 0 + 3 + 0 + 4）
    std::cout << arr.median_cost(0, 3) << '\n';      // 3（3, 1, 4 を 3 にそろえて 0 + 2 + 1）
}
```

### 重みの更新（`Dynamic = true`）

`add`、`set` の `i` は配列の添字です。キーは変わりません。

```cpp
#include <iostream>
#include <stdexcept>
#include <vector>
#include "DataStructure/WaveletMatrixSum.hpp"

int main() {
    std::vector<int> key = {3, 1, 4, 1, 5, 9};
    std::vector<long long> weight = {10, 20, 30, 40, 50, 60};
    WaveletMatrixSum<int, long long, true> wm(key, weight);

    std::cout << wm.sum_le(0, 6, 4) << '\n';  // 100（キーが 4 以下の添字 0〜3 で 10 + 20 + 30 + 40）
    wm.add(2, 5);                             // 添字 2 の重みが 30 から 35 になる
    wm.set(3, -7);                            // 添字 3 の重みが 40 から -7 になる
    std::cout << wm.sum_le(0, 6, 4) << '\n';        // 58（10 + 20 + 35 - 7）
    std::cout << wm.sum_smallest(0, 6, 3) << '\n';  // 23（小さい方 3 個は添字 1, 3, 0 の 20 - 7 + 10）
    std::cout << wm.matrix().access(2) << '\n';     // 4（キーは変わらない）

    WaveletMatrixSum<int, long long, true> arr(key);  // キーだけで構築
    std::cout << arr.abs_sum(0, 6, 4) << '\n';        // 13（1 + 3 + 0 + 3 + 1 + 5）
    arr.add(0, 1);                                    // 重みがキーと一致しなくなる
    try {
        (void)arr.abs_sum(0, 6, 4);
    } catch (const std::logic_error&) {
        std::cout << "logic_error\n";                 // logic_error
    }
}
```

### 平面上の点（`RectangleSum`）

引数は `(xl, yl, xr, yr)` の順で、$x_l\le x<x_r$ かつ $y_l\le y<y_r$ の点を数えます。`add`、`set` の `i` は座標ではなく、`points` の添字（点の番号）です。

```cpp
#include <iostream>
#include <tuple>
#include <vector>
#include "DataStructure/WaveletMatrixSum.hpp"

int main() {
    // (x, y, 重み)。点の番号は並びの順に 0, 1, 2, 3
    using Point = std::tuple<int, int, long long>;
    std::vector<Point> points = { {1, 1, 5}, {2, 3, 7}, {2, 3, 11}, {4, 2, 13} };
    RectangleSum<int, long long, true> rs(points);  // 重みを更新するので Dynamic = true

    // x が [1, 3)、y が [1, 4) の長方形に、点 0, 1, 2 が入る
    std::cout << rs.count(1, 1, 3, 4) << ' ' << rs.sum(1, 1, 3, 4) << '\n';  // 3 23（5 + 7 + 11）
    // x が [1, 2) なら点 0 だけ（右端の 2 は含まない）
    std::cout << rs.count(1, 1, 2, 4) << ' ' << rs.sum(1, 1, 2, 4) << '\n';  // 1 5

    rs.add(1, 100);  // 点 1 の重みが 107 になる
    rs.set(2, 0);    // 点 2 の重みが 0 になる（点は残る）
    // 点 1 と 2 は同じ座標 (2, 3)。重み 0 の点も個数に数える
    std::cout << rs.count(2, 3, 3, 4) << ' ' << rs.sum(2, 3, 3, 4) << '\n';  // 2 107
    std::cout << rs.sum(0, 0, 10, 10) << '\n';  // 125（5 + 107 + 0 + 13）
}
```

## 操作一覧

$n$ は要素数（`size()`）です。`l`、`r` は添字の区間 $[l, r)$（$0\le l\le r\le n$）、`x`、`lo`、`hi` はキーの値（`const T&`）です。和は `S`、個数は `int` で返します。

### `WaveletMatrixSum<T, S, Dynamic>`

| 操作 | 内容 |
| --- | --- |
| `WaveletMatrixSum<T, S, Dynamic> wm(keys)`、`wm.build(keys)` | `std::vector<T>` のキー列だけで構築する。重みはキー自身（$w_i=a_i$）で、`abs_sum`、`median_cost` が使える |
| `wm(keys, weights)`、`wm.build(keys, weights)` | 同じ長さの重み列を付けて構築する。`weights` は `std::vector<S>`、または `S` に変換できる要素の `std::vector` |
| `size()`、`empty()` | 要素数、空か。引数なしで作った直後は空 |
| `matrix()` | 内部の `CompressedWaveletMatrix<T>` への const 参照。キーの `access(i)`、個数の `count_lt`、$k$ 番目の `kth_smallest`、`median` などを重みの表なしで求められる |
| `sum(l, r)` | $\sum_{i=l}^{r-1}w_i$ |
| `count_sum_lt(l, r, x)`、`count_sum_le(l, r, x)` | $a_i<x$（$a_i\le x$）の要素の `{個数, 重みの和}`。`std::pair<int, S>` |
| `sum_lt(l, r, x)`、`sum_le(l, r, x)` | 上の重みの和だけ |
| `range_sum(l, r, lo, hi)` | `lo` 以上 `hi` 未満のキーの重みの和。`lo >= hi` なら 0 |
| `sum_smallest(l, r, k)`、`sum_largest(l, r, k)` | キーの小さい方、大きい方から $k$ 個の重みの和。$0\le k\le r-l$ |
| `sum_kth(l, r, a, b)` | キーの小さい方から数えた順位（0 始まり）が $a$ 以上 $b$ 未満の要素の重みの和。$0\le a\le b\le r-l$ |
| `abs_sum(l, r, x)` | $\sum_{i=l}^{r-1}\lvert a_i-x\rvert$ |
| `median_cost(l, r)` | $\min_c\sum_{i=l}^{r-1}\lvert a_i-c\rvert$。区間が空か 1 要素なら 0 |
| `add(i, delta)`、`set(i, weight)` | $w_i$ に `delta` を足す、$w_i$ を `weight` にする。$0\le i<n$。`Dynamic = true` のみ |

### `RectangleSum<T, S, Dynamic>`

| 操作 | 内容 |
| --- | --- |
| `RectangleSum<T, S, Dynamic> rs(points)`、`rs.build(points)` | `std::vector<std::tuple<T, T, S>>` の `(x, y, 重み)` から構築する |
| `size()`、`empty()` | 点の個数、空か。引数なしで作った直後は空 |
| `count(xl, yl, xr, yr)` | $x_l\le x<x_r$ かつ $y_l\le y<y_r$ の点の個数。`xl >= xr` か `yl >= yr` なら 0 |
| `sum(xl, yl, xr, yr)` | その点の重みの和。空の長方形なら 0 |
| `add(i, delta)`、`set(i, weight)` | 点 `i` の重みに `delta` を足す、`weight` にする。`i` は `points` の添字。$0\le i<n$。`Dynamic = true` のみ |

## 計算量

$\sigma$ を異なるキー（`RectangleSum` では異なる $y$）の個数、$h=\lceil\log_2\sigma\rceil$ を段数（`matrix().levels()`。$\sigma=1$ なら 0）とします。$h\le\lceil\log_2 n\rceil$ です。キー同士の比較は $O(1)$ とします。

| 操作 | `Dynamic = false` | `Dynamic = true` |
| --- | --- | --- |
| 構築 | $O(n\log n)$ | $O(n\log n)$ |
| `sum` | $O(1)$ | $O(\log(n+1))$ |
| `count_sum_lt`、`count_sum_le`、`sum_lt`、`sum_le`、`range_sum`、`sum_smallest`、`sum_largest`、`sum_kth`、`abs_sum`、`median_cost` | $O(h+1)$ | $O((h+1)\log(n+1))$ |
| `add`、`set` | なし | $O((h+1)\log(n+1))$ |
| `RectangleSum` の `count` | $O(\log(n+1))$ | $O(\log(n+1))$ |
| `RectangleSum` の `sum` | $O(\log(n+1))$ | $O((h+1)\log(n+1))$ |

領域は $(h+1)(n+1)$ 個の和の値が中心です。$n=2\times10^5$ でキーがすべて異なる（$h=18$）とき、`long long` で約 30 MB です。

## 注意点

### 共通

- **前提条件**: 範囲は操作一覧のとおりです。`weights` は `keys` と同じ長さにします。違反は `assert` で検査します（`NDEBUG` を定義すると検査されません）。1 始まりの閉区間 $[L, R]$ は、`l = L - 1`、`r = R` で渡します。
- **キーの条件**: `x`、`lo`、`hi` は配列にない値でも、`T` の最小値や最大値でもかまいません。`T` は `<` で比較できる型で、値の範囲は問いません（`std::string` も可）。
- **同じキー**: キーが同じ要素は、添字の小さい方を先に数えます（安定）。`sum_smallest` と `sum_kth` はキーの昇順、`sum_largest` はキーの降順に数えますが、どれも同じキーの中は添字の昇順です。同じキーで重みが違うとき、途中の $k$ 個で切ると和が変わります。
- **個数と重み**: `count_sum_*` の個数と `RectangleSum` の `count` は重みと無関係で、重みが 0 の要素や点も数えます。
- **和の型 `S`**: 返り値の型で、既定は `long long` です。整数型（`__int128` も可）で使ってください。`S` が符号付き整数のときは、内部では同じ幅の符号なし整数で足し引きします。途中の和や更新の差分が `S` の範囲を超えても、答えが `S` に収まれば正しい値です。答えが収まらなければ、正しい値は得られません。`S = int` なら和を `int` で数えます。`long long` のキーをそのまま重みにして和が $9\times10^{18}$ を超えうるときは、`WaveletMatrixSum<long long, __int128>` にします（`std::cout` で出力するには [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) が使えます）。
- **型の決まり方**: `WaveletMatrixSum wm(keys)` は `S = long long` です。`WaveletMatrixSum wm(keys, weights)` は `S` が `weights` の要素型になるので、`std::vector<int>` を渡すと和を `int` で数えます。`S` を `long long` にしたいときは、`WaveletMatrixSum<int> wm(keys, weights)` のように `T` を書きます（`weights` の要素型が `S` と違っても、`S` に変換できれば受け取ります）。`Dynamic` は推論されないので、`WaveletMatrixSum<int, long long, true>` のように 3 つとも書きます。`RectangleSum rs(points)` は `std::vector<std::tuple<T, T, S>>` から `T`、`S` を決め、`Dynamic` は偽です。`RectangleSum` の `points` は、重みの型が `S` と同じものに限ります。
- **`Dynamic = false` の `add`、`set`**: コンパイルエラー（`static_assert`）です。

### `WaveletMatrixSum`

- **`abs_sum`、`median_cost`**: 重みがキー自身であることが前提です。キーだけで構築し（`WaveletMatrixSum wm(keys)`、`wm.build(keys)`）、その後に `add`、`set` を呼んでいない間だけ使えます。重みを渡して構築した場合（キーと同じ値でも）と、`add`、`set` を 1 回でも呼んだあと（重みが変わらない更新でも）は、`std::logic_error` を投げます。`build(keys)` で作り直すと再び使えます。キーだけの構築は、`T` が整数など `S` に変換できる型のときに使えます。
- **キー固定**: キー列は構築後に変えられません。値の変更や要素の挿入・削除が要るときは [DynamicWaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicWaveletMatrix.hpp.html) を使います。こちらは個数と順位だけで、重みの和は持ちません。
- **個数だけなら `matrix()`**: 個数、$k$ 番目の値、前後の値は `matrix()` で求めます。重みの表を使わないので、`Dynamic = true` でも $O(h+1)$ です。

### `RectangleSum`

- **点の番号と座標**: `add`、`set` の `i` は、`build` に渡した `points` の添字（入力順の点番号）です。内部では $x$ の昇順に並べますが、更新の指定は入力順のままです。同じ座標の点が複数あっても別々の点で、`count` はそれぞれ数えます。
- **点の追加・削除**: 点の座標は変えられず、点も増やせません。クエリを先読みできるなら、追加する点を重み 0 で先に登録しておき、追加の時点で `add` します。削除は `set(i, 0)` ですが、点は残るので `count` には数えられます。
- **型と例外**: $x$ と $y$ は同じ `T` です。点の数が `INT_MAX` を超えると、`build` が `std::length_error` を投げます。

## アルゴリズム

キーを昇順・重複なしに圧縮した番号 $0,\ldots,\sigma-1$ を、上位ビットから $h$ 段で安定に分割するウェーブレット行列（`CompressedWaveletMatrix`）が土台です。各段の並びに合わせて重みを並べた表を、段 $0,\ldots,h$ の $h+1$ 本持ちます。段 $0$ は元の並びで、段 $h$ では同じキーの要素が元の添字順に連続します。段をまたぐ位置の計算（rank）は、`CompressedWaveletMatrix` が 64 bit ごとに 0 側・1 側の移動先を持つので $O(1)$ です。

- **和の取得**: `Dynamic = false` は各段の表を累積和にして、区間の和を $O(1)$ で得ます。`Dynamic = true` は Fenwick 木にして、区間の和を $O(\log n)$ で得ます。重みの更新では、更新する要素の各段での位置を rank でたどり、その段の Fenwick 木に加算します。キーは変わらないので、各段の並びは更新で変わりません。
- **上限つきの和**（`count_sum_lt`、`sum_le`、`range_sum` など）: 圧縮した番号が上限未満の要素を集めます。上位から降りながら、上限のその桁が 1 の段で、0 側に分かれた要素（上限未満が確定）の和を、次の段の表から足します。`range_sum` は、上限 `hi` の結果から下限 `lo` の結果を引きます。
- **$k$ 個の和**（`sum_smallest` など）: 各段で 0 側の個数が $k$ より多ければ 0 側へ降ります。そうでなければ 0 側全体の和を足して $k$ を減らし、1 側へ降ります。最後は同じキーの要素が並んでいるので、その先頭から残りの個数だけ足します。`sum_largest` は各段で 0 側と 1 側の順を入れ替えるだけで、最後は同じく先頭から足すため、降順でも同じキーは添字の小さい方が先になります。`sum_kth` は 2 回の差です。
- **`abs_sum`**: 区間の長さを $m$、キーが `x` 未満の要素の個数を $c$、その和を $B$、区間全体の和を $A$ として、$(xc-B)+(A-B-x(m-c))$ を求めます。
- **`median_cost`**: 小さい方から $\lfloor m/2\rfloor$ 個の和を $H$ として $A-2H$ です。$m$ が奇数なら、さらに中央の要素の値を 1 回引きます。
- **`RectangleSum`**: 点を $x$ の昇順に並べ、$y$ をキー、重みをそのまま重みとする `WaveletMatrixSum` を作ります。$x$ の範囲は、昇順の $x$ への二分探索で添字の区間にします。更新は、点の番号から $x$ の昇順での位置に直して、`WaveletMatrixSum` の `add`、`set` に渡します。

## Verify

- [ABC281 E](https://atcoder.jp/contests/abc281/tasks/abc281_e): 長さ $m$ の窓ごとに、小さい方から $k$ 個の和 `sum_smallest`（`tests/verify/wavelet_matrix/abc281_e.test.cpp`）
- [ABC339 G](https://atcoder.jp/contests/abc339/tasks/abc339_g): 強制オンラインの `sum_le`（`tests/verify/wavelet_matrix/abc339_g.test.cpp`）
- [Library Checker Static Range Sum with Upper Bound](https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound): `count_sum_le` で個数と和を同時に出力（`tests/verify/wavelet_matrix/static_range_sum_with_upper_bound.test.cpp`）
- [Library Checker Rectangle Sum](https://judge.yosupo.jp/problem/rectangle_sum): `RectangleSum<int>` の `sum`（`tests/verify/wavelet_matrix/rectangle_sum.test.cpp`）
- [Library Checker Point Add Rectangle Sum](https://judge.yosupo.jp/problem/point_add_rectangle_sum): 追加される点も重み 0 で先に登録し、`RectangleSum<int, long long, true>` の `add` と `sum` を使う（`tests/verify/wavelet_matrix/point_add_rectangle_sum.test.cpp`）

回帰テストの `tests/wavelet_matrix_sum.cpp` は、`Dynamic` が偽・真の `WaveletMatrixSum` と `RectangleSum` を、乱数で作った入力に対する愚直な計算と比べます。空、同じキー、`INT_MIN`・`INT_MAX`、`LLONG_MIN`・`LLONG_MAX`、`__int128`、`std::string` のキー、`abs_sum` と `median_cost` の例外も確認します。
