---
title: LCA
documentation_of: //Graph/LCA.hpp
---

## 概要

前処理した根付き木で、最小共通祖先、二点間の距離、パス上の頂点を求めます。辺数なら `get_dist`、重みの和なら `get_weighted_dist`、パス上を $k$ 辺進むなら `jump` を使います。根をクエリごとに指定して、最小共通祖先や部分木の頂点数を求めることもできます。

根を変えずに `lca(u, v)` だけを大量に求めるときは、同じヘッダにある `StaticLCA` が使えます。ダブリング表を持たず、`lca(u, v)` を $O(1)$ 時間で答えます。ただし操作は `lca(u, v)` だけです。

| 状況 | 使うもの |
| --- | --- |
| 木の根のまま、`lca(u, v)` だけを多数求める | `StaticLCA`。`lca(u, v)` は $O(1)$ 時間 |
| 距離、$k$ 個上の祖先、パス上の頂点、根を指定した問い合わせ、部分木の頂点数のどれかが必要 | `LCA`。`lca(u, v)` は $O(\log(H+2))$ 時間 |

$N$ は頂点数、$H$ は根から最も深い頂点までの辺数（木の高さ）です。前処理は、`LCA` が $O(N\log(H+2))$ 時間・空間、`StaticLCA` が木の形により $O(1)$ から $O(N+M\log(M+1))$（$M=\lceil(N-1)/64\rceil$）です。どちらも構築済みの木を参照するので、同じ木から両方を作れます。`StaticLCA` の詳細は後述の「StaticLCA」の節を見てください。

## 使用例

```cpp
#include "Graph/LCA.hpp"

Tree<int> tree(4);  // 根は 0。
tree.add_edge(0, 1, 2);
tree.add_edge(1, 2, 3);
tree.add_edge(1, 3, 5);
tree.build();
LCA lca(tree);

int ancestor = lca.lca(2, 3);             // 1
int edges = lca.get_dist(2, 3);            // 2
int weight = lca.get_weighted_dist(2, 3); // 8
int next = lca.jump(2, 3, 1);             // 1。2 から 1 辺先。

int rerooted = lca.lca(2, 3, 2);          // 根を 2 とみなすと 2。
int middle = lca.median(0, 2, 3);         // 1
auto path = lca.get_path(2, 3);           // 2, 1, 3 の順。
auto common = lca.path_intersection(2, 3, 0, 3); // {1, 3}
int subtree = lca.get_subtree_size(1, 2);  // 頂点 0, 1, 3 の 3 個。

bool anc = lca.is_ancestor(1, 3);         // true
bool on = lca.is_on_path(2, 3, 1);        // true
bool off = lca.is_on_path(2, 3, 0);       // false
```

`StaticLCA` も構築済みの木から作ります。次の木は根 0 の高さが 3 で、後述の一般形（親番号 < 子番号の場合）になります。

```cpp
#include "Graph/LCA.hpp"

Tree<> tree(6);  // 根は 0。
tree.add_edge(0, 1);
tree.add_edge(1, 2);
tree.add_edge(2, 3);
tree.add_edge(2, 4);
tree.add_edge(0, 5);
tree.build();
const StaticLCA index(tree);  // tree は index より先に破棄・変更・ムーブしない。

int a = index.lca(3, 5);  // 0
int b = index.lca(4, 1);  // 1。1 は 4 の祖先。
int c = index.lca(3, 4);  // 2。兄弟。
int d = index.lca(2, 2);  // 2
int dist = (tree.get_depth(3) - tree.get_depth(a)) + (tree.get_depth(5) - tree.get_depth(a));  // 4
```

## 操作早見表

`LCA` の操作です。`StaticLCA` の操作は後述の節にあります。

