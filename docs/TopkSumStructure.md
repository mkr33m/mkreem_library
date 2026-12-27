---
title: TopkSumStructure
documentation_of: //DataStructure/TopkSumStructure.hpp
---

## 概要

多重集合の要素のうち、大きい方（または小さい方）から $k$ 個の和を、更新のたびに求めます。更新の種類に合わせて、下の型を使い分けます。`#include "DataStructure/TopkSumStructure.hpp"` だけで、すべての型が使えます。C++17 以上が必要です。

| やりたいこと | 使う型 |
| --- | --- |
| 値の追加・削除・置換をしながら、大きい方（小さい方）から $k$ 個の和を求める。$k$ も途中で変えられる | `MaxTopkSum<T, Sum>`（`MinTopkSum<T, Sum>`） |
| 配列の添字を指定して値を更新（`set`、`add`）するたびに、大きい方（小さい方）から $k$ 個の和を求める | `IndexedMaxTopkSum<T, Sum>`（`IndexedMinTopkSum<T, Sum>`） |
| 追加だけで $k$ が固定。各時点の $k$ 番目の値や和を求める | `StaticMaxTopkSum<T, Sum>`（`StaticMinTopkSum<T, Sum>`） |
| 追加・削除する多重集合の中央値と、中央値からの絶対偏差の和を求める | `MedianSum<T, Sum>` |
| 入りうる値が先にすべて分かる。クエリごとに $k$ を変える、順位の区間や値の範囲の和を求める、ある値からの絶対偏差の和や中央値を求める、同じ値をまとめて追加・削除する | `CompressedTopkSum<T, Sum>` |

Max は大きい方、Min は小さい方から選び、ほかの API は同じです。`T` は要素の型、`Sum` は和の型で、省略すると `T` です。要素の和が `T` に収まらないときは、`Sum` に `long long` などを指定します（後述の「和の型」）。添字と順位は 0 始まりです。

従来の `TopkSumStructure<T, Compare, RCompare>` は、`MinTopkSum`、`MaxTopkSum` の実体で、そのまま使えます。`TopkSumStructure<T>` は `MinTopkSum<T>` と同じ型です。`Compare`、`RCompare` を渡すと独自の順序で選べます。なお `MinTopkSum`、`MaxTopkSum` の第 2 引数は `Sum` で、`TopkSumStructure` の第 2 引数（`Compare`）とは別です。

## 使用例

### 追加・削除・置換（MaxTopkSum）

```cpp
#include <iostream>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    std::cout << std::boolalpha;
    MaxTopkSum<int, long long> top(2);  // 大きい方から 2 個の和
    top.insert(3);
    top.insert(10);
    top.insert(5);                      // {3, 10, 5}
    std::cout << top.sum() << '\n';
    std::cout << top.kth() << ' ' << top.next() << '\n';
    top.erase(10);                      // {3, 5}
    std::cout << top.sum() << '\n';
    top.replace(3, 8);                  // {5, 8}
    std::cout << top.sum() << '\n';
    top.set_k(1);                       // 選ばれるのは 8、残りは 5
    std::cout << top.sum() << ' ' << top.sum_rest() << '\n';
    std::cout << top.would_select(9) << ' ' << top.would_select(8) << '\n';
    std::cout << top.try_erase(100) << ' ' << top.try_erase(5) << '\n';
}
```

結果です。2 行目の `kth()` は選ばれた 2 個のうち小さい方の 5、`next()` は残りのうち最大の 3 です。`would_select(8)` は、`8` が `kth()` と同じ値なので `false` です。`try_erase` は、存在しない値なら何もせず `false` を返します。

```text
15
5 3
8
13
8 5
true false
false true
```

