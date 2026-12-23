---
title: WaveletMatrixSum
documentation_of: //DataStructure/WaveletMatrixSum.hpp
---

## 概要

配列の区間 $[l, r)$ で、キーが条件を満たす要素の重みの和を求めます。キー列は構築後に変えられず、重みだけを `Dynamic = true` で一点更新できます。

- `WaveletMatrixSum<T, S, Dynamic>`: キー $a_i$ と重み $w_i$ の列について、キーが `x` 未満（以下）の要素の個数と重みの和、キーが `lo` 以上 `hi` 未満の要素の重みの和、キーの小さい（大きい）方から $k$ 個の重みの和を求めます。キーだけで構築すると重みがキー自身になり、$\sum\lvert a_i-x\rvert$（`abs_sum`）と、区間の値を 1 つにそろえるときの $\lvert a_i-c\rvert$ の和の最小値（`median_cost`）も求められます。
- `RectangleSum<T, S, Dynamic>`: 重み付きの点 $(x, y)$ の集合について、長方形 $[x_l, x_r)\times[y_l, y_r)$ に入る点の個数と重みの和を求めます。

問い合わせが多く、重みの更新と混ざらないときは、まとめて処理する `WaveletMatrixSum::count_sum_le_batch`（個数と重みの和）と `RectangleSum::sum_batch`（長方形の重みの和）が使えます。答えは入力と同じ順に返り、1 件ずつ呼んだときと同じ値です。

`#include "DataStructure/WaveletMatrixSum.hpp"` で両方使えます（内部で使う `WaveletMatrix.hpp` も読み込まれます）。C++17 以上で、GCC / Clang を想定しています。添字と順位は 0 始まり、区間は半開区間です。

### 使い分け

| やりたいこと | 使うもの |
| --- | --- |
| 区間のキーの個数、$k$ 番目の値、頻度だけでよい | [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html)。重みの表がない分、軽い |
| キーの条件つきの区間の重みの和（重みは変えない） | `WaveletMatrixSum<T, S>` |
| 同上で、重みを一点更新する | `WaveletMatrixSum<T, S, true>` |
| 平面上の点の、長方形に入る個数と重みの和（重みは変えない） | `RectangleSum<T, S>` |
| 同上で、重みを一点更新する | `RectangleSum<T, S, true>` |
| 先読みできる問い合わせの「個数と重みの和」、長方形の重みの和を、まとめて求める | `count_sum_le_batch`、`RectangleSum::sum_batch`。更新と問い合わせが交互に来る、強制オンラインのときは 1 件ずつ呼ぶ |
| 値の変更や要素の挿入・削除をしながら、個数と順位を求める | [DynamicWaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicWaveletMatrix.hpp.html)。重みの和は持たない |

`Dynamic` が表すのは重みの更新だけです。キーや点の追加・削除・変更はできません。重みを更新しないなら、既定の `Dynamic = false` を使います。各段の表が累積和なので、区間の和を $O(1)$ で取れます。`Dynamic = true` は Fenwick 木なので、クエリが $\log n$ 倍ほど遅くなります。使う領域は同じです。一括の問い合わせはどちらの `Dynamic` でも使え、呼んだ時点の重みで答えます。

## 使用例

`std::cout` の行末のコメントが出力です（ループの後ろに並べたコメントは、出力を 1 行ずつ示します）。全角の括弧の中は補足です。

### 区間とキーの条件（静的）

`l`、`r` は添字の区間、`x`、`lo`、`hi` はキーの値です。

