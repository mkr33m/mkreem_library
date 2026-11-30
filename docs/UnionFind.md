---
title: UnionFind
documentation_of: //DataStructure/UnionFind.hpp
---

## 概要

辺を追加しながら、二頂点がつながっているかや、連結成分のサイズを求めます。`merge` で集合を結合し、`same`、`size`、`groups` で現在の状態を確認します。

## 使用例

```cpp
#include "DataStructure/UnionFind.hpp"

UnionFind uf(5);
uf.merge(0, 3);
uf.merge(3, 4);
bool connected = uf.same(0, 4);   // true
int count = uf.size(3);           // 3
auto groups = uf.groups();       // 成分は {0, 3, 4}、{1}、{2}。
```

## コンストラクタと操作

```cpp
UnionFind() = default;
UnionFind(int N);
int root(int v);
bool same(int u, int v);
int merge(int u, int v);
int size(int v);
std::vector<std::vector<int>> groups();
```

- `UnionFind(N)` は $N\ge0$ 個の単独頂点を作ります。構築時間・空間は $O(N+1)$ です。デフォルト構築では頂点数 $0$ の空集合を作ります。
- `root(v)` は `v` の代表元を返し、`same(u, v)` は同じ集合に属するかを返します。
- `merge(u, v)` は所属集合を併合し、代表元を返します。同じ集合なら元の代表元を返します。異なる同サイズの集合では `u` 側の代表元を使います。
- `size(v)` は `v` の所属集合の要素数です。
- `groups()` は全頂点の所属集合を、代表元の昇順で返します。各集合内は頂点番号の昇順です。時間 $O(1+N\alpha(N))$、出力を含む追加空間 $O(N+1)$ です。

頂点引数は $[0,N)$ に属します。`root`, `same`, `merge`, `size` は償却 $O(\alpha(N))$ 時間です。経路圧縮の追加空間は $O(1)$ です。

## Verify

ソース内に記載された問題です。[Library Checker Unionfind](https://judge.yosupo.jp/problem/unionfind)