### 窓をずらす（MinTopkSum）

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    const std::vector<int> a = {5, 1, 4, 2, 8};
    const int m = 3, k = 2;  // 長さ 3 の窓ごとに、小さい方から 2 個の和
    MinTopkSum<int, long long> window(std::vector<int>(a.begin(), a.begin() + m), k);
    std::cout << window.sum();
    for (int i = m; i < int(a.size()); ++i) {
        window.replace(a[i - m], a[i]);  // 窓から出る値を、入る値に置き換える
        std::cout << ' ' << window.sum();
    }
    std::cout << '\n';
}
```

結果です。窓は `{5, 1, 4}`、`{1, 4, 2}`、`{4, 2, 8}` で、小さい方から 2 個の和は 1 + 4、1 + 2、2 + 4 です。`replace(x, y)` は、窓から出る `x` の削除と入る `y` の追加を 1 回で行います。

```text
5 3 6
```

### 配列の一点更新（IndexedMaxTopkSum）

```cpp
#include <iostream>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    std::cout << std::boolalpha;
    IndexedMaxTopkSum<int, long long> a(4, 2);  // {0, 0, 0, 0}。大きい方から 2 個の和
    a.set(0, 5);
    a.set(2, 3);                                // {5, 0, 3, 0}
    std::cout << a.sum() << '\n';
    a.add(2, 4);                                // a[2] += 4 で {5, 0, 7, 0}
    std::cout << a.sum() << ' ' << a.kth_index() << ' ' << a.next_index() << '\n';
    a.set(3, 1);                                // {5, 0, 7, 1}
    std::cout << a.sum() << ' ' << a.selected(3) << ' ' << a.next_index() << '\n';
    a.set_k(3);
    std::cout << a.sum() << ' ' << a.sum_rest() << '\n';
}
```

結果です。2 行目は `{5, 0, 7, 0}` で、選ばれるのは添字 2 と 0 です。`kth_index()` は選ばれた中で値が小さい方の添字 0、`next_index()` は残りの 2 個（どちらも値 0）のうち添字が小さい 1 です。3 行目は `{5, 0, 7, 1}` で、添字 3 は選ばれず、残りの先頭になります。4 行目は $k=3$ にして 7 + 5 + 1 を選びます。

```text
8
12 0 1
12 false 3
13 0
```

### 追加だけ（StaticMaxTopkSum）

```cpp
#include <iostream>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    StaticMaxTopkSum<int, long long> st(3);  // 大きい方から 3 個だけを保持する
    for (int x : {2, 7, 1, 8, 2, 8}) {
        st.insert(x);
        if (st.full()) {
            std::cout << st.kth() << ' ' << st.sum() << '\n';  // 3 番目に大きい値、上位 3 個の和
        }
    }
    std::cout << st.size() << ' ' << st.selected_size() << '\n';
}
```

結果です。要素が 3 個以上になるたびに、そこまでの 3 番目に大きい値と、大きい方から 3 個の和を出力します。最後の行の `size()` は追加した個数、`selected_size()` は保持している個数です。

```text
1 10
2 17
2 17
7 23
6 3
```

### 中央値（MedianSum）

```cpp
#include <iostream>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    MedianSum<int, long long> m;
    for (int x : {5, 1, 3}) m.insert(x);  // {1, 3, 5}
    std::cout << m.median() << ' ' << m.abs_sum() << '\n';
    m.insert(10);                         // {1, 3, 5, 10}
    std::cout << m.median() << ' ' << m.upper_median() << ' ' << m.abs_sum() << '\n';
    m.erase(1);                           // {3, 5, 10}
    std::cout << m.median() << ' ' << m.abs_sum() << '\n';
}
```

結果です。`{1, 3, 5, 10}` は偶数個なので、下側中央値は 3、上側中央値は 5 です。絶対偏差の和は、中心を 3 にしても 5 にしても 11 です。

```text
3 4
3 5 11
5 7
```

### 値の候補が既知（CompressedTopkSum）

```cpp
#include <iostream>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    std::cout << std::boolalpha;
    CompressedTopkSum<int, long long> s({10, 20, 30, 40});  // 入りうる値をすべて渡す。構築直後は空
    s.insert(10, 3);                                         // 10 を 3 個
    s.insert(30, 2);
    s.insert(20);                                            // {10, 10, 10, 20, 30, 30}
    std::cout << s.size() << ' ' << s.count(10) << ' ' << s.count(40) << '\n';
    std::cout << s.sum_smallest(2) << ' ' << s.sum_largest(3) << ' ' << s.sum_all() << '\n';
    std::cout << s.kth_smallest(3) << ' ' << s.kth_largest(0) << '\n';
    std::cout << s.sum_range(2, 5) << '\n';
    s.erase(30, 2);                                          // {10, 10, 10, 20}
    std::cout << s.try_erase(30) << ' ' << s.sum_largest(10) << '\n';
}
```

結果です。順位は 0 始まりで、`sum_range(2, 5)` は昇順の 2、3、4 番目にあたる 10 + 20 + 30 です。`sum_largest(10)` のように $k$ が要素数以上なら、全体の和になります。

```text
6 3 0
20 80 110
20 30
60
false 50
```

### 値の範囲の和・偏差和・中央値（CompressedTopkSum）

順位で区切る `sum_range(l, r)` に対し、値で区切るのが `range_sum(lo, hi)` です。しきい値は候補に含まれていなくてもかまいません。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/TopkSumStructure.hpp"

int main() {
    const std::vector<int> a = {6, 1, 9, 3, 3};
    CompressedTopkSum<int, long long> s(a);  // 入れる値をそのまま候補にする
    for (int x : a) s.insert(x);             // {1, 3, 3, 6, 9}
    std::cout << s.count_lt(3) << ' ' << s.count_le(3) << '\n';
    std::cout << s.sum_lt(4) << ' ' << s.sum_le(100) << '\n';
    auto [cnt, sum] = s.count_sum_lt(7);
    std::cout << cnt << ' ' << sum << '\n';
    std::cout << s.sum_range(1, 3) << ' ' << s.range_freq(2, 7) << ' ' << s.range_sum(2, 7) << '\n';
    std::cout << s.abs_sum(5) << '\n';
    std::cout << s.median() << ' ' << s.upper_median() << ' ' << s.median_cost() << '\n';
    s.insert(6);                             // {1, 3, 3, 6, 6, 9}
    std::cout << s.median() << ' ' << s.upper_median() << ' ' << s.median_cost() << '\n';
}
```

