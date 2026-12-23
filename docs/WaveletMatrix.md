---
title: WaveletMatrix
documentation_of: //DataStructure/WaveletMatrix.hpp
---

## 概要

変更しない数列に対して、区間 $[l,r)$ の「値 $x$ の個数」「$x$ 未満の個数」「小さい方から $k$ 番目の値」「$x$ 以上で最小の値」「$x$ の $k$ 番目の出現位置」などを、1 問あたり $O(h+1)$ 時間（$h$ は段数 `levels()`）で求めます。添字は 0 始まり、区間は半開区間 $[l,r)$ です。構築後に数列は変更できません。`#include "DataStructure/WaveletMatrix.hpp"` で次の 3 つの型が使えます。C++17 以上で、GCC / Clang を想定しています。

| 型 | 使いどころ |
| --- | --- |
| `WaveletMatrix<T>` | 整数列の直接版。値を直接ビットに分けるので、整列も値の検索も要らない。段数は値の幅で決まる（「値の型と段数」を参照）。符号なし整数なら XOR の問い合わせも使える |
| `CompressedWaveletMatrix<T>` | 座標圧縮版。段数は $\lceil\log_2 m\rceil$（$m$ は異なる値の個数。$m\le1$ なら 0）。値が大きくて疎な整数や、`std::string` など `<` で比較できる型に使う。構築で値を整列し、値を渡す操作では先に値の位置を検索する。圧縮用の表の分だけメモリが増える |
| `RangeDistinct<T>` | 区間の異なる値の個数だけを求める（`count`、一括の `count_batch`） |

通常の値・個数・順位の照会は、直接版と圧縮版で共通で、同じ答えを返します。ただし XOR の問い合わせは符号なし整数の直接版だけ、`lower_id` などは圧縮版だけです。直接版は、符号付き整数なら `max - min`、符号なし整数なら `min ^ max` のビット数が小さい列に向きます。値が大きくて疎な整数列や整数以外の型は圧縮版を選びます。段数 `levels()` は、直接版が上のビット数、圧縮版が異なる値の個数で決まります。

個数・順位・前後の値だけなら、これらで足ります。区間の和が要るとき、列を編集したいときは、次の型を使います。

| 状況 | 使うもの |
| --- | --- |
| 区間の和（$x$ 未満の和、小さい方から $k$ 個の和、絶対偏差、長方形の和）も求めたい。キーの列は固定で、重みの更新はできる | [WaveletMatrixSum](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrixSum.hpp.html) |
| 列への挿入・削除・書き換えがある。値が事前に分からないオンライン処理 | [DynamicWaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicWaveletMatrix.hpp.html) |

## 使用例

各行の末尾のコメントが出力です。

### 整数列の区間クエリ（WaveletMatrix）

```cpp
#include <iostream>
#include <tuple>
#include <vector>
#include "DataStructure/WaveletMatrix.hpp"

int main() {
    //                    0  1  2  3  4  5  6  7
    std::vector<int> a = {3, 1, 4, 1, 5, 9, 2, 6};
    WaveletMatrix<int> wm(a);  // 区間はすべて半開区間 [l, r)

    std::cout << wm.size() << ' ' << wm.levels() << '\n';  // 8 4  （最大 9 と最小 1 の差 8 は 4 bit）
    std::cout << wm.access(5) << ' ' << wm[2] << '\n';     // 9 4

    // 個数
    std::cout << wm.count(0, 8, 1) << ' ' << wm.rank(3, 1) << '\n';            // 2 1
    std::cout << wm.count_lt(0, 8, 4) << ' ' << wm.count_ge(0, 8, 4) << '\n';  // 4 4
    std::cout << wm.range_freq(0, 8, 2, 6) << '\n';  // 4  （2 以上 6 未満は 3, 4, 5, 2）

    // 元の列での添字。見つからなければ -1
    std::cout << wm.select(1, 1) << ' ' << wm.select(1, 2) << '\n';  // 3 -1  （1 は添字 1 と 3 にだけある）
    std::cout << wm.select(4, 8, 1, 0) << '\n';                      // -1  （[4, 8) に 1 はない）

    // 順位
    std::cout << wm.kth_smallest(1, 6, 2) << ' ' << wm.kth_largest(1, 6, 0) << '\n';     // 4 9  （[1, 6) は 1 4 1 5 9）
    std::cout << wm.median(0, 8) << ' ' << wm.min(2, 5) << ' ' << wm.max(2, 5) << '\n';  // 3 1 5
    std::cout << wm.kth_smallest_index(1, 6, 1) << '\n';  // 3  （値 1 は添字 1、3 の順）
    std::cout << wm.kth_largest_index(0, 4, 2) << ' '
              << wm.kth_largest_index(0, 4, 3) << '\n';   // 1 3  （降順でも、同じ値は添字の昇順）

    // 前後の値は std::optional<int>。なければ std::nullopt
    std::cout << wm.prev_value(0, 8, 4).value_or(-1) << ' '
              << wm.floor_value(0, 8, 4).value_or(-1) << '\n';   // 3 4
    std::cout << wm.next_value(0, 8, 4).value_or(-1) << ' '
              << wm.higher_value(0, 8, 4).value_or(-1) << '\n';  // 4 5
    std::cout << wm.higher_value(0, 8, 9).value_or(-1) << '\n';  // -1  （9 より大きい値はない）

    // 一括処理。結果は問い合わせと同じ順
    std::vector<std::tuple<int, int, int>> kth, cnt;
    kth.emplace_back(0, 8, 0);  // (l, r, k)
    kth.emplace_back(2, 6, 1);
    kth.emplace_back(1, 6, 4);
    cnt.emplace_back(0, 8, 1);  // (l, r, x)
    cnt.emplace_back(2, 8, 5);
    cnt.emplace_back(3, 3, 1);  // 空の区間でもよい
    for (int v : wm.kth_smallest_batch(kth)) std::cout << v << ' ';  // 1 4 9
    std::cout << '\n';
    for (int v : wm.count_batch(cnt)) std::cout << v << ' ';  // 2 1 0
    std::cout << '\n';
    for (int v : wm.count_lt_batch(cnt)) std::cout << v << ' ';  // 0 3 0
    std::cout << '\n';
}
```

