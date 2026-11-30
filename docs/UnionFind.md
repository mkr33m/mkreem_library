---
title: UnionFind
documentation_of: //DataStructure/UnionFind.hpp
---

## 概要

互いに素な集合を、サイズに基づく併合と経路圧縮で管理します。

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

- `UnionFind(N)` は $N\ge0$ 個の単独頂点を作ります。構築時間・空間は $O(N+1)$ です。実際に操作するオブジェクトはこのコンストラクタで初期化してください。デフォルト構築では通常の既定初期化で `N_` に値が設定されません。
- `root(v)` は `v` の代表元を返し、`same(u, v)` は同じ集合に属するかを返します。
- `merge(u, v)` は所属集合を併合し、代表元を返します。同じ集合なら元の代表元を返します。異なる同サイズの集合では `u` 側の代表元を使います。
- `size(v)` は `v` の所属集合の要素数です。
- `groups()` は全頂点の所属集合を、代表元の昇順で返します。各集合内は頂点番号の昇順です。時間 $O(1+N\alpha(N))$、出力を含む追加空間 $O(N+1)$ です。

頂点引数は $[0,N)$ に属します。`root`, `same`, `merge`, `size` は償却 $O(\alpha(N))$ 時間です。経路圧縮用の一時バッファは呼び出し間で共有されます。

## Verify

ソース内に記載された問題です。[Library Checker Unionfind](https://judge.yosupo.jp/problem/unionfind)