結果です。

- 1 行目は、3 未満が 1 個（1）、3 以下が 3 個（1、3、3）です。
- 2 行目は、4 未満の和が 1 + 3 + 3、100 以下の和が全体の和です。`100` は候補になく、最大の候補より大きくても構いません。
- 3 行目は、7 未満の 4 個（1、3、3、6）とその和 13 です。
- 4 行目の `sum_range(1, 3)` は昇順の 1、2 番目の 3 + 3 です。`range_freq(2, 7)`、`range_sum(2, 7)` は値が $[2,7)$ にある 3、3、6 の個数と和です。
- `abs_sum(5)` は $\lvert1-5\rvert+2\lvert3-5\rvert+\lvert6-5\rvert+\lvert9-5\rvert$ です。
- 偶数個の `{1, 3, 3, 6, 6, 9}` では、下側中央値が 3、上側中央値が 6 になります。偏差和はどちらの値を中心にしても 14 です。

```text
1 3
7 22
4 13
6 3 12
13
3 3 11
3 6 14
```

## 操作一覧

選ぶ順は Max が大きい順、Min が小さい順です（`TopkSumStructure` では `Compare` で先になる方が先）。先頭 $\min(n,k)$ 個を「選ばれた要素」、それ以外を「残りの要素」と呼びます。型は次のとおりです。`IndexedMinTopkSum`、`IndexedMaxTopkSum` は内部名前空間 `topk_detail` の `IndexedTopkSum<T, Sum, Largest>` の別名なので、別名のほうを使ってください。

```cpp
template <class T, class Compare = std::less<T>, class RCompare = std::greater<T>, class Sum = T>
struct TopkSumStructure;
template <class T, class Sum = T>
using MinTopkSum = TopkSumStructure<T, std::less<T>, std::greater<T>, Sum>;
template <class T, class Sum = T>
using MaxTopkSum = TopkSumStructure<T, std::greater<T>, std::less<T>, Sum>;

template <class T, class Compare = std::less<T>, class Sum = T>
struct StaticTopkSum;
template <class T, class Sum = T>
using StaticMinTopkSum = StaticTopkSum<T, std::less<T>, Sum>;
template <class T, class Sum = T>
using StaticMaxTopkSum = StaticTopkSum<T, std::greater<T>, Sum>;

template <class T, class Sum = T>
struct MedianSum;
template <class T, class Sum = T>
struct CompressedTopkSum;
```

`TopkSumStructure` の `Compare(a, b)` が真なら、`a` を `b` より先に選びます。`RCompare` は逆順で、`RCompare(a, b)` は `Compare(b, a)` と同じ値を返します。どちらも既定構築でき、`==` と整合する全順序（`!Compare(a, b) && !Compare(b, a)` なら `a == b`）にしてください。

### MinTopkSum / MaxTopkSum（TopkSumStructure）