### 大きな値と区間の分布（CompressedWaveletMatrix、RangeDistinct）

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "DataStructure/WaveletMatrix.hpp"

int main() {
    //                          0   1  2   3  4  5  6                7
    std::vector<long long> a = {50, 7, 50, 7, 7, 3, 1000000000000LL, 50};
    WaveletMatrix<long long> direct(a);
    CompressedWaveletMatrix<long long> comp(a);
    std::cout << direct.levels() << ' ' << comp.levels() << '\n';  // 40 2  （差が 40 bit。異なる値は 4 個なので 2 段）

    std::cout << comp.count_lt(0, 8, 8) << ' ' << comp.next_value(0, 8, 8).value_or(-1) << '\n';  // 4 50
    std::cout << comp.select(7, 2) << ' ' << comp.select(100, 0) << '\n';  // 4 -1  （7 は添字 1, 3, 4。100 はない）

    for (auto [v, c] : comp.frequencies(0, 8)) std::cout << v << ':' << c << ' ';
    std::cout << '\n';  // 3:1 7:3 50:3 1000000000000:1  （値の昇順）
    for (auto [v, c] : comp.top_k(0, 8, 3)) std::cout << v << ':' << c << ' ';
    std::cout << '\n';  // 7:3 50:3 3:1  （個数の多い順。同数なら値の昇順）
    for (auto [v, x, y] : comp.intersect(0, 5, 3, 8)) std::cout << v << ':' << x << ':' << y << ' ';
    std::cout << '\n';  // 7:3:2 50:2:1  （[0, 5) と [3, 8) の両方にある値と、それぞれの個数）

    RangeDistinct<long long> distinct(a);
    std::cout << distinct.count(0, 8) << ' ' << distinct.count(0, 3) << ' '
              << distinct.count(3, 6) << '\n';  // 4 2 2

    // 一括処理。各 [l, r) の異なる値の個数を、入力と同じ順に返す
    std::vector<std::pair<int, int>> ranges;
    ranges.emplace_back(0, 8);
    ranges.emplace_back(0, 3);
    ranges.emplace_back(3, 6);
    ranges.emplace_back(5, 5);  // 空の区間は 0
    for (int c : distinct.count_batch(ranges)) std::cout << c << ' ';  // 4 2 2 0
    std::cout << '\n';
}
```

### XOR（符号なし整数）

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/WaveletMatrix.hpp"

int main() {
    std::vector<unsigned> a = {5, 3, 10, 6, 12};
    WaveletMatrix<unsigned> wm(a);  // XOR の操作は、符号なし整数の直接版だけで使える
    const unsigned mask = 6;        // a[i] ^ 6 は 3 5 12 0 10

    std::cout << wm.min_xor(0, 5, mask) << ' ' << wm.max_xor(0, 5, mask) << '\n';  // 0 12
    std::cout << wm.kth_xor(0, 5, 2, mask) << '\n';       // 5  （昇順 0 3 5 10 12 の 2 番目）
    std::cout << wm.count_xor_lt(0, 5, 6, mask) << '\n';  // 3  （6 未満は 0, 3, 5）
    std::cout << wm.max_xor(0, 3, mask) << '\n';          // 12  （[0, 3) の a[i] ^ 6 は 3 5 12）
    std::cout << (wm.max_xor(0, 3, mask) ^ mask) << '\n';  // 10  （返り値は XOR した後の値。元の要素は ^ mask で戻す）
}
```

## 操作一覧

$n$ は `size()`、$h$ は `levels()` です。区間は半開区間 `[l, r)` で、$0\le l\le r\le n$ です。値 `x`、`lo`、`hi` は、数列にない値や値域の外の値でもかまいません。型は次のとおりです。

```cpp
template <class T, bool Compressed = false>
class WaveletMatrix;
template <class T>
class CompressedWaveletMatrix;  // WaveletMatrix<T, true> を継承。CompressedWaveletMatrix wm(a) と書ける
template <class T>
class RangeDistinct;
```

### 構築と基本

| 操作 | 内容 |
| --- | --- |
| `WaveletMatrix<T> wm(a)`、`wm.build(a)` | `std::vector<T>` の `a` から作る、`a` で作り直す。引数なしで作ると空 |
| `CompressedWaveletMatrix<T> wm(a)`、`wm.build(a)` | 圧縮版。同じように作る |
| `size()`、`empty()` | 要素数、空か |
| `levels()` | 段数 $h$。全要素が同じ値のときと、空のときは 0 |
| `memory_usage()` | ヒープに確保している領域のバイト数（`std::size_t`）。各 `std::vector` の容量（`capacity()`）から求める。`T` の要素が別に持つ領域（`std::string` の文字列など）と、`build` 中の一時領域は含まない |

