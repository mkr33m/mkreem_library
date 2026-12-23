---
title: Inversion
documentation_of: //Algorithm/Inversion.hpp
---

## 概要

数列の転倒数（$i < j$ かつ $a_i > a_j$ となる組の個数）に関する計算をまとめたものです。必要なものを選んでください。

- 転倒数だけなら `inversion_count`。
- 各要素について、自分より前の大きい要素の数、後ろの小さい要素の数が欲しいなら `inversion_counts`。
- 先頭の要素を末尾へ回す操作を繰り返したときの、すべての回転の転倒数なら `rotation_inversions`。
- 列 `a` を列 `b` に並べ替える隣接スワップの最小回数なら `min_adjacent_swaps`。

同じ値の組は転倒に数えません（狭義の $a_i > a_j$ だけです）。値は座標圧縮してから [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) で数えます。圧縮には [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) の `compress` を使うので、値の大きさや負の値を気にする必要はありません。

## 使用例

```cpp
#include <cassert>
#include <string>
#include <vector>
#include "Algorithm/Inversion.hpp"

int main() {
    std::vector<int> a{3, 1, 2};
    assert(inversion_count(a) == 2);  // (3,1), (3,2)

    // 各位置を「右端」「左端」とする転倒の個数
    auto c = inversion_counts(a);
    assert((c.greater_left == std::vector<int>{0, 1, 1}));   // 左にある、自分より大きい要素の数
    assert((c.smaller_right == std::vector<int>{2, 0, 0}));  // 右にある、自分より小さい要素の数
    assert(c.total == 2);

    // 左に 1 つずつ回した列: 3 1 2 / 1 2 3 / 2 3 1
    assert((rotation_inversions(a) == std::vector<long long>{2, 0, 2}));

    // 同じ値は転倒ではない
    assert(inversion_count(std::vector<int>{2, 2, 1}) == 2);

    // a を b に並べ替える隣接スワップの最小回数。同じ値は出現順に対応させる
    assert(min_adjacent_swaps(std::vector<int>{1, 2, 3}, std::vector<int>{3, 2, 1}) == 3);
    assert(min_adjacent_swaps(std::string("aab"), std::string("baa")) == 2);
    // 多重集合が一致しなければ -1
    assert(min_adjacent_swaps(std::vector<int>{1, 1, 2}, std::vector<int>{1, 2, 2}) == -1);
}
```

## 操作表

`N` は列の長さです。

| 関数 | 返り値 | 内容 | 時間 |
| --- | --- | --- | --- |
| `inversion_count(a)` | `long long` | 転倒数 | $O(N \log N)$ |
| `inversion_counts(a)` | `InversionCounts` | 位置ごとの転倒数と総数 | $O(N \log N)$ |
| `rotation_inversions(a)` | `std::vector<long long>` | 各回転の転倒数 | $O(N \log N)$ |
| `min_adjacent_swaps(a, b)` | `long long` | 隣接スワップの最小回数。不可能なら $-1$ | $O(N \log N)$ |

### InversionCounts

| メンバ | 型 | 意味 |
| --- | --- | --- |
| `greater_left[i]` | `int` | $j < i$ かつ $a_j > a_i$ となる $j$ の個数（$i$ を右端とする転倒） |
| `smaller_right[i]` | `int` | $j > i$ かつ $a_j < a_i$ となる $j$ の個数（$i$ を左端とする転倒） |
| `total` | `long long` | 転倒数の総数。`greater_left` の総和で、`smaller_right` の総和とも等しい |

### rotation_inversions

`rotation_inversions(a)[i]` は、列 $a_i, a_{i+1}, \dots, a_{N-1}, a_0, \dots, a_{i-1}$（左へ $i$ 回回した列）の転倒数です。`[0]` は `a` 自身の転倒数です。先頭の要素 $x$ を末尾へ移すと、転倒数は「$x$ より大きい要素の数」だけ増え、「$x$ より小さい要素の数」だけ減ります。この差分を使い、回転ごとに数え直さずに済ませています。ABC190 F はこの形です。

### min_adjacent_swaps

- `a` と `b` は同じ型のコンテナ（`std::vector`, `std::string` など）で、`size()`, `value_type`, 範囲 for が使えるものです。型が違うと引数の推論に失敗するので、`std::string("baa")` のように型を揃えてください。
- 同じ値は `a` の出現順に `b` の出現順へ対応させます。これが隣接スワップ回数を最小にする対応で、回数は対応させた順列の転倒数です。
- 長さが違う、または多重集合が一致しない場合は $-1$ を返します。両方が空なら $0$ です。
- 値の比較は `operator<` で行います。

## 入力の要件

- 引数は `std::vector<T>` です。`T` は `<` で比較できる型で、`long long` や `std::string` なども使えます。`inversion_count`, `inversion_counts`, `rotation_inversions` は `T = int` で値が $[0, N)$ に収まるときだけ圧縮を省略します。
- 要素数は `int` に収まる必要があります。
- 空の列では、転倒数は $0$、`inversion_counts` と `rotation_inversions` は空の結果です。
- 整列済みの列は、`inversion_count` が計算せずに $0$ を返します。
- 転倒数の最大値は $N(N-1)/2$ なので、$N < 2^{31}$ なら `long long` に収まります。`greater_left` と `smaller_right` は 1 要素あたり $N - 1$ 以下の `int` です。

## 計算量

時間は、圧縮に $O(N \log N)$、Fenwick tree での数え上げに $O(N \log N)$ で、全体で $O(N \log N)$ です。追加メモリは $O(N)$ です。`inversion_counts` と `rotation_inversions` は、値ごとの個数を数える配列を追加で持ちます。