$n$ は現在の要素数です。$\Delta$ は `set_k`、`add_k` の前後で、選ばれる個数 $\min(n,k)$ が変わる量です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `MaxTopkSum<T, Sum> s(k)` | 空の集合を作る。$k\ge0$ | $O(1)$ |
| `MaxTopkSum<T, Sum> s(a, k)` | `std::vector<T>` の `a` から作る | 平均 $O(n+1)$ |
| `build(a)` | 要素を `a` に置き換える。$k$ は変わらない | 平均 $O(n+1)$ |
| `insert(x)` | `x` を 1 個追加する | 償却 $O(\log(n+2))$ |
| `erase(x)` | `x` を 1 個削除する。`x` が存在すること | 償却 $O(\log(n+2))$ |
| `replace(x, y)` | `x` を 1 個 `y` に置き換える。`x` が存在すること。`x == y` なら何もしない | 償却 $O(\log(n+2))$ |
| `try_erase(x)` | `x` があれば 1 個削除して `true`。なければ何もせず `false` | 償却 $O(n+1)$。単発の最悪は $O((n+1)\log(n+2))$ |
| `count(x)`、`contains(x)` | `x` の個数、1 個以上あるか | $O(n+1)$ |
| `set_k(k)`、`add_k(d)` | $k$ を変える、$k$ に `d` を足す。結果は $0$ 以上で `int` に収まること | 償却 $O(1+\Delta\log(n+2))$ |
| `sum()` | 選ばれた要素の和 | $O(1)$ |
| `sum_rest()`、`sum_all()` | 残りの要素の和、全要素の和 | $O(1)$ |
| `kth()` | 選ばれた要素のうち、選ぶ順で最後の値（$n\ge k$ なら $k$ 番目の値）。`selected_size() > 0` のとき | $O(1)$ |
| `next()` | 残りの要素のうち、選ぶ順で最初の値（$k+1$ 番目の値）。`rest_size() > 0` のとき | $O(1)$ |
| `would_select(x)` | 今 `x` を追加すると選ばれるか。$n<k$ なら `true`。$n\ge k$ では、`kth()` より先に選ばれる値だけが `true` で、同値は `false`。$k=0$ なら常に `false` | $O(1)$ |
| `size()`、`empty()`、`get_k()` | 要素数 $n$、空か、$k$ | $O(1)$ |
| `selected_size()`、`rest_size()`、`full()` | $\min(n,k)$、$n-\min(n,k)$、$n\ge k$ か | $O(1)$ |
| `reserve(capacity)` | `capacity` 個まで入る見込みで領域を確保する | $O(n+1)$ |
| `storage_size()` | 内部の 4 つのヒープ（削除予約を含む）の要素数の合計 | $O(1)$ |
| `compact()` | 削除予約をすべて反映し、余分な領域を解放する | $O((n+1)\log(n+2))$ |
| `clear()` | 空にする。$k$ は変わらない | $O(n+1)$ |

### IndexedMinTopkSum / IndexedMaxTopkSum

$n$ は配列の長さで、変わりません。同値の要素は添字が小さい方が先に選ばれます。$\Delta$ は `set_k`、`add_k` の前後で、選ばれる個数 $\min(n,k)$ が変わる量です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `IndexedMaxTopkSum<T, Sum> s(n, k)` | 長さ $n$ で、全要素が `T(0)` の配列を作る。$n,k\ge0$ | $O(n+1)$ |
| `IndexedMaxTopkSum<T, Sum> s(a, k)` | 配列 `a`（`std::vector<T>` または `{...}`）から作る | 平均 $O(n+1)$ |
| `set(i, x)` | `a[i] = x` にする | $O(\log(n+1))$ |
| `add(i, d)` | `a[i] += d` にする。結果が `T` の範囲に収まること | $O(\log(n+1))$ |
| `get(i)`、`selected(i)` | `a[i]` の値、`a[i]` が選ばれているか | $O(1)$ |
| `set_k(k)`、`add_k(d)` | $k$ を変える、$k$ に `d` を足す。結果は $0$ 以上で `int` に収まること | $O(1+\Delta\log(n+1))$ |
| `sum()` | 選ばれた要素の和 | $O(1)$ |
| `sum_rest()`、`sum_all()` | 残りの要素の和、全要素の和 | $O(1)$ |
| `kth_index()`、`kth()` | 選ばれた要素のうち、選ぶ順で最後の要素の添字と値。`selected_size() > 0` のとき | $O(1)$ |
| `next_index()`、`next()` | 残りの要素のうち、選ぶ順で最初の要素の添字と値。`rest_size() > 0` のとき | $O(1)$ |
| `size()`、`empty()`、`get_k()`、`selected_size()`、`rest_size()`、`full()` | `TopkSumStructure` と同じ意味。`size()` は $n$ | $O(1)$ |

### StaticMinTopkSum / StaticMaxTopkSum

$n$ は追加した個数です。一般形は `StaticTopkSum<T, Compare, Sum>` で、`RCompare` を取りません。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `StaticMaxTopkSum<T, Sum> s(k)` | 空の状態を作る。$k\ge0$ | $O(1)$ |
| `StaticMaxTopkSum<T, Sum> s(a, k)`、`build(a)` | `std::vector<T>` の `a` から作る、`a` に置き換える。`build` は $k$ を変えない | 平均 $O(n+1)$ |
| `insert(x)` | `x` を 1 個追加する。選ばれない値は捨てる | 償却 $O(\log(k+2))$（内部配列の再確保を含む）。$k=0$、または $n\ge k$ で選ばれない値は $O(1)$ |
| `sum()` | 選ばれた要素の和 | $O(1)$ |
| `kth()` | 選ばれた要素のうち、選ぶ順で最後の値（$n\ge k$ なら $k$ 番目の値）。`selected_size() > 0` のとき | $O(1)$ |
| `would_select(x)` | 今 `x` を追加すると選ばれるか。同値の扱いは `TopkSumStructure` と同じ | $O(1)$ |
| `size()` | 追加した個数の合計。捨てた値も数える | $O(1)$ |
| `selected_size()`、`get_k()`、`full()`、`empty()` | 保持している個数 $\min(n,k)$、$k$、$n\ge k$ か、$n=0$ か | $O(1)$ |
| `reserve(capacity)`、`clear()` | 領域を確保する、空にする（$k$ は変わらない） | $O(k+1)$ |

