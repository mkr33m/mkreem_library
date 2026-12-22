---
title: DynamicWaveletMatrix
documentation_of: //DataStructure/DynamicWaveletMatrix.hpp
---

## 概要

途中への挿入・削除・書き換えができる整数列 `a`（長さ $N$）について、区間 $[l, r)$ の個数、順位、$k$ 番目の値、前後の値を求めます（動的ウェーブレット行列）。値は `T` の全域（符号付きなら負の値や最小値・最大値も）を座標圧縮なしで扱えます。入る値を事前に知る必要がないので、クエリを先読みできない問題にも使えます。

編集は `insert(i, x)`、`erase(i)`、`set(i, x)`、問い合わせは `count`、`count_lt`、`range_freq`、`kth_smallest` などです。`#include "DataStructure/DynamicWaveletMatrix.hpp"` で使え、C++17 以上の GCC / Clang が必要です。添字は 0 始まり、区間はすべて半開区間 $[l, r)$ です。

### 静的版・集計版との使い分け

列をどう変えるかで選びます。

| 状況 | 使うもの |
| --- | --- |
| 列を変更しない | [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html)（`CompressedWaveletMatrix`、`RangeDistinct` を含む） |
| キー列（`RectangleSum` なら点の座標）は固定で、区間の和や、点と長方形の和を求める。変更するのは重みだけ | [WaveletMatrixSum](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrixSum.hpp.html)、`RectangleSum`（`Dynamic = true` で重みを `add`・`set`） |
| 値の書き換え、挿入、削除で、列の値や長さが変わる | `DynamicWaveletMatrix`（このページ） |

`WaveletMatrixSum` の `set` が変えるのは重みだけで、キーの値、並び、長さは構築時のままです。このクラスの `set` は値そのものを変え、`insert`、`erase` で長さも変わります。ただし、重みや区間の和は持ちません。静的版は各段の先頭からの 1 の個数を $O(1)$ で求められるので、列を変更しないならそちらを使います。

## 使用例

コメントの先頭の値が、その行の出力です。全角かっこの中は説明で、「列は …」だけのコメントは出力ではなく、編集後の列の中身を表します。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/DynamicWaveletMatrix.hpp"

