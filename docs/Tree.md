---
title: Tree
documentation_of: //Graph/Tree.hpp
---

## 概要

辺を追加して `build()` を呼ぶと、親・子、深さ、部分木サイズ、DFS 順の部分木区間を取得できます。無向木の直径、全頂点の最遠距離、木の中心は辺を追加した直後から求められます。

## 使用例

```cpp
#include "Graph/Tree.hpp"

Tree<int> tree(3);  // 根は既定で 0。
tree.add_edge(0, 1, 2);
tree.add_edge(1, 2, 3);

auto diameter = tree.get_tree_diameter();    // {2, 1, 0}
int length = tree.get_diameter_length();     // 5
auto farthest = tree.get_eccentricities();   // {5, 3, 5}
auto centers = tree.get_centers();           // {1}。距離には辺数を使う。

tree.build();

int parent = tree.get_parent(2);             // 1
int depth = tree.get_depth(2);               // 2
int size = tree.get_size(1);                 // 2。頂点 1 と 2。
int weighted = tree.get_weighted_depth(2);   // 5
auto centroids = tree.get_centroids();       // {1}
auto edge = tree.get_parent_edge(2);         // 1 -> 2、cost = 3、id = 1
auto [l, r] = tree.get_subtree_range(1);      // [1, 3)
const auto& order = tree.get_order();        // {0, 1, 2}
std::vector<int> subtree(order.begin() + l, order.begin() + r);  // {1, 2}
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

$N\ge1$、$0\le root<N$。コンストラクタは根を設定し、辺のない状態を作ります。継承した `add_edge` または `add_directed_edge` で辺を追加してから `build()` を呼ぶか、`read` に $N-1$ 本の辺を読ませます。`read` は読み込み後に構築します。`weighted` が真なら各辺の重みも読みます。端点の入力値から `padding` を引きます。

`build` は無向木と、設定した根から全頂点に到達できる外向き有向木に対応します。有向木を `read` で入力する場合は `directed` を真にします。隣接リスト順の DFS を反復で行い、行きがけ順の逆順に部分木サイズを集計します。構築には $O(N)$ 時間・空間がかかります。最初の構築だけが有効なので、辺は構築前に確定させます。

## 操作

頂点引数は $[0,N)$ とします。重み、根からの重みの和、距離は `T` に収めます。

| 操作 | 戻り値 | 時間 | 構築 |
| --- | --- | --- | --- |
| `size()`, `get_root()` | 頂点数、根 | $O(1)$ | 不要 |
| `get_parent(v)` | 親の頂点番号。根なら `-1` | $O(1)$ | 必要 |
| `get_depth(v)`, `get_weighted_depth(v)` | 根からの辺数、根からの辺の重みの和。根ではともに $0$ | $O(1)$ | 必要 |
| `get_size(v)` | `v` を含む部分木の頂点数 | $O(1)$ | 必要 |
| `get_order()` | DFS の行きがけ順を `const std::vector<int>&` で返す。親は子より先に現れる | $O(1)$ | 必要 |
| `get_subtree_range(v)` | 部分木の半開区間 `[l, r)` を `std::pair<int, int>` で返す | $O(1)$ | 必要 |
| `get_degree(v)` | 無向木での次数。外向き有向木では出次数 | $O(1)$ | 不要 |
| `get_children(v)` | 子の頂点番号を隣接リスト順の `std::vector<int>` で返す | 隣接リストの長さに比例 | 必要 |
| `get_parent_edge(v)` | 親から `v` への辺を `std::optional<Graph<T>::Edge>` で返す。根なら `std::nullopt` | $O(1)$ | 必要 |
| `get_centroids()` | 木の重心の頂点番号を昇順で返す | $O(N)$ | 必要 |
| `get_centers()` | 各辺の長さを $1$ とした無向木の中心を昇順で返す | $O(N)$ | 不要 |
| `get_tree_diameter(int x = 0)` | 無向木の直径をなすパスの頂点列 | $O(N)$ | 不要 |
| `get_diameter_length()` | 無向木の直径の長さを `T` で返す | $O(N)$ | 不要 |
| `get_eccentricities()` | 無向木の各頂点から最遠頂点までの距離を頂点番号順の `std::vector<T>` で返す | $O(N)$ | 不要 |

`get_order()[i]` で DFS 順の添字 `i` を頂点番号に戻せます。部分木区間の左端 `l` は `v` 自身の位置で、`r - l` は `get_size(v)` と一致します。親辺には `from`、`to`、`cost`、`id` が入り、無向辺の `id` は両方向で同じです。

### 重心・中心・最遠距離

- 重心は、取り除いたあとの各連結成分の頂点数が $N/2$ 以下となる頂点です。有向木では向きを無視した連結成分を考えます。中心は、他の頂点までの最大距離を最小にする頂点です。`get_centers()` の距離は辺数で測るため、入力に重みがあっても値に関わらず同じ中心を返します。重心と中心はそれぞれ $1$ 個または $2$ 個です。
- 直径のパス・長さ・最遠距離は非負重みの無向木を前提とします。`is_weighted` が偽なら各辺を長さ $1$ とします。このフラグは辺の追加・入力時に設定されます。探索では訪問済みかどうかを距離と別に記録するため、距離が `T` の最大値でも扱えます。
- `get_tree_diameter(x)` は `x` から最遠の頂点を求め、その頂点から別の最遠点までのパスを返します。同距離なら頂点番号が小さい方を選びます。$N=1$ または全辺の重みが $0$ の場合は `{0}` を返し、長さと全頂点の最遠距離は $0$ です。直径・最遠距離・中心の計算には $O(N)$ の追加空間を使います。