```cpp
#include <iostream>
#include <tuple>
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

    // 問い合わせ (l, r, x) をまとめて処理する。count_sum_le(l, r, x) と同じ値が入力の順に返る
    std::vector<std::tuple<int, int, int>> queries = { {1, 5, 4}, {0, 6, 0}, {2, 2, 9}, {0, 6, 9} };
    for (auto [c, s] : wm.count_sum_le_batch(queries)) std::cout << c << ' ' << s << '\n';
    // 3 90（1 件目）
    // 0 0（2 件目。キーが 0 以下の要素はない）
    // 0 0（3 件目。区間が空）
    // 6 210（4 件目。全要素）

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
#include <tuple>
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

    // 一括の問い合わせも、呼んだ時点の重みで答える
    std::vector<std::tuple<int, int, int>> queries = { {0, 6, 4}, {1, 4, 1} };
    for (auto [c, s] : wm.count_sum_le_batch(queries)) std::cout << c << ' ' << s << '\n';
    // 4 58（1 件目）
    // 2 13（2 件目。キーが 1 以下の添字 1, 3 の 20 - 7）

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

引数は `(xl, yl, xr, yr)` の順で、$x_l\le x<x_r$ かつ $y_l\le y<y_r$ の点を数えます（右端と上端は含みません）。`add`、`set` の `i` は座標ではなく、`points` の添字（点の番号）です。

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

    // (xl, yl, xr, yr) をまとめて処理する。sum と同じ値が入力の順に返る
    std::vector<std::tuple<int, int, int, int>> queries = { {1, 1, 3, 4}, {2, 3, 3, 4}, {3, 0, 3, 10}, {0, 0, 10, 10} };
    for (auto s : rs.sum_batch(queries)) std::cout << s << ' ';
    std::cout << '\n';  // 112 107 0 125（3 件目は xl = xr で空。更新後の重みで答える）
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
| `matrix()` | 内部の `CompressedWaveletMatrix<T>` への const 参照。キーの `access(i)`、個数の `count_lt`、`count`、$k$ 番目の `kth_smallest`、`median` などを重みの表なしで求められる。`memory_usage()` の値に重みの表は含まれない |
| `sum(l, r)` | $\sum_{i=l}^{r-1}w_i$ |
| `count_sum_lt(l, r, x)`、`count_sum_le(l, r, x)` | $a_i<x$（$a_i\le x$）の要素の `{個数, 重みの和}`。`std::pair<int, S>` |
| `count_sum_le_batch(queries)` | `std::vector<std::tuple<int, int, T>>` の各 `(l, r, x)` に `count_sum_le(l, r, x)` と同じ答えを、入力の順に `std::vector<std::pair<int, S>>` で返す。`queries` が空なら空の vector。区間が空、または `x` が最小のキー未満なら `{0, 0}`。更新はしない |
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
| `sum_batch(queries)` | `std::vector<std::tuple<T, T, T, T>>` の各 `(xl, yl, xr, yr)` に `sum(xl, yl, xr, yr)` と同じ答えを、入力の順に `std::vector<S>` で返す。右端 `xr` と上端 `yr` は含まない。`xl >= xr`、`yl >= yr`、または $x$ の範囲に点がない問い合わせは 0。`queries` が空なら空の vector。更新はしない |
| `add(i, delta)`、`set(i, weight)` | 点 `i` の重みに `delta` を足す、`weight` にする。`i` は `points` の添字。$0\le i<n$。`Dynamic = true` のみ |

## 計算量

$\sigma$ を異なるキー（`RectangleSum` では異なる $y$）の個数、$h=\lceil\log_2\sigma\rceil$ を段数（`matrix().levels()`。$\sigma\le1$ なら 0）とします。空の列は $\sigma=0$、$h=0$ として扱います（$\log 0$ を避けるため）。$h\le\lceil\log_2 n\rceil$ です。キー同士の比較は $O(1)$ とします。

| 操作 | `Dynamic = false` | `Dynamic = true` |
| --- | --- | --- |
| 構築（重みの表） | $O(n(h+1))$ | $O(n(h+1))$ |
| `sum` | $O(1)$ | $O(\log(n+1))$ |
| `count_sum_lt`、`count_sum_le`、`sum_lt`、`sum_le`、`range_sum`、`sum_smallest`、`sum_largest`、`sum_kth`、`abs_sum`、`median_cost` | $O(h+1)$ | $O((h+1)\log(n+1))$ |
| `add`、`set` | なし | $O((h+1)\log(n+1))$ |
| `count_sum_le_batch`（$q$ 件） | $O(q(h+1))$ | $O(q(h+1)\log(n+1))$ |
| `RectangleSum` の `count` | $O(\log(n+1))$ | $O(\log(n+1))$ |
| `RectangleSum` の `sum` | $O(\log(n+1))$ | $O((h+1)\log(n+1))$ |
| `RectangleSum` の `sum_batch`（$q$ 件） | $O(q\log(n+1))$ | $O(q(h+1)\log(n+1))$ |

構築にはこの表のほかに、キー（`RectangleSum` では $y$ と $x$）の圧縮のための整列が別にかかります。比較で整列する型では $O(n\log(n+1))$ ですが、整数型で要素が多いときは基数ソートを使うので、常に整列が支配的とは限りません。

一括版の計算量は、1 件ずつ呼んだ場合の合計と同じです。返り値のほかに使う作業領域は、$q$ によらず一定です。

領域は和の値が中心で、段 $0$ から $h$ の $h+1$ 本の表を持ちます。段 $0$ と段 $h$ は $n+1$ 個、段 $1,\ldots,h-1$ は前の段で 0 側に進んだ要素の個数 $+1$ 個です。全段が $n+1$ 個のときが上限で、$(h+1)(n+1)$ 個です。$n=2\times10^5$ でキーがすべて異なる（$h=18$）とき、上限は `long long` で約 30 MB で、実際は約 17 MB です。`Dynamic` の真偽で表の大きさは変わりません。構築中は、重みの作業用配列として $n$ 個ずつ 2 本が一時的に必要です。`matrix().memory_usage()` は内部のウェーブレット行列の分だけで、重みの表は含みません。`RectangleSum` はほかに、$x$ の昇順の配列（$n$ 個）と $x$ の補助表（下記）と、`Dynamic = true` のときは点の番号から並びの位置への対応（$n$ 個の `int`）を持ちます。

## 注意点

### 共通

- **前提条件**: 範囲は操作一覧のとおりです。`weights` は `keys` と同じ長さにします。違反は `assert` で検査します（`NDEBUG` を定義すると検査されません）。1 始まりの閉区間 $[L, R]$ は、`l = L - 1`、`r = R` で渡します。
- **キーの条件**: `x`、`lo`、`hi` は配列にない値でも、`T` の最小値や最大値でもかまいません。`T` は `<` で比較できる型で、値の範囲は問いません（`std::string` も可）。
- **同じキー**: キーが同じ要素は、添字の小さい方を先に数えます（安定）。`sum_smallest` と `sum_kth` はキーの昇順、`sum_largest` はキーの降順に数えますが、どれも同じキーの中は添字の昇順です。同じキーで重みが違うとき、途中の $k$ 個で切ると和が変わります。
- **個数と重み**: `count_sum_*` の個数と `RectangleSum` の `count` は重みと無関係で、重みが 0 の要素や点も数えます。
- **一括の問い合わせ**: `count_sum_le_batch` と `RectangleSum::sum_batch` の $i$ 番目の答えは `queries[i]` のものです。`count_sum_le_batch` の各 `(l, r)` は $0\le l\le r\le n$ を満たします（違反は `assert` で検査）。`sum_batch` の座標は `sum` と同じで、配列にない値や `xl >= xr` のような逆順でもかまいません（その問い合わせは 0）。重みは呼んだ時点のものを使うので、`Dynamic = true` で更新したあとに呼べば更新が反映されます。1 回の呼び出しの途中に `add`、`set` を挟むことはできないので、更新と問い合わせが交互に来るときは、1 件ずつ `count_sum_le`、`sum` を呼びます。どちらも const メンバ関数で、`queries` も変更しません。
- **和の型 `S`**: 返り値の型で、既定は `long long` です。整数型（`__int128` も可）で使ってください。`S` が符号付き整数のときは、内部では同じ幅の符号なし整数で足し引きします。途中の和や更新の差分が `S` の範囲を超えても、答えが `S` に収まれば正しい値です（一括版も同じです）。答えが収まらなければ、正しい値は得られません。`S = int` なら和を `int` で数えます。`long long` のキーをそのまま重みにして和が $9\times10^{18}$ を超えうるときは、`WaveletMatrixSum<long long, __int128>` にします（`std::cout` で出力するには [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) が使えます）。
- **型の決まり方**: `WaveletMatrixSum wm(keys)` は `S = long long` です。`WaveletMatrixSum wm(keys, weights)` は `S` が `weights` の要素型になるので、`std::vector<int>` を渡すと和を `int` で数えます。`S` を `long long` にしたいときは、`WaveletMatrixSum<int> wm(keys, weights)` のように `T` を書きます（`weights` の要素型が `S` と違っても、`S` に変換できれば受け取ります）。`Dynamic` は推論されないので、`WaveletMatrixSum<int, long long, true>` のように 3 つとも書きます。`RectangleSum rs(points)` は `std::vector<std::tuple<T, T, S>>` から `T`、`S` を決め、`Dynamic` は偽です。`RectangleSum` の `points` は、重みの型が `S` と同じものに限ります。
- **`Dynamic = false` の `add`、`set`**: コンパイルエラー（`static_assert`）です。

### `WaveletMatrixSum`

- **`abs_sum`、`median_cost`**: 重みがキー自身であることが前提です。キーだけで構築し（`WaveletMatrixSum wm(keys)`、`wm.build(keys)`）、その後に `add`、`set` を呼んでいない間だけ使えます。重みを渡して構築した場合（キーと同じ値でも）と、`add`、`set` を 1 回でも呼んだあと（重みが変わらない更新でも）は、`std::logic_error` を投げます。`build(keys)` で作り直すと再び使えます。キーだけの構築は、`T` が整数など `S` に変換できる型のときに使えます。
- **キー固定**: キー列は構築後に変えられません。値の変更や要素の挿入・削除が要るときは [DynamicWaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicWaveletMatrix.hpp.html) を使います。こちらは個数と順位だけで、重みの和は持ちません。
- **個数だけなら `matrix()`**: 個数、$k$ 番目の値、前後の値は `matrix()` で求めます。重みの表を使わないので、`Dynamic = true` でも $O(h+1)$ です。個数や $k$ 番目の値の一括版（`count_lt_batch`、`count_batch`、`kth_smallest_batch`）も `matrix()` から呼べます。詳しくは [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html) を見てください。

### `RectangleSum`

- **点の番号と座標**: `add`、`set` の `i` は、`build` に渡した `points` の添字（入力順の点番号）です。内部では $x$ の昇順に並べますが、更新の指定は入力順のままです。同じ座標の点が複数あっても別々の点で、`count` はそれぞれ数えます。
- **点の追加・削除**: 点の座標は変えられず、点も増やせません。クエリを先読みできるなら、追加する点を重み 0 で先に登録しておき、追加の時点で `add` します。削除は `set(i, 0)` ですが、点は残るので `count` には数えられます。
- **型と例外**: $x$ と $y$ は同じ `T` です。点の数が `INT_MAX` を超えると、`build` が `std::length_error` を投げます。
- **空の長方形**: `xl >= xr` か `yl >= yr` なら、`count`、`sum`、`sum_batch` のどれも 0 を返します。$x$ の範囲に点がないときも 0 です。

## アルゴリズム

キーを昇順・重複なしに圧縮した番号 $0,\ldots,\sigma-1$ を、上位ビットから $h$ 段で安定に分割するウェーブレット行列（`CompressedWaveletMatrix`）が土台です。段 $d$ の並びは、段 $d-1$ で 0 側になった要素が元の順で前に、1 側になった要素が元の順で後ろに続きます。分割は、AVX2 を有効にしてコンパイルしたとき（`-mavx2`、`-march=native` など）は 8 要素ずつまとめて行います。有効でなくても、結果と API は同じです（詳しくは [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html)）。段をまたぐ位置の計算（rank）は、`CompressedWaveletMatrix` が 64 bit ごとに 0 側・1 側の移動先を持つので $O(1)$ です。

各段の並びに合わせて重みを並べた表を、段 $0,\ldots,h$ の $h+1$ 本持ちます。段 $0$ は元の並び、段 $h$ は同じキーの要素が元の添字順に連続する並びです。降りるときに要るのは「0 側に分かれた要素の和」だけで、1 側の和は 1 つ前の段の範囲の和との差になります。そのため、段 $0$ と段 $h$ は全件、段 $1,\ldots,h-1$ は前の段で 0 側になった先頭の部分だけを持ちます。表は、段ごとに重みを 0 側・1 側へ安定に分けて作ります。累積和や Fenwick 木も含めて、中間段の重みの表の構築は $O(n(h+1))$ です。キーの圧縮の整列は別にかかり、整数型では基数ソートを使うこともあるので、常に圧縮が支配的とは限りません。重みを並べる処理自体は AVX2 を使いません。AVX2 を使うのは、土台の安定分割の部分だけです。

- **和の取得**: `Dynamic = false` は各段の表を累積和にして、区間の和を $O(1)$ で得ます。`Dynamic = true` は Fenwick 木にして、区間 $[l, r)$ の和を $O(\log(n+1))$ で得ます。$r$ と $l$ の接頭辞和を別々に求めず、2 つの経路が共通の接頭辞に達した時点で打ち切ります。その先の加減算は相殺されるためです。
- **重みの更新**（`Dynamic = true`）: `add(i, delta)` は、要素 $i$ の各段での位置を rank でたどり、その段の Fenwick 木に `delta` を加算します。段 $1,\ldots,h-1$ では、前の段で 1 側に進んだ要素はその段の表に含まれないので、加算を飛ばします。`set(i, weight)` は、今の重みを $[i, i+1)$ の和として読み、差分を同様に加算します。キーは変わらないので、各段の並びは更新で変わりません。
- **上限つきの和**（`count_sum_lt`、`sum_le`、`range_sum` など）: 圧縮した番号が上限未満の要素を集めます。上位から降りながら、上限のその桁が 1 の段で、0 側に分かれた要素（上限未満が確定）を足します。個数は rank の差、和は次の段の表から求めます。上限の最も下の 1 の桁より下の段は寄与しないので、そこで打ち切ります。上限が $\sigma$（全キーを含む）なら区間全体の和、0 なら空です。
- **`range_sum`**: 下限と上限の番号 $a<b$ の上位ビットが共通の段では、両方に同じ和が足されて相殺されるので、足さずに降りるだけにします。ビットが分かれた段から、上限 $b$ と下限 $a$ の 2 本を並行して進め、最後に上限の和から下限の和を引きます。$a=0$ や $b=\sigma$ のときは、片方だけ求めます。
- **$k$ 個の和**（`sum_smallest` など）: 各段で 0 側の個数が $k$ より多ければ 0 側へ降ります。そうでなければ 0 側全体の和を足して $k$ を減らし、1 側へ降ります。最後は同じキーの要素が並んでいるので、その先頭から残りの個数だけ足します。`sum_kth` は 2 回の差です。
- **`sum_largest`**: 区間の長さを $m$ として、区間全体の和から、降順で後ろ側の $m-k$ 個の和を引きます。$k$ 個の和と同じ降り方を $m-k$ について行い、境界のキーより小さい要素の和を集めます。降りる途中で引く個数の残りが 0 になれば、その時点で終了します。境界のキーと同じキーの要素は、降順でも添字の小さい方が先なので、最下段まで降りたときは、引くのは添字の大きい方（最下段の並びの末尾）から残りの個数だけです。`sum_smallest` の先頭から足す処理とは向きが逆になります。
- **`abs_sum`**: 区間の長さを $m$、キーが `x` 未満の要素の個数を $c$、その和を $B$、区間全体の和を $A$ として、$(xc-B)+(A-B-x(m-c))$ を求めます。
- **`median_cost`**: 小さい方から $\lfloor m/2\rfloor$ 個の和を $H$ として $A-2H$ です。$m$ が奇数なら、さらに中央の要素の値を 1 回引きます。
- **一括の問い合わせ**（`count_sum_le_batch`、`sum_batch`）: 問い合わせを 1 件ずつ最下段まで降ろす代わりに、状態（区間、上限、今までの個数と和）を配列に集め、同じ段を全問い合わせで続けて進めます。同じ段の重みの表を続けて参照し、独立な rank と表の参照を並行できる作りです。`count_sum_le_batch` は 1 件につき状態 1 つ（上限は `x` 以下のキーの種類数）、`sum_batch` は上限 `yr` と下限 `yl` の 2 つで、最後に差を取ります。上限が全キーを含むときは区間全体の個数と和をそのまま使い、下限が先頭のキー以下のときは引く値が 0 なので、どちらもその状態は作りません。区間が空か、上限が下限以下なら 0 です。状態は 16384 個ずつに区切って処理するので（`count_sum_le_batch` は 16384 件、`sum_batch` は 8192 件ずつ）、作業領域は $q$ によらず一定です。`range_sum` のような上位ビットの共通部分の省略はせず、上限と下限を別々に全段で進めます。`Dynamic = true` では各段の表の参照が Fenwick 木になるだけで、呼んだ時点の重みで答えます。
- **`RectangleSum`**: 点を $x$ の昇順（同じ $x$ は入力順）に並べ、$y$ をキー、重みをそのまま重みとする `WaveletMatrixSum` を作ります。$x$ の範囲は、昇順の $x$ に対する下限探索で添字の区間にします。`T` が `bool` 以外の 8 バイト以下の整数型で、点が 256 個以上のときは、上位ビットの補助表で探索範囲を絞ります。候補が 8 件以下なら線形走査、それ以外は二分探索なので、値に偏りがあっても最悪 $O(\log n)$ です。$y$ の値から番号への変換も、異なる値が 256 種類以上なら同様の補助表を使います。`sum` は `range_sum`、`count` は `matrix()` の区間頻度で求めます。更新は、点の番号から $x$ の昇順での位置に直して、`WaveletMatrixSum` の `add`、`set` に渡します。

## Verify

- [ABC281 E](https://atcoder.jp/contests/abc281/tasks/abc281_e): 長さ $m$ の窓ごとに、小さい方から $k$ 個の和 `sum_smallest`（`tests/verify/wavelet_matrix/abc281_e.test.cpp`）
- [ABC339 G](https://atcoder.jp/contests/abc339/tasks/abc339_g): 強制オンラインの `sum_le`（`tests/verify/wavelet_matrix/abc339_g.test.cpp`）
- [Library Checker Static Range Sum with Upper Bound](https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound): 全問い合わせを `(l, r, x)` として `count_sum_le_batch` に渡し、個数と和をまとめて出力（`tests/verify/wavelet_matrix/static_range_sum_with_upper_bound.test.cpp`）
- [Library Checker Rectangle Sum](https://judge.yosupo.jp/problem/rectangle_sum): `RectangleSum<int>` を作り、問い合わせ `(l, d, r, u)` を `(xl, yl, xr, yr)` として `sum_batch` に渡す（`tests/verify/wavelet_matrix/rectangle_sum.test.cpp`）
- [Library Checker Point Add Rectangle Sum](https://judge.yosupo.jp/problem/point_add_rectangle_sum): 追加される点も重み 0 で先に登録し、`RectangleSum<int, long long, true>` の `add` と `sum` を使う。更新と問い合わせが交互に来るので、一括版は使わない（`tests/verify/wavelet_matrix/point_add_rectangle_sum.test.cpp`）

Library Checker の 3 問は、入出力に `tests/verify/wavelet_matrix/fast_io.hpp` の高速な読み書きを使います。入力が 0 以上 $10^9$ 以下の整数であることを前提にした、テスト用の補助です。

回帰テストの `tests/wavelet_matrix_sum.cpp` は、`Dynamic` が偽・真の `WaveletMatrixSum` と `RectangleSum` を、乱数で作った入力に対する愚直な計算と比べます。空、同じキー、`INT_MIN`・`INT_MAX`、`LLONG_MIN`・`LLONG_MAX`、`__int128`、`std::string` のキー、`abs_sum` と `median_cost` の例外も確認します。同じキーの途中で切る `sum_smallest`、`sum_largest` が入力順になることも確認します。`count_sum_le_batch` と `sum_batch` は、`Dynamic` が偽・真の両方で、複数のブロックにまたがる 17001 件の問い合わせと、更新後の重み、空区間、`INT_MIN`・`INT_MAX`、整列していない座標を含むランダムな問い合わせを、愚直な計算と比べます。