### 要素と個数

| 操作 | 内容 |
| --- | --- |
| `access(i)`、`wm[i]` | `a[i]`。$0\le i\lt n$ |
| `count(l, r, x)` | `[l, r)` にある `x` の個数 |
| `rank(r, x)` | `count(0, r, x)` |
| `select(l, r, x, k)` | `[l, r)` で添字の小さい方から $k$ 番目（0 始まり）の `x` の、元の列での添字。なければ $-1$ |
| `select(x, k)` | `select(0, size(), x, k)` |
| `count_lt(l, r, x)`、`count_le`、`count_gt`、`count_ge` | `x` 未満、以下、より大きい、以上の個数（引数は同じ） |
| `range_freq(l, r, lo, hi)` | `lo` 以上 `hi` 未満の個数。`lo >= hi` なら 0 |
| `range_freq(l, r, hi)` | `hi` 未満の個数。`count_lt(l, r, hi)` と同じ |

### 順位

| 操作 | 内容 |
| --- | --- |
| `kth_smallest(l, r, k)`、`kth_largest(l, r, k)` | 小さい方、大きい方から $k$ 番目（0 始まり）の値。$0\le k\lt r-l$ |
| `kth_smallest_index(l, r, k)`、`kth_largest_index(l, r, k)` | その要素の、元の列での添字。同じ値は添字の昇順に並べる |
| `min(l, r)`、`max(l, r)` | 最小値、最大値。$l\lt r$ |
| `median(l, r)` | 下側中央値。`kth_smallest(l, r, (r - l - 1) / 2)` と同じ。$l\lt r$ |

### 前後の値

いずれも `std::optional<T>` を返し、該当する値がなければ `std::nullopt` です。

| 操作 | 内容 |
| --- | --- |
| `prev_value(l, r, x)` | `x` 未満で最大の値 |
| `floor_value(l, r, x)` | `x` 以下で最大の値 |
| `next_value(l, r, x)` | `x` 以上で最小の値 |
| `higher_value(l, r, x)` | `x` より大きい最小の値 |

### 一括処理

| 操作 | 内容 |
| --- | --- |
| `kth_smallest_batch(queries)` | `queries` は `std::vector<std::tuple<int, int, int>>` で、要素が `(l, r, k)`。`kth_smallest(l, r, k)` を問い合わせの順に並べた `std::vector<T>` を返す |
| `count_lt_batch(queries)` | `queries` は `std::vector<std::tuple<int, int, T>>` で、要素が `(l, r, x)`。`count_lt(l, r, x)` を問い合わせの順に並べた `std::vector<int>` を返す |
| `count_batch(queries)` | `count_lt_batch` と同じ形の引数。`count(l, r, x)` を問い合わせの順に並べた `std::vector<int>` を返す |

`queries` が空なら、空の `std::vector` を返します。

### 区間の分布

| 操作 | 内容 |
| --- | --- |
| `frequencies(l, r)` | `[l, r)` の異なる値すべての `(値, 個数)` を、値の昇順に並べた `std::vector<std::pair<T, int>>` |
| `top_k(l, r, k)` | 個数の多い順に最大 $k$ 個の `(値, 個数)`。個数が同じなら値の昇順。`std::vector<std::pair<T, int>>` |
| `intersect(l, r, s, t)` | `[l, r)` と `[s, t)` の両方にある値の `(値, [l, r) での個数, [s, t) での個数)` を、値の昇順に並べた `std::vector<std::tuple<T, int, int>>` |

### XOR（符号なし整数の直接版だけ）

| 操作 | 内容 |
| --- | --- |
| `kth_xor(l, r, k, mask)` | `a[i] ^ mask`（$l\le i\lt r$）を昇順に並べた $k$ 番目（0 始まり）の値。返すのは XOR した後の値。$0\le k\lt r-l$ |
| `min_xor(l, r, mask)`、`max_xor(l, r, mask)` | `a[i] ^ mask` の最小値、最大値（XOR した後の値）。$l\lt r$ |
| `count_xor_lt(l, r, x, mask)` | `a[i] ^ mask` が `x` 未満になる `i` の個数 |

### RangeDistinct

| 操作 | 内容 |
| --- | --- |
| `RangeDistinct<T> d(a)`、`d.build(a)` | `std::vector<T>` の `a` から作る、`a` で作り直す |
| `d.count(l, r)` | `[l, r)` の異なる値の個数。空の区間は 0 |
| `d.count_batch(ranges)` | `ranges` は `std::vector<std::pair<int, int>>` で、要素が `(l, r)`。各 `[l, r)` の異なる値の個数を、入力と同じ順に並べた `std::vector<int>` を返す。`count(l, r)` を 1 問ずつ呼んだ結果と一致する。`ranges` が空なら空の列 |
| `d.size()`、`d.empty()` | 要素数、空か |

## 制約・計算量・注意点

### 共通

