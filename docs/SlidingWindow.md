---
title: SlidingWindow
documentation_of: //Algorithm/SlidingWindow.hpp
---

## 概要

長さ $k$ の連続する区間（窓）をずらしながら、各窓の最小値・最大値、またはそれが現れる位置を求めます。窓は $[i, i+k)$（$i=0,1,\dots,N-k$）で、結果の長さは $N-k+1$ です。全体で $O(N)$ です。

| 欲しいもの | 使う関数 |
| --- | --- |
| 各窓の最小値 / 最大値 | `sliding_min(a, k)` / `sliding_max(a, k)` |
| 各窓の最小値 / 最大値の添字 | `sliding_argmin(a, k, leftmost)` / `sliding_argmax(a, k, leftmost)` |

窓の幅が変わる、窓の端が任意に動くなど固定幅でない場合は、[SparseTable](https://mkr33m.github.io/mkreem_library/DataStructure/SparseTable.hpp.html)（静的な区間最小）や [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) を使います。C++17 以降で使えます。

## 使用例

```cpp
#include <vector>
#include "Algorithm/SlidingWindow.hpp"

int main() {
    std::vector<int> a = {5, 2, 8, 2, 7, 1};

    // 窓は [0,3), [1,4), [2,5), [3,6)
    std::vector<int> mn = sliding_min(a, 3);                 // {2, 2, 2, 1}
    std::vector<int> mx = sliding_max(a, 3);                 // {8, 8, 8, 7}

    // 添字。最小値が同じ値で複数あるときの選び方を leftmost で決める
    std::vector<int> left = sliding_argmin(a, 3);            // {1, 1, 3, 5}（最も左）
    std::vector<int> right = sliding_argmin(a, 3, false);    // {1, 3, 3, 5}（最も右）
    std::vector<int> big = sliding_argmax(a, 3);             // {2, 2, 2, 4}

    // k が配列の長さより大きければ空
    std::vector<int> none = sliding_min(a, 7);               // {}

    (void)mn; (void)mx; (void)left; (void)right; (void)big; (void)none;
}
```

2 つ目の窓 $[1,4)$ は `{2, 8, 2}` で最小値 $2$ が添字 $1$ と $3$ にあります。`leftmost = true`（既定）なら $1$、`false` なら $3$ を返します。

## 操作早見表

$N$ は配列の長さです。

| 関数 | 戻り値 | 仕様 |
| --- | --- | --- |
| `sliding_min(a, k)` | `std::vector<A::value_type>` | 各窓の最小値 |
| `sliding_max(a, k)` | `std::vector<A::value_type>` | 各窓の最大値 |
| `sliding_argmin(a, k, leftmost = true)` | `std::vector<int>` | 各窓の最小値の添字（`a` の先頭からの位置） |
| `sliding_argmax(a, k, leftmost = true)` | `std::vector<int>` | 各窓の最大値の添字 |

どれも時間 $O(N)$ です。添字版は、整数型の列で $k \ge 2$ なら出力を除く補助領域が $O(1)$、それ以外では $\min(N,2k)$ 個の `int` を使います（詳細は下の「仕様と注意」）。

## 仕様と注意

- `a` は `size()`、`operator[]`、`begin()` / `end()`、`value_type` を持つ列（`std::vector`、`std::array`、`std::string`、`std::deque` など）です。組み込み配列は渡せません。要素の比較には `operator<` と `operator>` を使います（それぞれ `std::less<>` と `std::greater<>`）。
- `k >= 1` が必要です（`assert`）。`k > N` のときは空の `std::vector` を返します。空の配列も同様です。`k == N` なら結果の長さは $1$ です。
- 長さは `int` の範囲に収まる必要があります（`assert`）。
- **同値の扱い**: `sliding_min` / `sliding_max` は値だけを返すので、同値の選び方は結果に影響しません。`sliding_argmin` / `sliding_argmax` は、同じ最小値（最大値）が窓に複数あるとき、`leftmost = true` で最も左、`false` で最も右の添字を返します。窓が右へ進むと、`false` のほうは同値の新しい要素に添字が移ります。
- 戻り値の添字は窓内の相対位置ではなく、`a` 全体での添字です。窓 $i$ の結果は `result[i]` です。
- **実装（添字版）**: `k > N` なら空、`k = 1` なら要素の型にかかわらず `0, 1, …, N-1` を返します。`k >= 2` では次の 2 通りに分かれます。
  - 要素の型 `A::value_type` が `bool` 以外の整数型で、`a[k]` の型（`const` や参照を除いたもの）が `value_type` と同じとき: 配列を長さ $k$ のブロックに区切り、各ブロックについて接尾辞の最小（最大）位置を結果の配列に仮置きし、次のブロックの接頭辞の位置と比べて窓の答えを決めます。時間 $O(N)$、出力を除く補助領域は $O(1)$ です。`std::vector<int>`、`std::vector<long long>`、`std::string`、`std::deque<unsigned>` などが該当します。
  - それ以外（浮動小数点数、`bool`、`std::vector<bool>`、`std::string` を要素とする列、`a[k]` が `value_type` 以外のプロキシ型を返す列など）: 単調な双方向キュー（候補の添字を値の順に保持）を使います。各添字は高々 $1$ 回入り、$1$ 回出るので $O(N)$ で、キューの領域は $\min(N,2k)$ 個の `int` です。

  どちらも同値のときの左右の選び方（`leftmost`）と、`NaN` を含む場合の比較順は変わりません。
- **実装（値版）**: 値だけを返す `sliding_min` / `sliding_max` で要素が算術型（`bool` を除く）のときは、長さ $k$ のブロックごとの接頭辞と接尾辞の最小・最大を使い、キューなしで $O(N)$ にします（追加領域は $O(k)$）。それ以外はキューを使います。結果は同じです。
- 浮動小数点数に `NaN` があると、全順序にならないため結果は不定です。

## Verify

- ABC352 D「Permutation Subsequence」: 値 $1,\dots,N$ の位置を並べた列に `sliding_min` と `sliding_max` を使い、幅 $K$ の窓の最大と最小の差の最小を求めます（`tests/verify/array_tools/abc352_d.test.cpp`）。値版の検証であり、添字版の検証ではありません。
- 回帰テスト: `tests/array_tools.cpp`（全窓の素朴な探索との比較、同値がある場合の `leftmost`、$k=1$、$k=N$、$k>N$、昇順列と長い列）。
- 添字版の回帰テスト: `tests/perf_SlidingWindow.cpp`。値が $\{-1,0,1\}$ の長さ $8$ 以下の全列と全ての $k$ を全探索の結果と比べます。ほかに、`long long` の極値だけの長い列、全要素が同じ列（`leftmost` の両方）、`NaN` を含む `double`、比較順が変換前後で逆になるプロキシ型、`std::deque<unsigned>`、`std::array<double, 6>`（$\pm 0$）、`std::vector<bool>`、`std::string`、`std::vector<std::string>` を確認します。
