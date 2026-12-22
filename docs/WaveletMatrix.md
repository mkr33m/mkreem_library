---
title: WaveletMatrix
documentation_of: //DataStructure/WaveletMatrix.hpp
---

## 概要

変更しない数列に対して、区間 $[l,r)$ の「値 $x$ の個数」「$x$ 未満の個数」「小さい方から $k$ 番目の値」「$x$ 以上で最小の値」「$x$ の $k$ 番目の出現位置」などを、1 問あたり $O(h+1)$ 時間（$h$ は段数 `levels()`）で求めます。添字は 0 始まり、区間は半開区間 $[l,r)$ です。構築後に数列は変更できません。`#include "DataStructure/WaveletMatrix.hpp"` で次の 3 つの型が使えます。C++17 以上で、GCC / Clang を想定しています。

| 型 | 使いどころ |
| --- | --- |
| `WaveletMatrix<T>` | 整数列の直接版。値を直接ビットに分けるので、整列も二分探索も要らない。段数は値の幅で決まる（「値の型と段数」を参照）。符号なし整数なら XOR の問い合わせも使える |
| `CompressedWaveletMatrix<T>` | 座標圧縮版。段数は $\lceil\log_2 m\rceil$（$m$ は異なる値の個数。$m\le1$ なら 0）。値が大きくて疎な整数や、`std::string` など `<` で比較できる型に使う |
| `RangeDistinct<T>` | 区間の異なる値の個数だけを求める |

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
| `memory_usage()` | ヒープに確保している領域のバイト数（`std::size_t`）。`std::vector` の容量から求める |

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
| `kth_smallest_batch(queries)` | `queries` は `std::vector<std::tuple<int, int, int>>` で、要素が `(l, r, k)`。`kth_smallest(l, r, k)` を並べた `std::vector<T>` を返す |
| `count_lt_batch(queries)` | `queries` は `std::vector<std::tuple<int, int, T>>` で、要素が `(l, r, x)`。`count_lt(l, r, x)` を並べた `std::vector<int>` を返す |
| `count_batch(queries)` | `count_lt_batch` と同じ形の引数。`count(l, r, x)` を並べた `std::vector<int>` を返す |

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
| `d.count(l, r)` | `[l, r)` の異なる値の個数 |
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
- 圧縮版 `CompressedWaveletMatrix<T>` の `T` は、`<` で比較できるコピー可能な型です。値が同じかどうかは、`<` の同値（`!(a < b) && !(b < a)`）で決まります。段数は $\lceil\log_2 m\rceil$（$m$ は異なる値の個数。$m\le1$ なら 0）で、値を引数に取る操作は、先に二分探索で位置を求めます。
- 全要素が同じ値のときと、空のときは、段が 0 です。ただし元の添字の表は常に持つので、0 段でも `select`、`kth_smallest_index`、`kth_largest_index` は使えます。

### 添字と順序

- `select`、`kth_smallest_index`、`kth_largest_index` が返すのは、元の列の添字です。区間の先頭からの相対位置ではありません。
- `select(l, r, x, k)` が返すのは、`[l, r)` の `x` を添字の小さい方から数えて $k$ 番目（0 始まり）のものの添字です。$k$ が負のとき、$k$ が個数以上のとき、`x` が区間にないときは $-1$ を返します。
- 値が同じ要素は、昇順でも降順でも元の添字の昇順に並べます。`kth_largest_index(l, r, k)` は、値の降順、同じ値なら添字の昇順に並べた $k$ 番目の添字です。

### 前後の値

名前に注意してください。`prev_value` は `x` 未満、`floor_value` は `x` 以下で、どちらも最大の値を返します。`next_value` は `x` 以上（`lower_bound` 相当）、`higher_value` は `x` より大きい値（`upper_bound` 相当）で、どちらも最小の値を返します。`next_value` は `x` 自身を含みます。

### 一括処理

`kth_smallest_batch` の問い合わせは `(l, r, k)`、`count_lt_batch` と `count_batch` の問い合わせは `(l, r, x)` の `std::tuple` で、`x` の型は `T` です。`std::vector` の要素の型が違うとコンパイルエラーです。結果は問い合わせと同じ順で、1 問ずつ呼んだ結果と一致します。内部では 256 問ずつ同じ段を続けて進めるので、独立したメモリの読み出しを重ねられます。問い合わせを先にまとめられるときに使います。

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

`count(l, r)` は `[l, r)` の異なる値の個数です。`T` は `<` で比較できる型で、値が同じかどうかは `<` の同値で決まります。内部には、各位置の直前にある同じ値の位置を並べた `WaveletMatrix<int>` だけを持ち、元の数列は保持しません。

### 計算量とメモリ