int main() {
    std::vector<int> a = {5, 1, 4, 1, 5, 9, 2, 6};
    DynamicWaveletMatrix<int> wm(a);  // 添字は 0 始まり。区間はすべて半開区間 [l, r)

    // 問い合わせ。列は 5 1 4 1 5 9 2 6
    std::cout << wm.size() << ' ' << wm[5] << '\n';                            // 8 9
    std::cout << wm.count(0, 8, 1) << ' ' << wm.count(2, 8, 1) << '\n';        // 2 1
    std::cout << wm.rank(4, 5) << '\n';                                        // 1（[0, 4) にある 5 の個数）
    std::cout << wm.count_lt(0, 8, 5) << ' ' << wm.count_ge(0, 8, 5) << '\n';  // 4 4（5 未満、5 以上の個数）
    std::cout << wm.range_freq(0, 8, 2, 6) << '\n';                            // 4（2 以上 6 未満は 5, 4, 5, 2）
    std::cout << wm.kth_smallest(0, 8, 3) << ' ' << wm.kth_largest(0, 8, 0) << '\n';  // 4 9（昇順は 1 1 2 4 5 5 6 9）
    std::cout << wm.median(0, 8) << '\n';                                      // 4（偶数個なので小さい方の中央値）
    std::cout << wm.prev_value(0, 8, 5).value_or(-1) << '\n';                  // 4（5 未満の最大値）
    std::cout << wm.next_value(0, 8, 5).value_or(-1) << '\n';                  // 5（5 以上の最小値）
    std::cout << wm.next_value(0, 8, 10).value_or(-1) << '\n';                 // -1（なければ std::nullopt）

    // 編集
    wm.insert(2, 7);                   // 列は 5 1 7 4 1 5 9 2 6
    std::cout << wm.erase(0) << '\n';  // 5（消した値。列は 1 7 4 1 5 9 2 6）
    wm.set(1, -3);                     // 列は 1 -3 4 1 5 9 2 6
    wm.insert(wm.size(), 1000000000);  // 列は 1 -3 4 1 5 9 2 6 1000000000（末尾への追加）
    std::cout << wm.size() << '\n';                                            // 9
    std::cout << wm.kth_smallest(0, 9, 0) << ' ' << wm.kth_largest(0, 9, 0) << '\n';  // -3 1000000000
    std::cout << wm.count(0, 4, 1) << ' ' << wm.count(0, 9, 7) << '\n';        // 2 0（7 は書き換えで消えた）
}
```

## 操作一覧

$N$ は操作前の要素数、$B$ は `T` のビット数（`int` は 32、`long long` は 64）です。

### 構築・編集

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `DynamicWaveletMatrix<T> wm` | 空の列を作る | $O(B)$ |
| `DynamicWaveletMatrix<T> wm(a)`、`wm.build(a)` | `std::vector<T>` の `a` から作る。`build` は今の内容を捨てて置き換える | $O(NB)$（$N$ は `a.size()`） |
| `size()`、`empty()` | 要素数、空か | $O(1)$ |
| `insert(i, x)` | `x` を新しい `a[i]` として挿入し、元の `a[i]` 以降を 1 つ後ろへずらす。$0 \le i \le N$。`insert(size(), x)` は末尾への追加 | 償却 $O(B\log(N+2))$ |
| `erase(i)` | `a[i]` を削除し、その値を返す。後ろの要素は 1 つ前へ詰まる。$0 \le i < N$ | $O(B\log(N+2))$ |
| `set(i, x)` | `a[i]` を `x` に置き換える。長さは変わらない。$0 \le i < N$ | 償却 $O(B\log(N+2))$ |
| `access(i)`、`wm[i]` | `a[i]` を返す（読み取り専用）。$0 \le i < N$ | $O(B\log(N+2))$ |

### 問い合わせ

区間は $0 \le l \le r \le N$ です。どれも列を変更せず、時間は $O(B\log(N+2))$ です。個数を返すものは `int` です。

| 操作 | 戻り値 |
| --- | --- |
| `count(l, r, x)` | `x` に等しい要素の個数 |
| `rank(r, x)` | `count(0, r, x)`。先頭 `r` 個にある `x` の個数 |
| `count_lt(l, r, x)`、`count_le(l, r, x)` | `x` 未満、`x` 以下の要素の個数 |
| `count_gt(l, r, x)`、`count_ge(l, r, x)` | `x` より大きい、`x` 以上の要素の個数 |
| `range_freq(l, r, lo, hi)` | `lo` 以上 `hi` 未満の要素の個数。`lo >= hi` なら 0 |
| `kth_smallest(l, r, k)` | 昇順で `k` 番目（0 始まり）の値（`T`）。同じ値は個数だけ並べる。$0 \le k < r-l$ |
| `kth_largest(l, r, k)` | 降順で `k` 番目の値（`T`）。`k = 0` が最大値。$0 \le k < r-l$ |
| `median(l, r)` | 昇順で $\lfloor (r-l-1)/2 \rfloor$ 番目の値（`T`）。偶数個なら小さい方。$l < r$ |
| `prev_value(l, r, x)` | `x` 未満の最大値（`std::optional<T>`）。なければ `std::nullopt` |
| `next_value(l, r, x)` | `x` 以上の最小値（`std::optional<T>`）。なければ `std::nullopt` |

## 制約・計算量・注意点

- **型と値**: `T` は `bool` を除く 64 bit 以下の整数型です。ほかの型は `static_assert` で弾かれます。符号付きの負の値も、`T` の最小値・最大値も扱えます。要素数は `int` に収まる必要があります。
- **前提条件**: 添字、区間、`k` の範囲は `assert` で検査し、例外は使いません。`NDEBUG` を定義すると検査されません。空区間 `l == r` は、個数を返す問い合わせでは 0、`prev_value`、`next_value` では `std::nullopt` を返します。`kth_smallest`、`kth_largest`、`median` は 1 個以上の区間だけで使えます。
- **計算量**: 構築は $O(NB)$、そのほかの操作は $O(B\log(N+2))$ です。`insert`、`set` は、節点を入れる `std::vector` の伸長を含めた償却計算量です。
- **段数は $B$ で固定**: 静的版は構築時の値の範囲（圧縮版は値の種類数）に合わせて段数を減らしますが、このクラスはあとから入る値を知らないので、常に $B$ 段です。値が収まるなら `long long` より `int` にすると、段数が半分になります。
- **定数の段**: ある段のビットが全要素で同じ（すべて 0 かすべて 1）なら、その段の先頭からの 1 の個数は $O(1)$ で求まります。たとえば `int` に 0 以上 $2^{30}$ 未満の値だけを入れると、上位 2 段がこれに当たります。ただし `access`、`insert`、`erase` は毎段、木をたどります。
- **領域**: 空間は、過去最大の要素数を $N$ として $O(NB)$ です。`erase` で空いた節点は以降の `insert` などで再利用しますが、確保した領域はオブジェクトを破棄するまで解放されません。
- **`range_freq` の上端**: `hi` は含まないので、`T` の最大値は数えられません。最大値まで含めるときは `count_ge(l, r, lo)` を使います。
- **前後の値**: `prev_value` は `x` 未満、`next_value` は `x` 以上です。「`x` 以下の最大値」は、`k = count_le(l, r, x)` として `k > 0` のとき `kth_smallest(l, r, k - 1)`、「`x` より大きい最小値」は `k < r - l` のとき `kth_smallest(l, r, k)` です。
- **読み取り専用の `[]`**: `wm[i]` は値を返すだけなので、`wm[i] = x` とは書けません。書き換えは `set(i, x)` です。
- **静的版にある機能**: `select`、`min`、`max`、`floor_value`、`higher_value`、`*_batch`、XOR 系、`top_k`、`frequencies`、`intersect`、3 引数の `range_freq`、整数以外を扱える圧縮版はありません。`min`、`max` は `kth_smallest(l, r, 0)`、`kth_largest(l, r, 0)` で求まります。

## アルゴリズム

ウェーブレット行列は、各値を上位ビットから $B$ 段に分けて持ちます。$d$ 段目（0 始まり）には、その段の並びで各要素の上位から $d$ 番目のビットを書き並べます。次の段の並びは、その段で 0 の要素を先に、1 の要素を後に、それぞれ元の順序を保って並べ替えたものです。区間 $[l, r)$ は、各段で先頭から数えた 1 の個数を使って次の段の区間に写せるので、個数、順位、$k$ 番目は、段数に比例する回数の 1 の個数の計算で求まります。符号付き整数は、最上位ビットを反転して符号なしと同じ大小関係にしてから分けます。

静的版は各段をビット配列で持ちます。このクラスは各段のビット列を、葉に最大 256 bit（`std::uint64_t` が 4 個）を持つ AVL 木で持ちます。各節点は部分木の長さと 1 の個数を持ち、先頭からの 1 の個数は、根から葉へ降りながら足し、葉の中は popcount で数えます。

- `insert(i, x)`: 各段で位置 $i$ に、`x` のその段のビット $b$ を挿入し、次の段の位置を求めます。$b = 1$ なら（その段の 0 の個数）+（位置 $i$ より前の 1 の個数）、$b = 0$ なら（位置 $i$ より前の 0 の個数）です。
- `erase(i)`: 各段で位置 $i$ のビットを読んで取り除き、同じ式で次の段の位置を求めます。読んだビットを上位から並べると、削除した値になります。
- `set(i, x)`: 旧値の削除と新値の挿入を、1 回の走査にまとめます。旧値と新値で最初に異なるビットの段までは、同じ位置のビットを書き換えるだけで、木の形は変わりません。
- 満杯の葉への挿入は、葉を 128 bit ずつの 2 枚に分けます。削除で、同じ親を持つ 2 枚の葉の合計が 192 bit 以下になると 1 枚にまとめ、空になった葉は取り除きます。取り除いた節点は、あとの挿入で再利用します。
- 構築は、列を均等に分けた木を段ごとに作り、次の段へ安定に振り分けるので $O(NB)$ です。

## Verify

- [Library Checker Point Set Range Frequency](https://judge.yosupo.jp/problem/point_set_range_frequency): `set` と `count`（`tests/verify/wavelet_matrix/point_set_range_frequency.test.cpp`）

回帰テストの `tests/dynamic_wavelet_matrix.cpp` は、`int` と `unsigned long long` で、最小値・最大値・小さな値・乱数を先頭・中央・末尾へ挿入し、削除や書き換えを繰り返しながら、各時点の問い合わせの結果を、`std::vector` を並べ替えて求めた値と突き合わせます。一括構築、全要素が同じ列、空列への再構築、空の列への挿入も確認します。