| 操作 | 戻り値 |
| --- | --- |
| `lca(u, v)` | `u`, `v` の最小共通祖先。 |
| `lca(u, v, r)` | `r` を根とみなしたときの `u`, `v` の最小共通祖先。 |
| `median(u, v, w)` | `u` と `v`、`v` と `w`、`w` と `u` を結ぶ 3 本のパスすべてに含まれる唯一の頂点。 |
| `get_dist(u, v)` | 単純パス上の辺数。 |
| `get_weighted_dist(u, v)` | 単純パス上の辺の重みの和。祖先から各頂点までの重みの差とその和が型 `T` に収まる必要があります。 |
| `is_on_path(u, v, p)` | `p` が両端を含む単純パス上にあるか。 |
| `kth_ancestor(v, k)` | `v` から上へ $k$ 辺進んだ頂点。$k$ が負、または `v` の深さを超える場合は $-1$。 |
| `is_ancestor(u, v)` | `u` が `v` 自身またはその祖先か。$O(1)$ 時間。 |
| `jump(u, v, k)` | `u` から `v` への単純パス上で `u` から $k$ 辺進んだ頂点。$k\ge0$ とし、経路長を超えたら $-1$。 |
| `get_path(u, v)` | 両端を含む単純パスの頂点列を `u` から `v` への順に返す。`u == v` なら 1 頂点。 |
| `path_intersection(u, v, x, y)` | `u`–`v` と `x`–`y` の単純パスの共通部分の両端を `u` から `v` への順に返す。共通部分が 1 頂点 `a` なら `{a, a}`、空なら `{-1, -1}`。 |
| `get_subtree_size(v, r)` | `r` を根とみなしたときの `v` の部分木の頂点数。`v` 自身を含み、`v == r` なら $N$。 |

## 仕様

```cpp
template <typename T>
struct LCA;
```

## コンストラクタ

```cpp
LCA(const Tree<T>& tree);
```

`tree` は `build()` または `read()` で構築済みの非空の根付き木で、全頂点が根から到達できるものとします。親・深さ・部分木の区間を利用するため構築後に木を変更せず、`LCA` の生存中は参照先の木を保持してください。頂点数を $N$、根から最も深い頂点までの辺数（木の高さ）を $H$ として、構築時間・空間は $O(N\log(H+2))$ です。ダブリング表の段数は $H=0$ でも 1 段で、$H\ge1$ では $\lfloor\log_2 H\rfloor+1$ 段なので、$\log(H+2)$ と書いています。段数が高さで決まるため、パスに近い木では $O(N\log N)$、浅い木ではそれより小さくなります。

## 操作

```cpp
int lca(int u, int v);
int lca(int u, int v, int r);
int median(int u, int v, int w);
int get_dist(int u, int v);
T get_weighted_dist(int u, int v);
bool is_on_path(int u, int v, int p);
int kth_ancestor(int v, int k);
bool is_ancestor(int u, int v);
int jump(int u, int v, int k);
std::vector<int> get_path(int u, int v);
std::pair<int, int> path_intersection(int u, int v, int x, int y);
int get_subtree_size(int v, int r);
```

頂点番号は $[0,N)$ とします。`is_ancestor` は $O(1)$ 時間です。`get_path` は返す頂点数を $K$ として $O(\log(H+2)+K)$ 時間、出力を含めて $O(K)$ の追加空間を使います。他の操作は最悪 $O(\log(H+2))$ 時間、$O(1)$ の追加空間です。`is_on_path` は祖先判定だけで決まる場合は $O(1)$ で、そうでない場合に $O(\log(H+2))$ かかります。

`lca(u, v, r)` と `get_subtree_size(v, r)` の根 `r` はその呼び出しにだけ適用されます。`median`、`get_path`、`path_intersection` は根や辺の重みに依存しません。

## StaticLCA

```cpp
template <typename T>
class StaticLCA;
```

構築済みの木を参照し、`lca(u, v)` だけを答えます。ダブリング表を作らないので、問い合わせは $O(1)$ 時間で、前処理の領域は木の形によっては要りません。

