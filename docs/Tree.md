---
title: Tree
documentation_of: //Graph/Tree.hpp
---

## 概要

木の辺を設定してから `build()` を呼ぶと、各頂点の親・深さ・部分木サイズを取得できます。木の直径上の頂点列は `get_tree_diameter()` で求めます。

## 使用例

```cpp
#include "Graph/Tree.hpp"

Tree<int> tree(3);  // 根は既定で 0。
tree.add_edge(0, 1, 2);
tree.add_edge(1, 2, 3);
tree.build();

int parent = tree.get_parent(2);        // 1
int depth = tree.get_depth(2);          // 2
int size = tree.get_size(1);            // 2。頂点 1 と 2。
int weighted = tree.get_weighted_depth(2);  // 5
auto diameter = tree.get_tree_diameter();   // {2, 1, 0}
```

## 仕様

```cpp
template <typename T = int>
struct Tree : Graph<T>;
```

## コンストラクタと構築

```cpp
Tree(int N, int root = 0);
void read(bool weighted = false, bool directed = false, int padding = 1);
void build();
```

$N\ge1$、$0\le root<N$。コンストラクタは根を設定し、辺のない状態を作ります。継承した `add_edge` で辺を追加してから `build()` を呼ぶか、`read` に $N-1$ 本の辺を読ませます。`weighted` が真なら各辺の重みも読みます。端点の入力値から `padding` を引きます。

`build` は根から順に親と深さを求め、逆順に部分木の頂点数を集計します。入力は無向木、または `directed` が真なら根から全頂点に到達できる外向きの有向木とします。最初の構築だけが有効です。構築後に辺を変更すると、事前計算した情報は更新されません。構築は $O(N)$ 時間・空間です。探索は反復で行います。

## 操作

```cpp
int get_root() const;
int get_parent(int v) const;
int get_depth(int v) const;
int get_size(int v) const;
T get_weighted_depth(int v) const;
int size() const;
std::vector<int> get_tree_diameter(int x = 0);
```

- `get_root` と `size` は根と頂点数を返します。
- `get_parent`, `get_depth`, `get_size`, `get_weighted_depth` は、構築後の頂点 `v` について親、根からの辺数、自身を含む部分木サイズ、根からの重みの和を返します。根の親は $-1$、深さと重みの和は $0$ です。
- `get_tree_diameter` は `x` を最初の探索始点にして二回最遠点を探索し、直径をなすパスの頂点列を最初に見つけた端から順に返します。$N=1$ なら長さ $1$ の列です。無向木と非負重みを前提とし、`is_weighted` が偽なら各辺を長さ $1$ とします。このフラグは辺追加・入力時に設定されます。`build()` の呼び出しは不要です。

頂点引数は $[0,N)$ に属し、重みと距離の中間値は `T` に収めます。取得関数は $O(1)$ 時間です。直径は非重み付きで $O(N)$、重み付きで $O(N\log(N+1))$ 時間、追加空間は $O(N)$ です。