- 添字は 0 始まりで、区間は半開区間 $[l,r)$、$0\le l\le r\le n$ です。$n$ は `int` に収まる必要があります（`build` が `assert` で検査します）。個数と添字は `int` で返ります。
- 事前条件は、区間が $0\le l\le r\le n$ であること（`access(i)` は $0\le i\lt n$）と、順位を指定する `kth_smallest`、`kth_largest`、`kth_smallest_index`、`kth_largest_index`、`kth_xor`、`kth_smallest_batch` の $k$ が $0\le k\lt r-l$ であることです。違反は `assert` で検出します。`-DNDEBUG` を付けると検査されず、違反した呼び出しの結果は保証されません。
- `select` の $k$ と `top_k` の $k$ は事前条件ではなく、範囲外でも `-DNDEBUG` の有無によらず同じ結果になります。`select` は、$k$ が負か、区間にある `x` の個数以上なら $-1$ を返します。`top_k` は、$k\le0$ なら空、$k$ が区間の異なる値の個数以上ならすべての値を返します。
- 次の操作は空の区間で使えません。`kth_smallest`、`kth_largest`、`kth_smallest_index`、`kth_largest_index`、`min`、`max`、`median`、`kth_xor`、`min_xor`、`max_xor`、`kth_smallest_batch`（順位 $k$ は $0\le k\lt r-l$）です。ほかの操作は空の区間でも使え、個数は 0、`select` は $-1$、前後の値は `std::nullopt`、`frequencies`、`top_k`、`intersect` は空の列を返します。
- 探す値 `x` は、数列の最小値より小さくても、最大値より大きくてもかまいません。

### 値の型と段数

- 直接版 `WaveletMatrix<T>` の `T` は、`bool` 以外の 64 bit 以下の整数型です。符号付きは各値を最小値との差で持ち、段数は `max - min` のビット数です。差は符号なしで計算するので、`INT_MIN` から `INT_MAX` のような広い幅でも溢れません（32 段）。符号なしは全要素に共通する上位ビットだけを取り除き、段数は `min ^ max` のビット数です。XOR した値の順序を保つため、差は使いません。たとえば `7` と `8` は、差が 1 でも `7 ^ 8 = 15` なので 4 段になります。
- 圧縮版 `CompressedWaveletMatrix<T>` の `T` は、`<` で比較できるコピー可能な型です。値が同じかどうかは、`<` の同値（`!(a < b) && !(b < a)`）で決まります。段数は $\lceil\log_2 m\rceil$（$m$ は異なる値の個数。$m\le1$ なら 0）で、値を引数に取る操作は、先に値の順位（異なる値を昇順に並べたときの位置）を検索で求めます。
- 圧縮版の検索と補助表: 値の検索は、`<` による二分探索です。`T` が `bool` 以外の 64 bit 以下の整数型で、異なる値が 256 個以上あるときは、最小値との差の上位ビットで探索範囲を絞る補助表を使います。絞り込んだ候補が 8 件以下なら線形に走査し、それより多ければその範囲を二分探索します（`BucketIndex::find`）。値が偏っていても、最悪は二分探索の $O(\log(m+1))$ 回の比較です。$m$ が 256 未満のときと、整数以外の型では、補助表を作らずに二分探索だけを使います。
- 圧縮版の葉の範囲: 段数が 7 以上（異なる値が 65 個以上）のときは、各値について最下段の範囲 `[first, last)`（`int` 2 個）を持ちます。列全体での出現数が 64 以下の値は、段をたどらず、元の添字の表を二分探索して `count`、`rank`、`select`、`count_batch` を処理します。出現数が 65 以上の値は、通常どおり段をたどります。どちらの経路でも結果は同じです。
- 全要素が同じ値のときと、空のときは、段が 0 です。違いは要素の有無です。全要素が同じ値の列は空でない区間を取れるので、段数が 0 でも、有効な順位の非空区間なら `kth_smallest`、`kth_smallest_index`、`min`、`max`、`median` などの順位の操作が使えます。空の列は区間が空になるため、`select` は $-1$ を返し、`kth_*_index` などの順位の操作は使えません。順位の操作が使えるかどうかは段数ではなく、区間が空でなく $k$ が $0\le k\lt r-l$ かで決まります。

### 構築と AVX2

構築は、各段で、ビットが 0 の要素と 1 の要素を、順序を保って（安定に）前後に分けます。

- キーが 32 bit のとき（直接版の `int`、`unsigned` など。圧縮版は常に 32 bit）、コンパイル時に AVX2 が有効（`-mavx2`、`-march=native` など）なら、8 要素ずつまとめて分けます。AVX2 が無効のときと、キーが 32 bit でない直接版は、1 要素ずつ分けます。
- `RangeDistinct` の内部は `WaveletMatrix<int>`（32 bit の直接版）なので、同じ条件で対象になります。
- AVX2 の専用処理は、AVX2 が有効なビルドでだけ使います。使うかどうかはコンパイル時に決まり、実行時には判定しません。`-march=native` は、ビルドした CPU が対応していれば AVX2 が有効になります。AVX2 を有効にした実行ファイルを、対応しない CPU で動かせる保証はないので、実行する CPU が対応しているときだけ指定してください。
- どちらでも API と結果は同じです。分割の時間は $O(n(h+1))$ です。

### 添字と順序

