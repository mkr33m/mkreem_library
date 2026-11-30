---
title: Potentialized_UnionFind
documentation_of: //DataStructure/Potentialized_UnionFind.hpp
---

## 概要

`merge(u, v, d)` で $p(u)-p(v)=d$ という関係を追加し、同じ連結成分の二頂点について `weight(u, v)` で差を求めます。既存の関係と矛盾しないか調べるには、結合前に `same` と `weight` を使います。

## 使用例

```cpp
#include "DataStructure/Potentialized_UnionFind.hpp"

struct Addition {
    using S = long long;
    static S op(S a, S b) { return a + b; }
    static S e() { return 0; }
    static S inv(S a) { return -a; }
};
Potentialized_UnionFind<Addition> uf(3);
uf.merge(1, 0, 4);  // p(1) - p(0) == 4
uf.merge(2, 1, 3);  // p(2) - p(1) == 3
auto diff = uf.weight(2, 0);  // 7
```

## テンプレート引数

```cpp
template <typename Abel>
struct Potentialized_UnionFind;
```

`Abel` は可換群を定義します。`Abel::S` は要素型、`Abel::op(a, b)` は結合的かつ可換な演算、`Abel::e()` は単位元、`Abel::inv(a)` は逆元です。

## コンストラクタと操作

```cpp
Potentialized_UnionFind(int N);
int root(int v);
bool same(int u, int v);
S weight(int u);
bool merge(int u, int v, S delta);
S weight(int u, int v);
int size(int v);
```

$N\ge0$ 個の単独頂点を作ります。構築は $O(N+1)$ 時間・空間です。すべての頂点番号は $[0,N)$ に属する必要があります。

| 操作 | 仕様 |
| --- | --- |
| `root(v)` | 代表元を返し、ポテンシャルを更新しながら経路圧縮します。 |
| `same(u, v)` | 同じ連結成分に属するかを返します。 |
| `weight(u)` | $p(u)-p(\operatorname{root}(u))$ を返します。 |
| `merge(u, v, delta)` | 異なる成分を $p(u)-p(v)=\mathrm{delta}$ となるように結合し、`true` を返します。すでに同じ成分なら、制約の整合性に関係なく `false` を返します。 |
| `weight(u, v)` | $p(u)-p(v)$ を返します。両頂点が同じ成分に属する必要があります。 |
| `size(v)` | `v` が属する連結成分の要素数を返します。 |

各操作は群演算を $O(1)$ として償却 $O(\alpha(N))$ 時間です。経路圧縮の再帰には最大 $O(\log(N+1))$ の追加空間を使います。

## Verify

ソース内に記載された問題です。[AOJ DSL_1_B](https://onlinejudge.u-aizu.ac.jp/problems/DSL_1_B)