### MedianSum

$n$ は現在の要素数です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `MedianSum<T, Sum> m` | 空の集合を作る | $O(1)$ |
| `MedianSum<T, Sum> m(a)`、`build(a)` | `std::vector<T>` の `a` から作る、`a` に置き換える | 平均 $O(n+1)$ |
| `insert(x)` | `x` を 1 個追加する | 償却 $O(\log(n+2))$ |
| `erase(x)` | `x` を 1 個削除する。`x` が存在すること | 償却 $O(\log(n+2))$ |
| `replace(x, y)` | `x` を 1 個 `y` に置き換える。`x` が存在すること | 償却 $O(\log(n+2))$ |
| `try_erase(x)` | `x` があれば 1 個削除して `true`。なければ何もせず `false` | 償却 $O(n+1)$。単発の最悪は $O((n+1)\log(n+2))$ |
| `median()` | 下側中央値。昇順で $\lceil n/2\rceil$ 番目の値。空でないこと | $O(1)$ |
| `upper_median()` | 上側中央値。昇順で $\lfloor n/2\rfloor+1$ 番目の値。空でないこと | $O(1)$ |
| `abs_sum()` | $c$ を動かしたときの $\sum_i\lvert x_i-c\rvert$ の最小値。空なら $0$ | $O(1)$ |
| `size()`、`empty()` | 要素数、空か | $O(1)$ |
| `reserve(n)`、`compact()`、`clear()` | `TopkSumStructure` と同じ | 同左 |

### CompressedTopkSum

$m$ は構築時に渡した候補の個数（重複を含む）、$n$ は現在の要素数（同じ値も個数だけ数える）です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `CompressedTopkSum<T, Sum> s(candidates)` | あとで挿入しうる値を `std::vector<T>`（重複可）で渡す。空の状態から始まる | $O(m\log(m+1))$ |
| `insert(x, copies = 1)` | `x` を `copies` 個追加する。`copies` は $0$ 以上で、追加後の `size()` が `int` の範囲に収まること。`copies > 0` なら `x` が候補に含まれること。`copies = 0` は何もせず、`x` は候補外でもよい | $O(\log(m+1))$ |
| `erase(x, copies = 1)` | `x` を `copies` 個削除する。`copies` は $0$ 以上で、`x` が `copies` 個以上あること。`copies = 0` は何もせず、`x` は候補外でもよい | $O(\log(m+1))$ |
| `try_erase(x, copies = 1)` | `x` が `copies` 個以上あれば削除して `true`。足りなければ何もせず `false`。`copies` は $0$ 以上で、`copies = 0` は何もせず `true`（`x` は候補外でもよい） | $O(\log(m+1))$ |
| `count(x)`、`contains(x)` | `x` の個数、1 個以上あるか。候補にない値は 0 個 | $O(\log(m+1))$ |
| `kth_smallest(i)`、`kth_largest(i)` | 小さい方、大きい方から $i$ 番目の値（0 始まり）。$0\le i<n$ | $O(\log(m+1))$ |
| `sum_smallest(k)`、`sum_largest(k)` | 小さい方、大きい方から $k$ 個の和。$k\ge0$ で、$k\ge n$ なら全体の和 | $O(\log(m+1))$ |
| `sum_range(l, r)` | 昇順の**順位** $[l,r)$ の和（0 始まり）。$0\le l\le r\le n$。値の範囲で区切るときは `range_sum` | $O(\log(m+1))$ |
| `count_lt(x)`、`count_le(x)` | 値が `x` 未満、`x` 以下の個数（`int`）。`x` は候補になくてよい | $O(\log(m+1))$ |
| `sum_lt(x)`、`sum_le(x)` | 値が `x` 未満、`x` 以下の要素の和 | $O(\log(m+1))$ |
| `count_sum_lt(x)`、`count_sum_le(x)` | 上の個数と和の組（`std::pair<int, Sum>`） | $O(\log(m+1))$ |
| `range_freq(lo, hi)` | 値が $[lo,hi)$ にある要素の個数（`int`）。`lo >= hi` なら 0。`lo`、`hi` は候補になくてよい | $O(\log(m+1))$ |
| `range_sum(lo, hi)` | 値が $[lo,hi)$ にある要素の和。`lo >= hi` なら 0。`lo`、`hi` は候補になくてよい | $O(\log(m+1))$ |
| `abs_sum(x)` | $\sum_i\lvert a_i-x\rvert$。要素がなければ 0。`x` は候補になくてよい | $O(\log(m+1))$ |
| `median()`、`upper_median()` | 下側中央値（昇順で $\lceil n/2\rceil$ 番目）、上側中央値（$\lfloor n/2\rfloor+1$ 番目）。空でないこと | $O(\log(m+1))$ |
| `median_cost()` | $c$ を動かしたときの $\sum_i\lvert a_i-c\rvert$ の最小値。$n\le1$ なら 0 | $O(\log(m+1))$ |
| `sum_all()`、`size()`、`empty()` | 全体の和、要素数、空か | $O(1)$ |
| `clear()` | 空にする。候補は保たれる | $O(m+1)$ |