### 構築と前提

```cpp
explicit StaticLCA(const Tree<T>& tree);
StaticLCA(const Tree<T>&&) = delete;
```

- **木**: [Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html) を `build()` または `read()` で構築した非空の根付き木で、全頂点が根から到達できるものです。構築前の木や、根から到達できない頂点がある木は `assert` で検出します。`T` は `Tree<T>` から推論され（`const StaticLCA index(tree);`）、辺の重みは使いません。
- **参照**: 木をコピーせず参照します。`StaticLCA` が生きている間は、木を破棄・変更・ムーブしないでください。一時オブジェクトの木は、削除されたコンストラクタによりコンパイルエラーになります。
- **根**: 木の根に固定です。根を指定する `lca(u, v, r)`、距離、`jump` などはありません。距離は `tree.get_depth` を使い、各端から最小共通祖先までの深さの差を先に取って $(d(u)-d(\mathrm{lca}))+(d(v)-d(\mathrm{lca}))$ で求められます。$d(u)+d(v)$ を先に足すと途中和が `int` に収まらない場合があります。

### 操作

```cpp
int lca(int u, int v) const;
```

頂点番号は $[0,N)$ で、範囲外は `assert` で検出します。木の根を根としたときの `u`, `v` の最小共通祖先を返します。一方が他方の祖先ならその頂点で、`u == v` なら `u` です。`const` メンバ関数なので `const StaticLCA` からも呼べます（`LCA` の操作は非 const です）。

### 前処理と補助領域

木の構築そのもの（$O(N)$）を除いた、`StaticLCA` 自身の計算量です。構築時に木の形を調べ、表が要らない形では作りません。$M=\lceil(N-1)/64\rceil$ です。

| 木の形 | 判定 | 前処理の時間 | 補助領域 | `lca` |
| --- | --- | --- | --- | --- |
| 根が端点のパス（$N=1,2$ を含む） | DFS で最後の頂点の深さが $N-1$ | $O(1)$ | $O(1)$ | 2 頂点のうち浅い方 |
| 高さ 2 以下（上を除く） | 全頂点の深さが 2 以下 | $O(N)$ | $O(1)$ | 同一・親子・兄弟以外は根 |
| 一般形 | 上のどちらでもない | $O(N+M\log(M+1))$ | $O(N+M\log(M+1))$ | `StaticRMQ` を 1 回引く |