- `select`、`kth_smallest_index`、`kth_largest_index` が返すのは、元の列の添字です。区間の先頭からの相対位置ではありません。
- `select(l, r, x, k)` が返すのは、`[l, r)` の `x` を添字の小さい方から数えて $k$ 番目（0 始まり）のものの添字です。$k$ が負のとき、$k$ が個数以上のとき、`x` が区間にないときは $-1$ を返します。
- 値が同じ要素は、昇順でも降順でも元の添字の昇順に並べます。`kth_largest_index(l, r, k)` は、値の降順、同じ値なら添字の昇順に並べた $k$ 番目の添字です。

### 前後の値

名前に注意してください。`prev_value` は `x` 未満、`floor_value` は `x` 以下で、どちらも最大の値を返します。`next_value` は `x` 以上（`lower_bound` 相当）、`higher_value` は `x` より大きい値（`upper_bound` 相当）で、どちらも最小の値を返します。`next_value` は `x` 自身を含みます。

### 一括処理

`kth_smallest_batch` の問い合わせは `(l, r, k)`、`count_lt_batch` と `count_batch` の問い合わせは `(l, r, x)` の `std::tuple` で、`x` の型は `T` です。`std::vector` の要素の型が違うとコンパイルエラーです。結果は問い合わせと同じ順で、1 問ずつ呼んだ結果と一致します。

- 通常は、内部で 1024 問ずつ区切り、同じ段を続けて進めます。作業領域として、問い合わせ 1024 件分をスタックに取ります。独立したメモリの読み出しを重ねられるので、問い合わせを先にまとめられるときに使います。
- `kth_smallest_batch` は、次の条件をすべて満たすときだけ、別の経路を使います。AVX2 が有効、内部キーが 32 bit 以下（直接版の 32 bit 以下の整数型と圧縮版）、段数 $h\ge6$、$n\le2^{19}$、問い合わせ数 $q\ge2048$ かつ $q\ge\lfloor n/2\rfloor$ です。この経路は、各段の 0 の累積個数を位置ごとに展開した表を作り、8 問ずつまとめて更新します。返す配列を除く一時領域は $O(n+q)$（約 $4n+16q$ バイト）、時間は $O((n+q)(h+1))$ です。条件を満たさないときは通常の経路で、公開 API と結果は変わりません。
- 問い合わせの区間は、どれも $0\le l\le r\le n$ です。違反は `assert` で検出します。`kth_smallest_batch` の $k$ は $0\le k\lt r-l$ なので、空の区間は渡せません。`count_lt_batch` と `count_batch` は、空の区間や、数列にない `x` でもかまいません。
- 圧縮版の `count_batch` は、$h\ge7$ で出現数が 64 以下の値の問い合わせを、段をたどらずに処理します（「値の型と段数」の「圧縮版の葉の範囲」）。
- どの一括処理も、構築済みの数列は変更しません。

### XOR

`kth_xor`、`min_xor`、`max_xor`、`count_xor_lt` は、符号なし整数の直接版（`WaveletMatrix<unsigned>`、`WaveletMatrix<unsigned long long>` など）だけで使えます。符号付き整数や圧縮版で呼ぶと `static_assert` でコンパイルエラーです。

- `a[i] ^ mask` を符号なし整数として比べます。`kth_xor`、`min_xor`、`max_xor` が返すのは XOR した後の値で、元の要素ではありません。元の要素は返り値に `^ mask` で戻せます。たとえば `max_xor(l, r, x) ^ x` は、`x` との XOR が最大になる要素です。その添字は `select(l, r, 元の要素, 0)` で求められます。
- `count_xor_lt(l, r, x, mask)` の引数の順は `(l, r, x, mask)` です。

### 区間の分布

$D$ を、対象の区間にある異なる値の個数とします。区間が空（`intersect` ではどちらかが空）か、`top_k` の $k\le0$ なら、空の列を返し、時間は $O(1)$ です。

- `frequencies(l, r)` は、値の昇順に `(値, 個数)` を返します。時間は $O(D(h+1))$ です。
- `top_k(l, r, k)` は、個数の多い順に最大 $k$ 個を返します。個数が同じ値は値の昇順です。$k\ge D$ なら $D$ 個すべてを返し、$k\le0$ か空の区間なら空です。最悪は $O(D(h+1)\log(D+1))$ です。$k$ が小さくても、どの値の個数もほぼ同じだと多くの節点を調べるので、時間は $k$ だけでは決まりません。
- `intersect(l, r, s, t)` は、両方の区間にある値だけを値の昇順に返します。2 つの区間は重なっていてもかまいません。最悪は $O(\min(D_1,D_2)\,(h+1))$ です（$D_1$、$D_2$ はそれぞれの区間の異なる値の個数）。

### RangeDistinct

`count(l, r)` は `[l, r)` の異なる値の個数です。`count_batch(ranges)` は、`std::vector<std::pair<int, int>>` の各 `(l, r)` について `count(l, r)` と同じ値を、入力と同じ順に返します。区間は $0\le l\le r\le n$ で、空の区間は 0 です。違反は `assert` で検出します。

`T` は `<` で比較できる型で、値が同じかどうかは `<` の同値で決まります。内部には、各位置の直前にある同じ値の位置を並べた `WaveletMatrix<int>` だけを持ち、元の数列は保持しません。`count_batch` は `WaveletMatrix` の一括処理と同じく、1024 問ずつ同じ段を続けて進めます。どちらも構築済みの内容は変更しません。