## 制約・計算量・注意点

### 共通

- $k$ は $0$ 以上の `int` です。要素数 $n$ も `int` の範囲に収めてください。`StaticMinTopkSum`、`StaticMaxTopkSum` では、捨てた値も数える追加数の累計（`size()`）が `int` に収まる必要があります。選ばれる個数は $\min(n,k)$ で、$n<k$ なら全要素が選ばれ、`sum()` は全体の和と同じです。
- 同じ値は個数で数えます。同値の要素のうちどれが選ばれても和は変わりません。`Indexed` 版だけは、同値なら添字が小さい方を先に選びます。
- 前提条件の違反の多くは `assert` で検出します。`-DNDEBUG` を付けると検査されません。`MinTopkSum`、`MaxTopkSum`、`MedianSum` の `erase`、`replace` は、存在しない値を渡しても検出できません。

### 和の型 `Sum`

`Sum` は `sum()`、`sum_rest()`、`sum_all()`、`abs_sum()`、`sum_smallest(k)` などの戻り値の型です。既定は `Sum = T` なので、`int` の値の和が `int` に収まらない問題では `MaxTopkSum<int, long long>` のように指定します。`long long` の値の和なら、対応する環境では `__int128` を使えます。

`T`、`Sum` が整数型で、`Sum` が `bool` でないときは、取得する答えが `Sum` で表せれば、正しい値になります。符号付き整数型の和は内部で同じ幅の符号なし整数を使って足し引きするので、途中経過や取得しない値（たとえば残りの要素まで含めた全体の和）が `Sum` の範囲を超えていても構いません。逆に、取得する値が `Sum` に収まらなければ、正しい値は得られません。

浮動小数点数などの整数型以外や、`Sum = bool` には、この保証はありません。特に浮動小数点数は、足し引きで更新した和を持つので丸め誤差が蓄積し、`sum()` などが厳密な和からずれることがあります。

### MinTopkSum / MaxTopkSum

- `erase(x)`、`replace(x, y)` は `x` が存在する前提です。存在しない値を渡すと、以降の結果が壊れます。存在が分からないときは `try_erase(x)` を使います。
- `count`、`contains` は内部のヒープを線形に探すので、最悪 $O(n+1)$ です。`contains` は、`x` が選ばれた側または残りの側の先頭と等しければ $O(1)$ で答えます。`try_erase` は、この線形の探索のあとに `erase` と同じ削除をするので、後処理を含めると償却 $O(n+1)$、単発の最悪は $O((n+1)\log(n+2))$ です。何度も呼ぶ場合は、存在する値だけを `erase` するように呼び出し側で管理してください。
- 削除は削除予約として積み、あとで相殺します。予約と一致した根を取り除く掃除は、`erase`、`replace` だけでなく、`insert`、`set_k`、`add_k` でも 1 回に集中して起き得ます。この掃除や自動整理がまとめて起きると、1 回の操作が $O((n+1)\log(n+2))$ かかることがあります。`compact()` も同じ上界です。表の償却計算量は、操作列全体でならした値です。
- 削除予約の合計が $n/2+32$ を超えると自動で整理するので、`storage_size()` は常に $n$ 以上 $2n+64$ 以下です。要素数が大きく減ったときも領域を解放します。`reserve` で確保した分を除く保持空間は $O(n+1)$ です。

### IndexedMinTopkSum / IndexedMaxTopkSum

