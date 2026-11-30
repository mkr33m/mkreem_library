---
title: Segtree
documentation_of: //DataStructure/Segtree.hpp
---

## 概要

モノイド上で一点更新、区間積、区間積を使った境界探索を行います。

```cpp
template <typename S, S (*op)(S, S), S (*e)()>
struct Segtree;
```

`op` は結合的な二項演算、`e()` は両側単位元です。値を添字の昇順に畳み込むため、交換法則は不要です。

## コンストラクタ

```cpp
Segtree(int siz);
Segtree(const std::vector<S>& vec);
```

長さ `siz` の単位元列、または `vec` で初期化します。長さ $N$ は非負で、$N$ 以上の最小の $2$ 冪を $P$ とすると $2P$ が `int` に収まる必要があります。時間・空間は $O(N+1)$ です。

## 操作

```cpp
S get(int i);
void set(int i, S s);
void add(int i, S s);
S prod(int l, int r);
S all_prod();
int max_right(int L, auto f);
int min_left(int R, auto f);
```

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `get(i)` | 添字 `i` の値を返します。 | $O(1)$ |
| `set(i, s)` | 添字 `i` の値を `s` に置き換えます。 | $O(\log(N+2))$ |
| `add(i, s)` | 添字 `i` の値を `op(get(i), s)` に更新します。 | $O(\log(N+2))$ |
| `prod(l, r)` | $[l,r)$ の積を返します。空区間では `e()` です。 | $O(\log(N+2))$ |
| `all_prod()` | `prod(0, N)` を返します。 | $O(\log(N+2))$ |
| `max_right(L, f)` | `f(prod(L, r))` が真となる最大の `r` を返します。 | $O(\log(N+2))$ |
| `min_left(R, f)` | `f(prod(l, R))` が真となる最小の `l` を返します。 | $O(\log(N+2))$ |

$0\le i<N$、$0\le l\le r\le N$、$0\le L,R\le N$。境界探索では `f(e())` が真で、区間を広げると真から偽へ高々一度変化する、副作用のない述語が必要です。境界探索は $O(\log(N+2))$ の追加空間を使います。演算・値のコピーおよび述語の評価は $O(1)$ とします。C++20 が必要です。