一般形は、長さ $N-1$ の列を既定のブロック幅 $64$ の `StaticRMQ<int>`（[StaticRMQ](https://mkr33m.github.io/mkreem_library/DataStructure/StaticRMQ.hpp.html)）に載せます。列の中身は木の番号付けで変わります。

- 全ての辺で親の番号が子の番号より小さい木: 親の頂点番号を DFS 順に並べた列。`prod` の結果をそのまま答えにします。
- 1 辺でも成り立たない木: 親の入時刻（`get_subtree_range(親).first`）を DFS 順に並べた列。`prod` の結果を `get_order()` で頂点番号に戻します。

どちらも列の長さが $N-1$ なのでブロック数は $M$ で、ブロック間の表は $\lfloor\log_2 M\rfloor+1$ 段、$O(M\log(M+1))$ 要素です（1 要素は `int` 2 個）。これに列自身（`int` 1 個）と、ブロック内の位置を持つ 1 バイトの列 2 本が $N-1$ 要素ずつ加わります。前者は入時刻への変換を省くので、構築が少し軽くなります。計算量と公開 API は変わりません。

ブロック幅が $64$ なので、$N$ が `int` に収まる範囲では表の段数は高々 26 で、要素数は $N$ の半分に満たない大きさです。ただし $M\log(M+1)$ は漸近的には $N$ に比例するとは限らないので、前処理は $O(N+M\log(M+1))$ と書いています。

`lca` はどの形でも $O(1)$ 時間で、追加領域は使いません。一般形で呼ぶ `StaticRMQ::prod` は、ブロック幅 $64$ が定数なので $O(1)$ ですが、長さ 9 以上で同じブロックに収まる区間では最大 $64$ 要素を走査します。

### 仕組み

根が端点のパスでは、浅い方の頂点が答えです。高さ 2 以下では、同一頂点なら自身、親子なら親、兄弟なら共通の親を返し、それ以外は根です。一般形でも、同一頂点・親子・兄弟は表を引かずに返します。

一般形では、頂点を DFS の入る順（`tree.get_order()`）に並べ、位置 $i$（$1\le i<N$）の頂点の親を $q_i$ とします。`u`, `v` の入時刻を $l<r$ にそろえると、最小共通祖先 $w$ は $(l,r]$ にある頂点の親の中に必ず現れます。

- DFS 順で $(l,r]$ にある頂点は、$w$ の部分木にあって $w$ 自身ではないので、親も $w$ の部分木にあります。
- `v` を含む $w$ の子 $c$ は $(l,r]$ にあり、その親はちょうど $w$ です。`u` が $w$ 自身か、$c$ より先に訪れる別の子の部分木にあるので、$c$ の入時刻は $l$ より大きく $r$ 以下です。

そこで、$w$ の部分木の中で $w$ が最小になる値を列に載せ、最小値を取ります。列の添字は DFS 順より 1 小さいため、$q_i$ に対応する値を添字 $i-1$ に置き、半開区間 $[l,r)$ の最小値を `prod(l, r)` で取ります。

- **親番号 < 子番号の木**: 部分木ではその根の番号が最小なので、$q_i$ の頂点番号をそのまま載せます。`prod(l, r)` が $w$ の番号です。
- **それ以外**: 部分木では根の入時刻が最小なので、$q_i$ の入時刻を載せます。`prod(l, r)` は $w$ の入時刻で、`get_order()` で頂点に戻します。

使用例の木は全ての辺で親番号 < 子番号で、DFS 順が $0,1,2,3,4,5$、列が $[0,1,2,2,0]$ です。`lca(3, 5)` は、DFS 順 $(3,5]$ の頂点 4, 5 の親 2, 0 の最小値 $0$ から、頂点 0 を返します。この木では頂点番号と入時刻が一致するので、どちらの列でも同じ値になります。

## Verify

- Library Checker Lowest Common Ancestor: `tests/verify/tree_features/lca.test.cpp` は、VirtualTree の結果を `LCA` の `lca`、`is_ancestor`、`is_on_path` と照合します。`tests/verify/tree_features/static_lca.test.cpp` は、親から子への有向辺で作った木から `StaticLCA` を構築し、`lca` で答えます。入出力には `FastIO` を使います。
- 回帰テスト: `tests/lca.cpp`（`LCA` の各操作と `StaticLCA` を、各頂点から復元した素朴なパスと比べます。頂点数 1, 6, 6, 7, 8 の固定の木 5 本は、頂点 4 つ組 $(u,v,x,y)$ を全て確かめます。頂点数 1〜50 の無作為な木 300 本は、木ごとに無作為な 4 つ組 320 個を確かめます。さらに `StaticLCA` は、`StaticRMQ` の列の長さ $N-1$ がブロック幅の前後になる頂点数（2, 3, 9, 10, 64, 65, 66, 128, 129, 130, 194, 257）の 12 サイズそれぞれで、頂点番号を親 < 子の順にした無作為な木と、番号をシャッフルした無作為な木の両方について、全ての頂点対を素朴な方法と比べます。根 0 で親番号 > 子番号の辺が 1 つだけある木（頂点 0→1, 0→4, 4→2, 2→3, 2→5）も確かめ、入時刻への変換を使う側の経路を通します。頂点数 200000 のパス（根が端と中央）と星では、一部の頂点対だけを確かめます）。