### 計算量とメモリ

$n$ は要素数、$h$ は `levels()`、$q$ は一括処理の問い合わせの数です。圧縮版では、異なる値の個数を $m$ とします。$D$、$D_1$、$D_2$ は、「区間の分布」で定めた、区間にある異なる値の個数です。`T` の比較とコピーは $O(1)$ とします。

$h$ は、空の列と全要素が同じ列で 0 になります。そのときも、構築は元の添字の表を作るので $O(n)$、一括処理は $q$ 問を処理するので $O(q)$ かかるため、時間は $h$ ではなく $h+1$ で表します。$h=0$ でも、圧縮版と `RangeDistinct` の値の整列の費用は別にかかります。

| 処理 | 時間 |
| --- | --- |
| 構築（直接版） | $O(n(h+1))$ |
| 構築（圧縮版） | 値の整列と $O(n(h+1))$。整列は、$n\ge2048$ かつ `T` が `bool` 以外の 64 bit 以下の整数型なら基数整列で $O(n\cdot\mathrm{sizeof}(T))$、それ以外は比較による `std::stable_sort` で、通常は $O(n\log(n+1))$ 回の比較（`std::string` など、整数型でない `T` は常にこちら）。メモリが足りないときの標準の保証は $O(n\log^2(n+1))$ 回の比較 |
| 単発の問い合わせ（`frequencies`、`top_k`、`intersect` 以外） | $O(h+1)$。圧縮版で値を渡す操作は、さらに値の検索の $O(\log(m+1))$ 回の比較（補助表があっても最悪は同じ）。圧縮版の `count`、`rank`、`select` は、$h\ge7$ で出現数が 64 以下の値なら段をたどらず、検索のあとは元の添字の表の二分探索（高々 64 要素） |
| `prev_value`、`floor_value`、`next_value`、`higher_value` | $O(h+1)$（個数を数える 1 回と、$k$ 番目を求める 1 回） |
| 一括処理（$q$ 問） | $O(q(h+1))$。圧縮版の `count_lt_batch`、`count_batch` は、さらに検索 $q$ 回（各 $O(\log(m+1))$ 回の比較）。圧縮版の `count_batch` は、$h\ge7$ で出現数が 64 以下の値なら段をたどらず、元の添字の表の二分探索。`kth_smallest_batch` の 8 問ずつの経路（上の「一括処理」の条件）は、$O((n+q)(h+1))$ |
| `frequencies` | $O(D(h+1))$。空の区間は $O(1)$ |
| `top_k` | 最悪 $O(D(h+1)\log(D+1))$。空の区間と $k\le0$ は $O(1)$ |
| `intersect` | 最悪 $O(\min(D_1,D_2)\,(h+1))$。どちらかの区間が空なら $O(1)$ |
| `RangeDistinct` の構築、`count`、`count_batch`（$q$ 問） | $O(n\log(n+1))$、$O(\log(n+1))$、$O(q\log(n+1))$ |

`RangeDistinct` の構築は、値の整列と、直前の位置の列からの `WaveletMatrix<int>` の構築です。整列は、圧縮版と同じく、$n\ge2048$ かつ `T` が `bool` 以外の 64 bit 以下の整数型なら基数整列で、それ以外は比較による `std::stable_sort` です。直前の位置は $-1$ 以上 $n-2$ 以下なので、段数は $O(\log(n+1))$ です。

#### メモリ

構築後に残るメモリは次のとおりです。$n$ は要素数、$h$ は段数、$m$ は圧縮版の異なる値の個数です。

| 内訳 | バイト数 |
| --- | --- |
| 各段のビット列と移動先の表 | 1 段あたり約 $n/4$（64 要素ごとに 16 バイト）。$h$ 段で約 $hn/4$ |
| 元の添字の表 | $4n$ |
| 圧縮版の、異なる値を並べた配列 | $m\cdot\mathrm{sizeof}(T)$ |
| 圧縮版の、値の検索の補助表 | `T` が `bool` 以外の 64 bit 以下の整数型で $m\ge256$ のときだけ。`int` が $m/2+1$ 個以下かつ $2^{16}+1$ 個以下（最大で約 256 KiB） |
| 圧縮版の、葉の範囲 | $h\ge7$ のときだけ。$8m$（異なる値 1 種類あたり `int` 2 個） |

- `memory_usage()` は、この合計を `std::vector` の `capacity()` から数えます。`T` の要素が別に持つ領域（`std::string` の文字列など）は含みません。`build` で小さい列に作り直しても容量が縮むとは限らないので、`memory_usage()` が減るとは限りません。
- `build` の途中では、上の表とは別に作業用の領域を一時的に使い、`build` が終わると解放します。おおよそ、直接版で $2n\cdot\mathrm{sizeof}(T)+4n$ バイト（32 bit の整数なら $12n$）、圧縮版で $12n$ バイトです。入力の `a` は別です。
- `RangeDistinct` は、`WaveletMatrix<int>` 1 つ分のメモリです。

`alphabet_size()`、`lower_id(x)`、`upper_id(x)`（圧縮版のみ）と、`zero_count(d)`、`is_one(d, i)`、`rank_zero(d, i)`、`split(d, l, r)` は、[WaveletMatrixSum](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrixSum.hpp.html) が各段の並びをたどるための公開メンバーです。通常の問い合わせには要りません。

