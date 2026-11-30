---
title: RangeSet
documentation_of: //DataStructure/RangeSet.hpp
---

## 概要

符号付き整数の半開区間の和集合を管理します。重なる区間と隣接する区間を結合し、区間の総幅を保持します。

```cpp
template <typename T>
struct RangeSet;
```

`T` には `int` や `long long` を使います。$B=\lfloor\texttt{std::numeric_limits<T>::max()}/2\rfloor$ とし、渡す区間は $-B<l\le r<B$ とします。点操作は $[x,x+1)$ を表し、同じ端点制約を適用します。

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

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `RangeSet()` | 空集合を作ります。 | $O(1)$ |
| `covered(l, r)`, `contained(x)` | 区間または一点をすべて含むかを返します。空区間は真です。 | $O(\log(m+2))$ |
| `covered_by` | 指定した区間または点を含む管理区間の端点を返します。見つからない場合と空区間では $(-B,-B)$ を返します。 | $O(\log(m+2))$ |
| `insert` | 区間または一点を加え、幅の増分を返します。 | $O(\log(m+2)+k)$ |
| `erase` | 区間または一点を除き、幅の減分を返します。下記の既知の問題があります。 | $O(\log(m+2)+k)$ |
| `size()` | 管理する区間の数を返します。 | $O(1)$ |
| `mex(x)` | $x$ 以上で含まれていない最小の整数を返します。$-B<x<B$。 | $O(\log(m+2))$ |
| `sum_all()` | 保持している総幅を返します。 | $O(1)$ |
| `get_intervals()` | 番兵を除いた各区間の端点を集合としてコピーします。 | $O((m+1)\log(m+2))$ |
| `output()` | 各区間を標準出力に一行ずつ表示します。下記の番兵に注意してください。 | $O(m+1)$ |

$m$ は管理区間の数、$k$ は更新で取り除く管理区間の数です。保持空間は $O(m+1)$ です。

## 注意点

`erase` で削除区間の右端が既存区間の左端と一致すると、その既存区間まで消え、`sum_all()` と内部の区間が食い違うことがあります。例えば $[3,5)$ を挿入してから $[1,3)$ を削除すると、この状態になります。`output` は `T` から求める番兵 $B$ の代わりにマクロ `INF` で除外を判定するため、番兵が出力されたり、端点が条件に合う実区間が表示されなかったりします。

## Verify

ソース内に記載された問題です。[AtCoder ABC330 E](https://atcoder.jp/contests/abc330/tasks/abc330_e)
