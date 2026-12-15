---
title: RangeSet
documentation_of: //DataStructure/RangeSet.hpp
---

## 概要

整数の集合を半開区間で管理します。`insert` と `erase` で区間をまとめて更新でき、`mex(x)` で $x$ 以上の最小の未登録値を取得できます。

## 使用例

```cpp
#include "DataStructure/RangeSet.hpp"

RangeSet<int> rs;
rs.insert(0, 3);  // 0, 1, 2 を追加。
rs.insert(4);
int missing = rs.mex();          // 3
bool all = rs.covered(0, 3);     // true
int removed = rs.erase(1, 4);    // 2。削除されるのは 1 と 2。
auto total = rs.sum_all();       // 2。残るのは 0 と 4。
```

`erase` の後に、幅 0 の区間が管理区間として残ることがあります。次の例では、集合は空ですが `size()` は 1 です。

```cpp
RangeSet<int> rs;
rs.insert(0, 3);
rs.erase(0, 3);
// rs.sum_all() == 0
// rs.size() == 1
// rs.get_intervals() == {(3, 3)}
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
| `size()` | 管理する区間の数を返します。幅 0 の区間が残っている場合は、それも数えます。 | $O(1)$ |
| `mex(x)` | $x$ 以上で含まれていない最小の整数を返します。$-B<x<B$。 | $O(\log(m+2))$ |
| `sum_all()` | 保持している総幅を返します。 | $O(1)$ |
| `get_intervals()` | 番兵を除いた各区間の端点を集合としてコピーします。幅 0 の区間も含みます。 | $O((m+1)\log(m+2))$ |
| `output()` | 番兵を除いた区間を標準出力に一行ずつ表示します。幅 0 の区間も含みます。 | $O(m+1)$ |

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

## 注意点

`erase(l, r)` の範囲が一つの管理区間 $[a,b)$ に完全に含まれ、かつ $r=b$ のとき、実装は幅 0 の区間 $[b,b)$ を管理区間として残します。例えば `insert(0, 3); erase(0, 3);` や `insert(0, 5); erase(3, 5);` が該当します。

- `size()`, `get_intervals()`, `output()` には、この幅 0 の区間が現れます。区間の数を集合の連結成分数として使うときは注意してください。
- `sum_all()`, `covered`, `contained`, `mex` の結果は、幅 0 の区間の影響を受けません。
- 同じ位置に `insert` すると、幅 0 の区間は隣接区間としてまとめられます。

これは現行実装の挙動であり、ソースは今回変更していません。

## Verify

ソース内に記載された問題です。[AtCoder ABC330 E](https://atcoder.jp/contests/abc330/tasks/abc330_e)