## アルゴリズム

### 構造

値を符号なし整数 $q$（$0\le q\lt 2^h$）に直し、上位のビットから 1 段に 1 ビットずつ見ます。直接版の符号付きは $q=a-\min a$、符号なしは共通の上位ビットを除いた値、圧縮版は異なる値の昇順での順位です。各段は、その段のビットが 0 の要素を前、1 の要素を後ろへ、順序を保って並べ替えて、次の段に渡します。

段の 0 の個数を $z$、位置 $i$ より前にある 1 の個数を $\mathrm{ones}(i)$ とします。その段の区間 $[l,r)$ は、次の段で、0 の枝なら $[\,l-\mathrm{ones}(l),\ r-\mathrm{ones}(r)\,)$、1 の枝なら $[\,z+\mathrm{ones}(l),\ z+\mathrm{ones}(r)\,)$ に移ります。

- `kth_smallest` は、各段で 0 の枝の要素数 $c$ を求め、$k\lt c$ なら 0 の枝へ、そうでなければ $k$ から $c$ を引いて 1 の枝へ進みます。通った枝のビットを並べたものが、答えの $q$ です。
- `count_lt` は、$x$ の $q$ のビットに沿って進み、そのビットが 1 の段で 0 の枝の要素数を足します。`count` は、$q$ に沿って最後まで進んだ区間の長さです。
- 最後の段のあとは、同じ値の要素が連続し、その中は元の添字の昇順です。この並びの元の添字を表に持つので、`select` と `kth_*_index` は、最後の区間で表を引くだけで答えられます。

### 64 bit ごとの表

各段のビット列は 64 bit のワードに区切ります。ワードごとに、その先頭の位置が次の段で移る先を、0 の枝と 1 の枝の両方について持ちます。位置 $i$ の移動先は、その値に、同じワード内で $i$ より前にある、目的の枝に進むビットの個数（`popcount`）を足すだけで求まります。どちらの枝へも、ワードの読み出し 1 回と `popcount` 1 回で移れます。ワードは 16 バイト（ビット列 8 バイトと、移動先の `int` 2 個）です。

### 構築（安定分割）

上の段から順に、その段のビットが 0 の要素を前へ、1 の要素を後ろへ、順序を保って並べ替えます。値と一緒に、元の添字も同じ順に動かします。最後の段まで終わると、並びは値の昇順ではなく、内部キー（$h$ bit）を上位から下位へ読む順を逆にした、ビット反転順になります。たとえば $h=2$ で内部キーが 0, 1, 2, 3 なら、0, 2, 1, 3 の順です。同じ値の要素は連続し、そのなかは元の添字の昇順です。この並びの元の添字を並べたものが、元の添字の表です。

AVX2 が有効で、キーが 32 bit のときは、8 要素ごとに処理します。各要素のその段のビットを符号ビットへ寄せ、`movemask` で 8 bit の mask を取ります。mask ごとに用意した 256 通りの置換表で、0 の側と 1 の側のキーと元の添字を、順序を保って詰めます。0 の側は読み終えた領域へ書き戻し、1 の側は一時領域へ書きます。どちらも 8 要素ぶん書きますが、使わない分は次の書き込みで上書きされます。ワードの端数（8 要素未満）は、1 要素ずつ処理します。

### 圧縮版の値の検索

圧縮版は、値 $x$ を、異なる値を昇順に並べた配列での位置（`lower_id(x)` は $x$ 以上の最初の位置、`upper_id(x)` は $x$ より大きい最初の位置）に直してから、段をたどります。

整数型で $m\ge256$ のときは、配列の最小値からの差の上位ビットで値域を $2^b$ 個の区間に分け（$b\le16$）、各区間の最初の位置を表に持ちます。$x$ の区間が分かると、探索範囲はその区間だけになります。区間に 8 個以下しか入っていなければ、数えるだけで位置が決まり、それより多ければ、その区間のなかを二分探索します。$x$ が最小値より小さいか最大値より大きければ、表を引かずに 0 か $m$ を返します。値が一点に偏っても、区間の中は二分探索なので、最悪は $O(\log(m+1))$ 回の比較です。

### 圧縮版の葉の範囲

段数が 7 以上（$h\ge7$）の圧縮版は、構築の最後に、各値について、最下段でその値が並ぶ範囲 `[first, last)` を記録します。元の添字の表のこの範囲は、その値が現れる位置を昇順に並べたものです。

- $h\ge7$ で、範囲の長さ（列全体での出現数）が 64 以下なら、`count(l, r, x)` は、この範囲にある $l$ 以上 $r$ 未満の添字の個数です。長さが 1 なら比較だけで、そうでなければ二分探索で求めます。`select(l, r, x, k)` は、範囲のなかで添字が $l$ 以上になる最初の要素から $k$ 個先の、元の添字です。段は 1 つもたどりません。
- 出現数が 65 以上なら、通常どおり $h$ 段をたどります。
- `count_lt` や `range_freq` など、値の大小を使う操作は、この範囲を使いません。

### 一括処理

