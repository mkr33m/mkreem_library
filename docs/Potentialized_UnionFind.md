---
title: Potentialized_UnionFind
documentation_of: //DataStructure/Potentialized_UnionFind.hpp
---

## 概要

頂点間の相対ポテンシャルを記録する Union-Find です。頂点 `u` の `v` に対するポテンシャルを加法表記で $p(u)-p(v)$ とします。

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
| `size(v)` | 内部の `size_[v]` を直接返します。現在の連結成分の要素数を得るには `size(root(v))` とします。 |

`size` は $O(1)$、その他は群演算を $O(1)$ として償却 $O(\alpha(N))$ 時間です。経路圧縮用の一時バッファは同じテンプレート特殊化内で共有されます。

## Verify

ソース内に記載された問題です。[AOJ DSL_1_B](https://onlinejudge.u-aizu.ac.jp/problems/DSL_1_B)