$n$ は要素数、$h$ は `levels()`、$q$ は一括処理の問い合わせの数です。圧縮版では、異なる値の個数を $m$ とします。$D$、$D_1$、$D_2$ は、「区間の分布」で定めた、区間にある異なる値の個数です。`T` の比較とコピーは $O(1)$ とします。

$h$ は、空の列と全要素が同じ列で 0 になります。そのときも、構築は元の添字の表を作るので $O(n)$、一括処理は $q$ 問を処理するので $O(q)$ かかるため、時間は $h$ ではなく $h+1$ で表します。

| 処理 | 時間 |
| --- | --- |
| 構築（直接版） | $O(n(h+1))$ |
| 構築（圧縮版） | 値の整列と $O(n(h+1))$。整列は、$n\ge2048$ かつ `T` が `bool` 以外の 64 bit 以下の整数型なら基数整列で $O(n\cdot\mathrm{sizeof}(T))$、それ以外は比較整列で $O(n\log(n+1))$ 回の比較（`std::string` など、整数型でない `T` は常にこちら） |
| 単発の問い合わせ（`frequencies`、`top_k`、`intersect` 以外） | $O(h+1)$。圧縮版で値を渡す操作は、さらに二分探索の $O(\log(m+1))$ 回の比較 |
| `prev_value`、`floor_value`、`next_value`、`higher_value` | $O(h+1)$（個数を数える 1 回と、$k$ 番目を求める 1 回） |
| 一括処理（$q$ 問） | $O(q(h+1))$ |
| `frequencies` | $O(D(h+1))$。空の区間は $O(1)$ |
| `top_k` | 最悪 $O(D(h+1)\log(D+1))$。空の区間と $k\le0$ は $O(1)$ |
| `intersect` | 最悪 $O(\min(D_1,D_2)\,(h+1))$。どちらかの区間が空なら $O(1)$ |
| `RangeDistinct` の構築、`count` | $O(n\log(n+1))$、$O(\log(n+1))$ |

メモリは、1 段あたり約 $n/4$ バイト（64 要素ごとに 16 バイト）と、元の添字の表の $4n$ バイトです。圧縮版には、異なる値を並べた配列が加わります。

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

### 分布の列挙

- `frequencies` は、要素のある枝だけを 0、1 の順に下ります。最下段に着いた区間の長さが個数で、値は昇順に並びます。
- `top_k` は、未展開の部分木の要素数が、その中のどの値の個数にとっても上界になることを使います。要素数の大きい順（同じなら、含みうる最小の値が小さい順）に優先度つきキューから取り出して展開し、全ビットが決まった節点を取り出すたびに答えへ加えます。そのとき残りのどの節点も要素数がそれ以下なので、取り出した値が次に個数の多い値です。
- `intersect` は、2 つの区間を同時に下り、どちらかが空になった枝を打ち切ります。

### RangeDistinct

各位置 $i$ について、同じ値が直前に現れた位置 $p_i$（なければ $-1$）を求め、列 $p$ から `WaveletMatrix<int>` を作ります。区間 $[l,r)$ で値が最初に現れる位置は $p_i\lt l$ を満たす $i$ だけなので、`count_lt(l, r, l)` が異なる値の個数です。

## Verify

AtCoder の問題は、CI が公開サンプルで検証します。提出が AC になることまでは確認していません。

- [ABC364 D](https://atcoder.jp/contests/abc364/tasks/abc364_d): `CompressedWaveletMatrix<int>` の `range_freq(0, n, b - d, b + d + 1)` を、距離 `d` の二分探索の中で使う（`tests/verify/wavelet_matrix/abc364_d.test.cpp`）
- [Library Checker Range Kth Smallest](https://judge.yosupo.jp/problem/range_kth_smallest): `kth_smallest_batch`（`tests/verify/wavelet_matrix/range_kth_smallest.test.cpp`）
- [Library Checker Static Range Count Distinct](https://judge.yosupo.jp/problem/static_range_count_distinct): `RangeDistinct` の `count`（`tests/verify/wavelet_matrix/static_range_count_distinct.test.cpp`）
- [Library Checker Static Range Frequency](https://judge.yosupo.jp/problem/static_range_frequency): `count_batch`（`tests/verify/wavelet_matrix/static_range_frequency.test.cpp`）

回帰テストの `tests/wavelet_matrix.cpp` は、直接版（`int`、`long long`、`unsigned long long`）、圧縮版（`int`、`std::string` など）、`RangeDistinct` を、愚直な計算と突き合わせます。値が $-1$、0、1 の長さ 4 以下のすべての列、型の境界の値、空と全要素が同じ列、長さ $2^{18}$ の列を含みます。
