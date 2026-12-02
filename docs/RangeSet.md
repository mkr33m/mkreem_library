---
title: RangeSet
documentation_of: //DataStructure/RangeSet.hpp
---

## 概要

整数の集合を半開区間で管理します。`insert` と `erase` で区間をまとめて更新でき、`mex(x)` で $x$ 以上の最小の未登録値を取得できます。

## 使用例

```cpp
#include "DataStructure/RangeSet.hpp"

RangeSet<int> set;
set.insert(0, 3);  // 0, 1, 2 を追加。
set.insert(4);
int missing = set.mex();          // 3
bool all = set.covered(0, 3);     // true
int removed = set.erase(1, 4);   // 2。削除されるのは 1 と 2。
auto total = set.sum_all();       // 2。残るのは 0 と 4。
```

## 操作早見表

$m$ は管理区間の数、$k$ は更新で取り除く管理区間の数です。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `RangeSet()` | 空集合を作ります。 | $O(1)$ |
| `covered(l, r)`, `contained(x)` | 区間または一点をすべて含むかを返します。空区間は真です。 | $O(\log(m+2))$ |
| `covered_by` | 指定した区間または点を含む管理区間の端点を返します。見つからない場合と空区間では $(-B,-B)$ を返します。 | $O(\log(m+2))$ |
| `insert` | 区間または一点を加え、幅の増分を返します。 | $O(\log(m+2)+k)$ |
| `erase` | 区間または一点を除き、実際に削除した幅を返します。 | $O(\log(m+2)+k)$ |
| `size()` | 管理する区間の数を返します。 | $O(1)$ |
| `mex(x)` | $x$ 以上で含まれていない最小の整数を返します。$-B<x<B$。 | $O(\log(m+2))$ |
| `sum_all()` | 保持している総幅を返します。 | $O(1)$ |
| `get_intervals()` | 番兵を除いた各区間の端点を集合としてコピーします。 | $O((m+1)\log(m+2))$ |
| `output()` | 実区間を標準出力に一行ずつ表示します。 | $O(m+1)$ |

## 仕様

重なる区間と隣接する区間はまとめて管理します。

```cpp
template <typename T>
struct RangeSet;
```

`T` には `int` や `long long` を使います。`std::numeric_limits<T>::max()` を $M$ として $B=\lfloor M/2\rfloor$ とし、渡す区間は $-B<l\le r<B$ とします。点操作は $[x,x+1)$ を表し、同じ端点制約を適用します。

## コンストラクタと操作

```cpp
RangeSet();
bool covered(const T& l, const T& r);
bool contained(const T& x);
std::pair<T, T> covered_by(const T& l, const T& r);
std::pair<T, T> covered_by(const T& x);
T insert(T l, T r);
T insert(const T x);
T erase(const T& l, const T& r);
T erase(const T& x);
int size() const;
T mex(const T& x = 0) const;
T sum_all() const;
std::set<std::pair<T, T>> get_intervals() const;
void output() const;
```

$m$ は管理区間の数、$k$ は更新で取り除く管理区間の数です。保持空間は $O(m+1)$ です。

## Verify

ソース内に記載された問題です。[AtCoder ABC330 E](https://atcoder.jp/contests/abc330/tasks/abc330_e)