- 添字は $0\le i<n$ で、要素数は増減しません。`add(i, d)` は `T` の演算で `a[i] + d` を求めるので、結果が `T` に収まる必要があります。`Sum` を広げても、要素の値の範囲は広がりません。
- `set`、`add` は償却ではなく、1 回ごとに $O(\log(n+1))$ です。`set_k` は、選ばれる個数が変わった分（$\Delta$ 個）だけ要素を反対側へ移します。

### StaticMinTopkSum / StaticMaxTopkSum

- 保持するのは選ばれた要素だけで、空間は $O(k+1)$ です。`size()` は捨てた値も含めた追加数で、`selected_size()` が保持数です。
- 削除、`set_k`、`next()`、`sum_all()`、`sum_rest()` はありません。これらが要るときは `MinTopkSum`、`MaxTopkSum` を使います。

### MedianSum

- `median()` は、偶数個なら中央の 2 つのうち小さい方です。$\sum_i\lvert x_i-c\rvert$ を最小にする $c$ のうち最小のものがこれです。`upper_median()` は大きい方で、奇数個なら `median()` と同じです。
- `median()`、`upper_median()` は空では使えません。`abs_sum()` は空なら $0$ です。
- `erase(x)`、`replace(x, y)` は `x` が存在する前提です。存在が分からないときは `try_erase(x)` を使います。

### CompressedTopkSum

- 個数が正の `insert` は、候補にない値だと `assert` で失敗します。`copies = 0` の `insert`、`erase`、`try_erase` は何もしないので、候補にない値でも構いません。`count`、`contains`、`copies > 0` の `try_erase` は、候補にない値を 0 個として扱います。クエリを先読みして、入りうる値をすべて集めてから渡します。
- `copies` が大きくても、`insert`、`erase` の時間は変わりません。`erase` は足りないと `assert` で失敗するので、不明なら `try_erase` を使います。
- `Sum` には、個数を掛けた和まで含めて、取得する答えが表せる型を指定します。
- `sum_range` は順位、`range_sum`、`range_freq` は値で区間を指定します。どちらも半開区間 $[\cdot,\cdot)$ ですが、引数の意味が違うので取り違えないでください。値の閉区間 $[lo,hi]$（$lo\le hi$）の和がほしいときは、`range_sum(lo, hi + 1)` ではなく `sum_le(hi) - sum_lt(lo)` と書くと、`hi + 1` の溢れだけは避けられ、`hi` が `T` の最大値でも使えます。ただし両方の部分和と、その差が `Sum` に収まることが前提です。
- `count_lt`、`count_le`、`sum_lt`、`sum_le`、`count_sum_*`、`range_freq`、`range_sum`、`abs_sum` のしきい値には、候補にない `T` の値も渡せます。比較は `<` だけで行い、`x + 1` は作りません。
- 要素がないとき、個数と和は 0、`abs_sum(x)` と `median_cost()` も 0 です。`median()`、`upper_median()` は空では使えません（`assert`）。
- `abs_sum(x)` は引数つきで、`MedianSum` の引数なしの `abs_sum()` とは別物です。`MedianSum::abs_sum()` と同じ値は `CompressedTopkSum` では `median_cost()` です。
- 偏差和は値の差を足すので、`T` が `long long` で値が正負に大きく散らばると、`Sum = long long` には収まりません。このときは `CompressedTopkSum<long long, __int128>` のように `Sum` を広げます（対応する環境）。

## アルゴリズム

### TopkSumStructure

選ばれた要素と残りの要素を、2 つのヒープに分けて持ちます。選ばれた側は選ぶ順で最後の要素（`kth()`）、残りの側は選ぶ順で最初の要素（`next()`）が根です。追加する値は、選ばれた要素が $k$ 個に満たなければ選ばれた側に入れます。$k$ 個そろっているときは `kth()` と比べ、`kth()` より先に選ばれる値だけを選ばれた側に入れて、押し出された要素を残りの側へ移します。$k=0$ のときは選ばれる要素がなく、`kth()` の根を参照せずに、追加する値をすべて残りの側へ入れます。選ばれた要素の和と全体の和も持つので、和は $O(1)$ で取り出せます。`set_k` は、根を 1 個ずつ反対側へ移します。

削除は、消す値がヒープの根ならその場で取り除き、根以外なら遅延させます。遅延させる値は各ヒープの削除予約に積み、本体の根と予約の根が一致したときに相殺するので、削除済みの値が根に残ることはありません。選ばれた側から消すときは、残りの側の根を選ばれた側へ移して個数を保ちます。予約が増えすぎたときや要素数が大きく減ったときは、全体を整理して余分な領域を解放します。

### StaticTopkSum

選ばれた要素だけを 1 つのヒープに持ちます。保持している個数が $k$ 個に満たないうちは、追加する値を無条件でヒープに入れます。$k$ 個そろったあとは、追加する値が根（`kth()`）より先に選ばれるなら根と入れ替え、そうでなければ捨てます。$k=0$ のときは根を参照せず、何も選びません。