問い合わせを 1024 問ずつの組にして、組のなかの全問を 1 段ずつ進めます。ある段の問い合わせどうしは独立なので、各問のワードの読み出しを重ねられます。結果は問い合わせの順に書き戻します。圧縮版の `count_batch` では、値の検索のあと、$h\ge7$ で出現数が 64 以下の値は、段に入れず、その場で個数を求めます。

`kth_smallest_batch` が「一括処理」の条件（AVX2、キー 32 bit 以下、$h\ge6$、$n\le2^{19}$、$q\ge2048$ かつ $q\ge\lfloor n/2\rfloor$）を満たすときは、段ごとに、位置 $i$ より前にある 0 の個数を全位置ぶん表に展開します。ワードの 8 bit ごとに、0 の累積個数の表（256 通り）を引いて、ワード先頭の値に足します。そのあと、8 問ぶんの $l$、$r$、$k$ を 1 組にして、表から `gather` で $l$、$r$ の値を読み、0 の枝の要素数と $k$ を比べて、0 の枝か 1 の枝かを選びます。問い合わせが多いと、表の展開の費用を多くの問いで分け合えます。

### 分布の列挙

- `frequencies` は、要素のある枝だけを 0、1 の順に下ります。最下段に着いた区間の長さが個数で、値は昇順に並びます。
- `top_k` は、未展開の部分木の要素数が、その中のどの値の個数にとっても上界になることを使います。要素数の大きい順（同じなら、含みうる最小の値が小さい順）に優先度つきキューから取り出して展開し、全ビットが決まった節点を取り出すたびに答えへ加えます。そのとき残りのどの節点も要素数がそれ以下なので、取り出した値が次に個数の多い値です。
- `intersect` は、2 つの区間を同時に下り、どちらかが空になった枝を打ち切ります。

### RangeDistinct

各位置 $i$ について、同じ値が直前に現れた位置 $p_i$（なければ $-1$）を求め、列 $p$ から `WaveletMatrix<int>` を作ります。区間 $[l,r)$ で値が最初に現れる位置は $p_i\lt l$ を満たす $i$ だけなので、`count_lt(l, r, l)` が異なる値の個数です。`count_batch` は、この `count_lt` の一括処理を、各問の $x$ を $l$ として呼びます。

$p$ は、辞書や連想配列を使わず、値で安定に整列した添字の列から直接求めます。同じ値の要素は、整列後に添字の昇順で隣り合うので、直前の要素が同じ値なら、その添字が $p_i$ です。値が違えば $p_i=-1$ です。

## Verify

AtCoder の問題は、CI が公開サンプルで検証します。提出が AC になることまでは確認していません。

- [ABC364 D](https://atcoder.jp/contests/abc364/tasks/abc364_d): `CompressedWaveletMatrix<int>` の `range_freq(0, n, b - d, b + d + 1)` を、距離 `d` の二分探索の中で使う（`tests/verify/wavelet_matrix/abc364_d.test.cpp`）
- [Library Checker Range Kth Smallest](https://judge.yosupo.jp/problem/range_kth_smallest): 直接版 `WaveletMatrix<int>` の `kth_smallest_batch`（`tests/verify/wavelet_matrix/range_kth_smallest.test.cpp`）
- [Library Checker Static Range Count Distinct](https://judge.yosupo.jp/problem/static_range_count_distinct): `RangeDistinct<int>` の `count_batch`（`tests/verify/wavelet_matrix/static_range_count_distinct.test.cpp`）
- [Library Checker Static Range Frequency](https://judge.yosupo.jp/problem/static_range_frequency): `CompressedWaveletMatrix<int>` の `count_batch`（`tests/verify/wavelet_matrix/static_range_frequency.test.cpp`）

Library Checker の 3 問は、同じディレクトリの `fast_io.hpp`（入力は 0 以上 $10^9$ 以下の整数だけを想定した、この Verify 用の高速な入出力）を使います。ライブラリ本体には含まれません。

回帰テストの `tests/wavelet_matrix.cpp` は、直接版（`int`、`long long`、`unsigned long long`）、圧縮版（`int`、`long long`、`std::string` など）、`RangeDistinct` を、愚直な計算と突き合わせます。値が $-1$、0、1 の長さ 4 以下のすべての列、型の境界の値、空と全要素が同じ列、長さ $2^{18}$ の列を含みます。さらに、次を調べます。

- 1024 種類以上の `long long` で、出現数が 64 回と 65 回の値、`LLONG_MIN`、`LLONG_MAX` を含む列。`lower_id`、`upper_id`、`select`、`count`、4097 問の `count_batch`（1024 問の区切りをまたぐ）、513 区間の `RangeDistinct::count_batch`。
- 一括処理の問い合わせ数が 0、1、8、17、65、257 の場合。
- `wide_queries`: 長さ 1 から 4097 までの 11 通りの `int` 列（`INT_MIN`、`INT_MAX` を含む）で、問い合わせ数 2047、2048、2055 の `kth_smallest_batch` を、直接版と圧縮版の両方で `std::nth_element` の結果と比べます。8 問ずつの経路の境目（2048 件）の前後と、8 の倍数でない件数を含みます。AVX2 が無効のビルドでは、通常の経路の確認になります。
- 符号付き 64 bit の重複を含む列での、圧縮時の基数整列。

CI は、通常のビルドに加えて、AVX2 に対応した CPU では、`-mavx2` を付けた `tests/wavelet_matrix.cpp` も実行します。
