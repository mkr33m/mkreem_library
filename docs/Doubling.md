---
title: Doubling
documentation_of: //Algorithm/Doubling.hpp
---

## 概要

各頂点からの行き先が一意に定まるグラフで、$K$ ステップ先の頂点と、必要に応じて途中の値のモノイド積を求めます。$2^b$ ステップの情報を $0\le b<60$ について前計算します。

## テンプレート引数

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
struct Doubling;
```

`S = void` の特殊化は移動先だけを管理します。それ以外では `op(a, b)` が結合的な二項演算、`e()` が両側単位元を返す関数です。積は訪問順なので交換法則は不要です。`S` は既定構築とコピーが可能である必要があります。

## コンストラクタ

```cpp
Doubling(const std::vector<int>& P);                         // S = void
Doubling(const std::vector<int>& P, const std::vector<S>& V); // S != void
```

$N=|P|$ とし、`P[i]` を頂点 `i` の行き先とします。$0\le P_i<N$。`V` を渡す場合は各頂点の値を格納し、$|V|=N$ とします。構築時間と空間はともに $O(60(N+1))$ です。

## 操作

```cpp
int to(int start, long long K);
S prod(int start, long long K); // S != void
```

$0\le start<N$、$0\le K<2^{60}$。`to` は $K$ 回移動した先を返します。`prod` は始点を含む最初の $K$ 頂点の値を訪問順に畳み込みます。$K=0$ なら `to` は `start`、`prod` は `e()` を返します。各操作は $O(60)$ 時間、$O(1)$ 追加空間です。演算および値のコピーは $O(1)$ とします。

公開メンバ `N` は頂点数、`next[b][i]` は $2^b$ 回の移動先です。積を持つ版の `db[b][i]` は対応する区間積です。
