---
title: MonotonicStack
documentation_of: //Algorithm/MonotonicStack.hpp
---

## 概要

単調スタックでできる 2 種類の計算を、すべて $O(n)$ で行います。

- 各位置の左右で、最初に現れる自分より小さい（大きい）要素の位置。`prev_smaller`, `next_smaller`, `prev_greater`, `next_greater`。
- 各要素が、区間の最小（最大）になる部分列の個数と、全部分列の最小（最大）の総和。`subarray_min_counts`, `subarray_max_counts`, `subarray_min_sum`, `subarray_max_sum`。比較関数を指定する一般形は `subarray_extreme_counts`。

ヒストグラム内の最大長方形のように「自分が最大（最小）である範囲」を使う問題にも使えます。長方形そのものを求めるなら [LargestRectangle](https://mkr33m.github.io/mkreem_library/Algorithm/LargestRectangle.hpp.html) もあります。添字は 0-indexed です。

## 使用例

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/MonotonicStack.hpp"

int main() {
    std::vector<int> a{3, 1, 4, 1, 5};

    // 左側で最初に現れる、a[j] < a[i] の j。なければ -1
    assert((prev_smaller(a) == std::vector<int>{-1, -1, 1, -1, 3}));
    // 右側で最初に現れる、a[j] < a[i] の j。なければ a.size()
    assert((next_smaller(a) == std::vector<int>{1, 5, 3, 5, 5}));
    assert((prev_greater(a) == std::vector<int>{-1, 0, -1, 2, -1}));
    assert((next_greater(a) == std::vector<int>{2, 2, 4, 4, 5}));

    // strict = false なら「等しいものも止まる」（以下・以上）
    assert((prev_smaller(a, false) == std::vector<int>{-1, -1, 1, 1, 3}));
    assert((next_smaller(a, false) == std::vector<int>{1, 3, 3, 5, 5}));

    // 各要素が最小になる部分列の個数。最小が複数あるときは、既定では最も左の要素に数える
    assert((subarray_min_counts(a) == std::vector<long long>{1, 8, 1, 4, 1}));
    assert((subarray_min_counts(a, false) == std::vector<long long>{1, 4, 1, 8, 1}));  // 最も右
    assert((subarray_max_counts(a) == std::vector<long long>{2, 1, 6, 1, 5}));

    // 全部分列の最小の総和、最大の総和
    assert(subarray_min_sum(a) == 24);
    assert(subarray_max_sum(a) == 57);
    // 値が大きいときは桁数の広い型を指定する
    // 10^18 が 10 個: 総和は 55 * 10^18 で long long を超える
    assert(subarray_max_sum<__int128>(std::vector<long long>(10, 1000000000000000000LL)) ==
           __int128(55) * 1000000000000000000LL);
}
```

## 操作表

`a` は `size()` と `operator[]` が使える容器（`std::vector`, `std::array`, `std::string`, `std::deque` など）です。生配列は渡せません。要素は `<` と `>` で比較できる型にします。`n` は要素数です。

### 隣接する要素の位置

返り値はすべて長さ $n$ の `std::vector<int>` です。見つからないとき、`prev_*` は $-1$、`next_*` は $n$ です。

| 関数 | `strict = true`（既定） | `strict = false` |
| --- | --- | --- |
| `prev_smaller(a, strict)` | $a_j < a_i$ となる最大の $j < i$ | $a_j \le a_i$ となる最大の $j < i$ |
| `next_smaller(a, strict)` | $a_j < a_i$ となる最小の $j > i$ | $a_j \le a_i$ となる最小の $j > i$ |
| `prev_greater(a, strict)` | $a_j > a_i$ となる最大の $j < i$ | $a_j \ge a_i$ となる最大の $j < i$ |
| `next_greater(a, strict)` | $a_j > a_i$ となる最小の $j > i$ | $a_j \ge a_i$ となる最小の $j > i$ |

$l$ = `prev_smaller(a)[i]`、$r$ = `next_smaller(a)[i]` とすると、$a_i$ は両端を除く区間 $(l, r)$ の最小値で、その幅は $r - l - 1$ です（区間内に $a_i$ と等しい値があってもかまいません）。

### 部分列への寄与

| 関数 | 返り値 | 内容 |
| --- | --- | --- |
| `subarray_min_counts(a, leftmost = true)` | `std::vector<long long>` | 最小値を取る要素が $i$ になる部分列 $[l, r]$ の個数 |
| `subarray_max_counts(a, leftmost = true)` | `std::vector<long long>` | 最大値について同じ |
| `subarray_extreme_counts(a, better, leftmost = true)` | `std::vector<long long>` | 一般形。`better(x, y)` が真なら $x$ が $y$ より優先される（最小なら `std::less<>`、最大なら `std::greater<>`） |
| `subarray_min_sum<Sum>(a)` | `Sum`（既定は `long long`） | 全部分列の最小値の総和 |
| `subarray_max_sum<Sum>(a)` | `Sum`（既定は `long long`） | 全部分列の最大値の総和 |

- 部分列は空でないものだけを数え、全体の個数は $n(n+1)/2$ です。返り値の総和は常にこの値になります。
- 最小（最大）を取る要素が複数あるとき、`leftmost = true` は最も左の要素に、`false` は最も右の要素に、その部分列を割り当てます。ちょうど 1 つの要素に数えるための規則で、総和は変わりません。
- 総和は $\sum_i a_i \cdot \mathrm{counts}_i$ を `Sum` で計算します。値の最大を $A$ とすると、絶対値は $A \cdot n(n+1)/2$ まで大きくなるため、$A = 10^9$、$n = 2 \times 10^5$ ではすでに `long long` に収まりません。`__int128` や mod 用の型（`Sum(long long)` で構築でき、加算・乗算ができるもの）を指定してください。
- 負の値でも使えます。

### 同じ値があるときの使い分け

最小になる位置が複数ある部分列を 1 度だけ数えたいなら、片側だけを等号付きにします。たとえば最も左の最小に割り当てるなら、左を `prev_smaller(a, false)`、右を `next_smaller(a, true)` にします。個数は $(i - l)(r - i)$ で、`subarray_min_counts(a)` と一致します。個数だけなら `subarray_min_counts` を呼ぶほうが簡単です。

## 計算量

すべて時間 $O(n)$、追加メモリ $O(n)$ です。比較関数の呼び出しは $O(n)$ 回です。空の列では、位置と個数は空、総和は $0$ です。

## 例: 左側の最大を使う DP

`prev_greater` の結果を $p_i$ とすると、$\mathrm{dp}_{i+1} = \sum_{j \le i} \max(h_j, \dots, h_i)$ は $\mathrm{dp}_{i+1} = \mathrm{dp}_{p_i + 1} + (i - p_i) \cdot h_i$（$\mathrm{dp}_0 = 0$）で求まります。$j$ が $p_i$ より右なら最大値は $h_i$、$p_i$ 以左なら最大値は $\max(h_j, \dots, h_{p_i})$ になるためです。ABC359 E の検証コードがこの形です。
