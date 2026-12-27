---
title: PrefixSum
documentation_of: //DataStructure/PrefixSum.hpp
---

## 概要

更新のない列に対して、半開区間 $[l,r)$ の和を $O(1)$ で返します。区間の範囲外を切り捨てる `sum_clipped`、列を無限に繰り返したものとみなす `sum_periodic`、係数が等差数列になる重み付き和 `weighted_sum`、非負列の二分探索 `prefix_lower_bound` も使えます。区間の排他的論理和は `PrefixXor` です。添字は $0$ 始まり、C++17 以降で使えます。

| 型 | できること |
| --- | --- |
| `PrefixSum<T>` | 区間和、全体の和、接頭辞和、範囲外の切り捨て、周期的な区間和、累積和の二分探索 |
| `WeightedPrefixSum<T>`（`PrefixSum<T, true>`） | 上に加えて、区間の各要素に等差数列の係数を掛けた和 |
| `PrefixXor<T>` | 区間の排他的論理和 |

## 使い分け

更新の有無と、知りたい量で選びます。

| 状況 | 使うもの |
| --- | --- |
| 更新なしで区間和 | `PrefixSum`（このページ） |
| 一点加算と区間和 | [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) |
| 区間加算を先にすべて済ませ、最後に各点の値を読む | [Imos](https://mkr33m.github.io/mkreem_library/DataStructure/Imos.hpp.html) |
| 区間加算と区間和が混ざる | [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) の `RangeAddFenwick` |
| 和以外の演算（最大・最小・合成）を、更新しながら | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |
| 更新なしの区間最小値・最大値 | [SparseTable](https://mkr33m.github.io/mkreem_library/DataStructure/SparseTable.hpp.html) |
| 二次元の長方形の和 | [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) |

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/PrefixSum.hpp"

int main() {
    std::vector<int> a{3, 1, 4, 1, 5};
    PrefixSum<long long> ps(a);                      // 要素は int でも、和は long long

    std::cout << ps.sum(1, 4) << '\n';               // 6   (1 + 4 + 1)
    std::cout << ps.prefix(3) << '\n';               // 8   ([0, 3) の和)
    std::cout << ps.total() << '\n';                 // 14
    std::cout << ps.sum(2, 2) << '\n';               // 0   (空区間)
    std::cout << ps.sum_clipped(-2, 3) << '\n';      // 8   ([0, 3) だけが対象)
    std::cout << ps.sum_clipped(3, 100) << '\n';     // 6   ([3, 5) だけが対象)
    std::cout << ps.sum_periodic(3, 12) << '\n';     // 24  (添字 3..11 を mod 5 で畳んだ和)
    std::cout << ps.sum_periodic(-3, 2) << '\n';     // 14  (添字 -3..1 は mod 5 で 2,3,4,0,1)

    // 非負の列なら、接頭辞和が x 以上になる最小の添字を二分探索できる
    std::cout << ps.prefix_lower_bound(8) << '\n';   // 2   (prefix(3) = 8)
    std::cout << ps.prefix_lower_bound(9) << '\n';   // 3   (prefix(4) = 9)
    std::cout << ps.prefix_lower_bound(100) << '\n'; // 5   (なければ size())

    // 重み付き和: a[i] の係数は first + (i - l) * step
    WeightedPrefixSum<long long> w(a);
    std::cout << w.weighted_sum(1, 4) << '\n';           // 12  (係数 1, 2, 3 → 1 + 8 + 3)
    std::cout << w.weighted_sum(1, 4, 0, 1) << '\n';     // 6   (係数 0, 1, 2 → 0 + 4 + 2)
    std::cout << w.weighted_sum(1, 4, 3, -1) << '\n';    // 12  (係数 3, 2, 1 → 3 + 8 + 1)

    // 区間の排他的論理和
    PrefixXor<int> px(a);
    std::cout << px.prod(0, 3) << '\n';              // 6   (3 ^ 1 ^ 4)
    std::cout << px.prod(1, 4) << '\n';              // 4   (1 ^ 4 ^ 1)
}
```

型の指定は次のとおりです。

- `PrefixSum ps(a);` のように `T` を省くと、`std::vector<T>` の `T` が採用されます。`std::vector<int>` なら `PrefixSum<int>` になり、和も `int` で返します。和が $2^{31}$ 以上になりうるときは、上の例のように `PrefixSum<long long>` と書いてください。
- `std::vector<bool>` を渡して `T` を省くと `PrefixSum<int>` になります。`bool` の和ではなく、真の個数を数えられます。
- `WeightedPrefixSum` は型の推論に対応していません。`WeightedPrefixSum<long long> w(a);` のように `T` を書くか、既定の `long long` なら `WeightedPrefixSum<> w(a);` と書きます。
- `PrefixSum<T>` のコンストラクタと `build` は、`std::vector<V>` の `V` が `T` と違ってもかまいません。各要素を内部の計算用の型へ変換して足します。`PrefixSum<long long> ps(std::vector<int>{...})` のように、`int` の列を `long long` で合計できます。
- `PrefixXor` は `std::vector<T>` を受け取り、`T` を推論できます。`T` には `^` が使える整数型を使います。

## 操作早見表

$N$ は列の長さ、添字は $0$ 始まり、区間は半開 $[l,r)$ です。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `PrefixSum()` | 長さ $0$ の列を作ります。 | $O(1)$ |
| `PrefixSum(a)` / `build(a)` | `std::vector` の内容で作り直します。 | $O(N+1)$ |
| `size()` / `empty()` | 長さ、長さが $0$ かどうかを返します。 | $O(1)$ |
| `total()` | 全体の和を返します。空なら $0$ です。 | $O(1)$ |
| `prefix(r)` | $[0,r)$ の和を返します。$0\le r\le N$ です。 | $O(1)$ |
| `sum(l, r)` | $[l,r)$ の和を返します。$0\le l\le r\le N$ です。空区間は $0$ です。 | $O(1)$ |
| `sum_clipped(l, r)` | $[l,r)$ のうち $[0,N)$ に入る部分の和を返します。$l\le r$ なら、負の座標や $N$ を超える座標でもかまいません。 | $O(1)$ |
| `sum_periodic(l, r)` | 添字 $i$ の値が $a_{i \bmod N}$ である無限列の $[l,r)$ の和を返します。$l\le r$ なら、座標は負でもかまいません。 | $O(1)$ |
| `weighted_sum(l, r, first, step)` | $\sum_{i=l}^{r-1}(\mathrm{first}+(i-l)\,\mathrm{step})\,a_i$ を返します。既定は `first = 1`、`step = 1` です。`WeightedPrefixSum` のみです。 | $O(1)$ |
| `prefix_lower_bound(x)` | `prefix(i + 1) >= x` となる最小の `i` を返します。なければ `size()` です。 | $O(\log(N+1))$ |
| `PrefixXor::prod(l, r)` | $[l,r)$ の排他的論理和を返します。$0\le l\le r\le N$ です。 | $O(1)$ |

## 注意点

- 区間は半開です。`sum(l, r)` は $a_l,\dots,a_{r-1}$ の和で、`r` を含めません。`prefix(r)` は `sum(0, r)` と同じです。範囲外の `l`、`r`、`l > r` は `assert` で検査します。`NDEBUG` を定義すると検査を省くので、前提に違反した呼び出しだけ動作を保証しません。
- `sum_clipped` は範囲外を $0$ として扱います。`l > r` は検査され、`sum_clipped(5, 2)` のような呼び出しは `assert` に失敗します。
- `sum_periodic` は、区間を完全な周回と残り高々 $2$ 区間に分けて求めます。周回数は $\lfloor (r-l)/N\rfloor$ で、和に周回数を掛けます。座標が `long long` の全域に及ぶときも区間の長さを符号なしで扱うので、$r-l$ がオーバーフローしません。列が空（$N=0$）のとき、`l == r` は $0$ を返しますが、`l < r` は `assert` で検査されます。
- 計算は、組み込みの整数型では符号なしの型で行い、最後に `T` へ変換します。途中で符号付きオーバーフローによる未定義動作は起こりません。ただし結果が `T` に収まらないとき、値は保証しません（GCC と Clang では $2^{\text{bit 数}}$ を法とした値になります）。`T` の範囲に収まるように型を選んでください。周回数が大きい `sum_periodic` は、`long long` でも収まらないことがあります。そのときは `PrefixSum<__int128>` を使います（GCC と Clang）。
- `int` や `short` の `T` も、内部では `unsigned` 以上の幅で足します。`T` が整数型でない（modint など）ときは、`T` 自身の演算で足します。
- `weighted_sum` の係数は、区間の左端 `l` で `first`、右へ進むごとに `step` ずつ変わります。既定の `first = 1`、`step = 1` では係数が $1,2,3,\dots$ で、$0$ から始まるわけではありません。添字 $i$ そのものを掛けたいときは、`weighted_sum(l, r, l, 1)` とします。係数が $0,1,2,\dots$ なら `first = 0` です。`step` が負でもかまいません。
- `weighted_sum` の区間が空（`l == r`）なら $0$ です。空の `WeightedPrefixSum<>` に `weighted_sum(0, 0)` を呼んでもかまいません。`PrefixSum<T>`（重みなし）で呼ぶと `static_assert` でコンパイルエラーになります。
- `WeightedPrefixSum` は、累積和に加えて「添字 × 値」の累積和も持つので、メモリは約 $2$ 倍です。重みが不要なら `PrefixSum` を使います。
- `prefix_lower_bound(x)` は、列がすべて非負で、すべての接頭辞和が `T` に収まることを前提にします。この前提を満たさない（負の要素がある、和が溢れるなど）と結果は保証しません。返す `i` は「$[0,i]$ の和が初めて $x$ 以上になる要素の添字」です。`x` が最初の要素以下なら、`prefix(0) = 0` があっても $0$ を返します。`x` が全体の和を超えるときと、列が空のときは `size()` を返します。
- 要素数は `int` の範囲に収まる必要があります。`build` は `assert` で検査します。
- `build` は既存の内容を置き換えます。長さが変わってもかまいません。
- `PrefixXor` に区間和などはありません。`size()` と `prod(l, r)` だけです。空区間は $0$ です。

## 計算量

構築は $O(N+1)$ 時間で、空間は $O(N+1)$ です（`WeightedPrefixSum` は約 $2$ 倍）。`sum`、`prefix`、`total`、`sum_clipped`、`sum_periodic`、`weighted_sum`、`PrefixXor::prod` は $O(1)$ 時間です。`prefix_lower_bound` は二分探索で $O(\log(N+1))$ 時間です。

## Verify

- 区間和: Library Checker Static Range Sum（`tests/verify/contest_array/static_range_sum.test.cpp`）
- 回帰テスト `tests/contest_array.cpp`: 全探索と、`sum_clipped`、`sum_periodic`、`weighted_sum`、`prefix_lower_bound`、`PrefixXor`、空の列、`vector<bool>` の推論を照合します。