### IndexedTopkSum

添字を並べた 1 本の配列の先頭側に選ばれた要素のヒープ、末尾側に残りの要素のヒープを置き、各添字がどこにあるかも持ちます。値を更新した添字は、自分のヒープの中で位置を直します。更新後に反対側の根をまたぐときは、その根と入れ替えます。比較は（値、添字）の組で行うので、同値でも順序が一意に決まります。

### MedianSum

$k=\lceil n/2\rceil$ の `MinTopkSum` です。`insert`、`erase` のたびに $k$ を更新します。選ばれた要素の最大値が `median()`、残りの要素の最小値が偶数個のときの上側中央値です。

$\sum_i\lvert x_i-c\rvert$ は $c$ が中央値のとき最小で、残りの和から選ばれた要素の和を引いた値になります。奇数個のときは、選ばれた側が中央値を余分に 1 個含むので、中央値を 1 回足します。

### CompressedTopkSum

候補を昇順・重複なしに並べ、値ごとの個数と和を Fenwick 木に持ちます。昇順で $i$ 番目の値は、木を上から降りて、個数が $i$ 以下に収まる接頭辞をまとめて飛ばして求めます。小さい方から $k$ 個の和は、その接頭辞の和に、境界の値を残りの個数だけ足したものです。大きい方から $k$ 個の和は、全体の和から小さい方 $n-k$ 個の和を引いて求めます。値ごとの個数をまとめて更新できるので、`copies` が大きくても時間は変わりません。

値で区切る問い合わせは、しきい値を候補の列に二分探索して、その位置までの接頭辞の個数と和を木から読みます。`count_lt` は最初に `x` 以上になる位置、`count_le` は最初に `x` より大きくなる位置までです。`range_sum(lo, hi)` は、この接頭辞の和どうしの差です。

絶対偏差の和は、$x$ 未満の要素の個数 $c$ と和 $s$ を使い、$(xc-s)+\bigl((\text{全体の和}-s)-x(n-c)\bigr)$ で求めます。`median_cost()` は、小さい方 $\lfloor n/2\rfloor$ 個の和 $h$ を使い、$\text{全体の和}-2h$ です。奇数個のときは、中央値の分を 1 回引きます。

## Verify

AtCoder の問題は公開サンプルで確認しています。提出が AC になることを確認したものではありません。

- [ABC281 E](https://atcoder.jp/contests/abc281/tasks/abc281_e): 最初の窓を `MinTopkSum` に渡し、`replace` で窓をずらして `sum()` を出力（`tests/verify/topk/abc281_e.test.cpp`）
- [ABC306 E](https://atcoder.jp/contests/abc306/tasks/abc306_e): `IndexedMaxTopkSum` の `set` と `sum()`（`tests/verify/topk/abc306_e.test.cpp`）
- [ABC234 D](https://atcoder.jp/contests/abc234/tasks/abc234_d): `StaticMaxTopkSum` の `insert`、`full()`、`kth()`（`tests/verify/topk/abc234_d.test.cpp`）
- [ABC127 F](https://atcoder.jp/contests/abc127/tasks/abc127_f): `MedianSum` の `insert`、`median()`、`abs_sum()`（`tests/verify/topk/abc127_f.test.cpp`）
- [ABC287 G](https://atcoder.jp/contests/abc287/tasks/abc287_g): `CompressedTopkSum` の個数つきの `insert`、`erase` と `sum_largest`（`tests/verify/topk/abc287_g.test.cpp`）
- [Library Checker Double-Ended Priority Queue](https://judge.yosupo.jp/problem/double_ended_priority_queue): `CompressedTopkSum` の `kth_smallest`、`kth_largest`、`erase`（`tests/verify/topk/double_ended_priority_queue.test.cpp`）
- [ABC255 D](https://atcoder.jp/contests/abc255/tasks/abc255_d): `CompressedTopkSum` の `abs_sum(x)`。各クエリ $x$ について $\sum_i\lvert a_i-x\rvert$ を出力（`tests/verify/contest_hld_topk/abc255_d.test.cpp`）

回帰テストの `tests/topk.cpp`、`tests/topk_indexed.cpp`、`tests/topk_compressed.cpp` は、乱数で作った操作列の結果を、並べ替えた配列から求めた値と突き合わせます。`tests/contest_hld_topk.cpp` は、`CompressedTopkSum` の個数・和・値域・偏差和・中央値を、乱数で作った多重集合の愚直な計算と比べます。`long long` の最小値・最大値を使った境界の場合と、候補が空の場合も確認します。
