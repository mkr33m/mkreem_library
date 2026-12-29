---
title: Tree
documentation_of: //Graph/Tree.hpp
---

## 概要

辺を追加して `build()` を呼ぶと、親・子、深さ、部分木サイズ、DFS 順の部分木区間を取得できます。無向木の直径、全頂点の最遠距離、木の中心は辺を追加した直後から求められます。`Graph` を継承するので、辺の追加と入力は `Graph` と同じです。入力は `read_undirected` などの名前付きの版と、`FastIO` を渡す版があります。辺ではなく親の配列で木が与えられる問題には `read_parents` を使います。競プロでよくある $p_2,\dots,p_N$（親は $1$ 始まり）の形式なら、`Tree<> t(n); t.read_parents();` で構築まで完了します。$0$ 始まりの入力には `t.read_parents(0);` を使います。

LCA、パスの更新、全方位木 DP などは、`Tree` から作る別のライブラリを使います。用途で選びます。

| やりたいこと | 使うもの |
| --- | --- |
| 親、深さ、部分木サイズ、DFS 順の部分木区間、重心、直径、中心 | `Tree` |
| 根を変えずに LCA だけを多数求める（距離なども要るなら下の `LCA`） | [StaticLCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html)（`lca` が $O(1)$） |
| LCA に加えて、距離、$k$ 個上の祖先、パス上の頂点、根を指定した問い合わせ | [LCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) |
| 祖先方向やパス全体のモノイド積、重みの予算で上る祖先 | [TreeDoubling](https://mkr33m.github.io/mkreem_library/Graph/TreeDoubling.hpp.html) |
| 部分木やパスを DFS 順の区間に直し、自分のデータ構造に載せる | [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html)（`Order::HeavyFirst` で heavy path 順の添字） |
| 頂点または辺の値に、パスや部分木への一括更新と集計（非可換な積も） | [HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) |
| 多数のパスへの加算を先に全て集め、最後に各頂点・各辺の合計を一括で求める | [TreeImos](https://mkr33m.github.io/mkreem_library/Graph/TreeImos.hpp.html)（構築済みの `Tree` を渡す。途中でも各 $O(N)$ で全件取得でき、その後に追加も可能） |
| 全頂点を根としたときの木 DP | [RerootingDP](https://mkr33m.github.io/mkreem_library/DataStructure/RerootingDP.hpp.html) |

`LCA`、`StaticLCA`、`TreeDoubling`、`TreeImos` には、`build()` または `read` で構築した `Tree` を渡します。`TreeImos` は更新を集めて一括で集計する用途向けで、途中で全件を取得してから追加を続けることもできます。更新と照会を交互に頻繁に行う場合は `HeavyLightLazy` が適します。`EulerTourIndex` は `build()` なしの `Tree` からも作れます。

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

親の配列から読む例です。$n=5$ で標準入力が `1 1 2 2` なら、頂点 $2,3,4,5$ の親が順に $1,1,2,2$（$1$ 始まり）です。読み込み後の `build()` は不要です。

```cpp
#include "Graph/Tree.hpp"

Tree<> tree(5);
tree.read_parents();               // 入力: 1 1 2 2（親は 1 始まり）

int parent = tree.get_parent(4);   // 1
int size = tree.get_size(1);       // 3。頂点 1, 3, 4。
```

`FastIO` で重み付きの木を読み、頂点 `k` を経由する二頂点 `x`, `y` の距離を出力する例です。入力の頂点は $1$ 始まりです。`get_weighted_depth` は根からの距離なので、根以外の頂点からの距離は、`Graph` から継承した小文字の `dijkstra` で求めます。

```cpp
#include "Graph/Tree.hpp"
#include "Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, q, k;
    if (!io.read(n)) return 1;
    Tree<long long> tree(n);
    if (!tree.read_weighted_undirected(io) || !io.read(q, k)) return 1;  // n-1 行の u v w、続いて q k
    const auto d = tree.dijkstra(k - 1, false);  // 頂点 k からの距離。直前の辺は作らない
    while (q--) {
        int x, y;
        if (!io.read(x, y)) return 1;
        io.write(d.dist[x - 1] + d.dist[y - 1]);
    }
}
```

入力が `5`、`1 2 1`、`1 3 1`、`2 4 1`、`3 5 1`、`3 1`、`2 4`、`2 3`、`4 5`（各行は改行区切り）なら、`3`、`2`、`4` を各行に出力します。`Tree` では、大文字の `BFS` と `Dijkstra` は非公開です。木の上でも小文字の `bfs`、`bfs01`、`dijkstra`（と `_to` 付きの版）を使います。使い方は [Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) の「小文字版と終点での打切り」の節にあります。

## 仕様

```cpp
template <typename T = int>
struct Tree : Graph<T>;
```

## コンストラクタと構築

```cpp
Tree(int N, int root = 0);
void build();

// 標準入力（std::cin）から N-1 本を読んで build する。戻り値はない。
void read(bool weighted = false, bool directed = false, int padding = 1);
void read_undirected(int padding = 1);
void read_directed(int padding = 1);
void read_weighted_undirected(int padding = 1);
void read_weighted_directed(int padding = 1);

// 読み取り器 io から N-1 本を読む。全て読めたら build して true を返す。
template <class Reader>
bool read(Reader& io, bool weighted = false, bool directed = false, int padding = 1);
template <class Reader> bool read_undirected(Reader& io, int padding = 1);
template <class Reader> bool read_directed(Reader& io, int padding = 1);
template <class Reader> bool read_weighted_undirected(Reader& io, int padding = 1);
template <class Reader> bool read_weighted_directed(Reader& io, int padding = 1);

// 親の配列から読んで build する。辺のない構築前の木に使う。
void read_parents(int padding = 1, bool directed = false);                 // 標準入力
template <class Reader>
bool read_parents(Reader& io, int padding = 1, bool directed = false);     // io.read(int&) のみ使用
void read_parents(const std::vector<int>& parents, int padding = 1, bool directed = false);
```

$N\ge1$、$0\le root<N$。コンストラクタは根を設定し、辺のない状態を作ります。継承した `add_edge` または `add_directed_edge` で辺を追加してから `build()` を呼ぶか、`read` 系に $N-1$ 本の辺を読ませます。`read` 系は読み込み後に構築します。

`Graph` と違い、辺の本数 `m` は引数に取りません。`read_undirected` と `read_directed` は重みなし（重み $1$）、`read_weighted_undirected` と `read_weighted_directed` は各行を `u v w` として読みます。`read(weighted, directed, padding)` は、この四つを引数で選ぶ書き方です。端点の入力値から `padding` を引きます。既定は $1$ で、$0$ 始まりの入力なら $0$ を渡します。

- 読み取り器を渡さない版は標準入力から読み、入力が尽きても止まるだけで `build` します。それまでに読んだ辺だけの木になるので、入力が正しい前提で使います。既定は `std::cin` です。`FastIO.hpp` を include して `#define INPUT_FASTIO` を書いてから `Input.hpp` を最初に include すると、辺入力の全種と `read_parents()` が [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の共有する `FastIO` で読みます。`INT(n);` の直後にそのまま `tree.read_parents();` を呼べます。戻り値と EOF 時の挙動は変わりません。通常時は `cin` / `cout` と併用できます。高速時だけ、同じ入出力への `cin` や `cout` の直接の混在を避けます。
- 読み取り器を渡す版は、`N-1` 本全て読めたときだけ `build` して `true` を返します。途中で読めなくなったら `false` を返し、`build` しません。それ以前に読んだ辺は残ります。
- 読み取り器の条件は [Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) の「入力」の節と同じで、[FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) をそのまま渡せます。名前付きの `read_undirected` と `read_directed` は重みを読まないので、`Tree<__int128>` なども `FastIO` で読めます。汎用の `read(io, ...)` は、実行時に `weighted = false` でも重み付きの分岐までコンパイルします。そのため `FastIO` で読むには、`weighted` の値によらず `T` が `bool` 以外の 64 bit 以下の整数型である必要があります。重み付きの `read_weighted_*` も同じ条件です。この制約は `FastIO` を引数で明示的に渡す場合のものです。読み取り器を省略した高速モードは `Input` を経由して同じバッファから 1 語ずつ読むので、`Tree<double>` のような重み型も読めます。

`build` は無向木と、設定した根から全頂点に到達できる外向き有向木に対応します。有向木を入力する場合は `read_directed` または `directed` を真にした `read` を使い、各行を親 子の順に与えます。隣接リスト順の DFS を反復で行い、行きがけ順の逆順に部分木サイズを集計します。構築には $O(N)$ 時間・空間がかかります。最初の構築だけが有効なので、辺は構築前に確定させます。

### read_parents

他の `read` 系が辺（`u v` の組）を $N-1$ 本読むのに対し、`read_parents` は親の頂点番号だけを $N-1$ 個読みます。コンストラクタで指定した根（内部では $0$ 始まり）を飛ばし、残りの頂点を昇順に見て、順に親を対応させます。各親の値から `padding` を引いて頂点番号にします。引数は `padding`、`directed` の順です。

- `tree.read_parents();` は親が $1$ 始まり、`tree.read_parents(0);` は $0$ 始まりです。
- `Reader& io` を渡す版は `io.read(int&)` だけを使うので、`FastIO` を渡せます。全て読めたら `build` して `true` を返し、失敗したら `false` を返します。標準入力の版と `vector` の版は戻り値がありません。
- `std::vector<int>` の版は、長さ $N-1$（入力と同じ並び）と長さ $N$ の両方に対応します。長さ $N$ では根の位置の要素を無視します。
- $N=1$ では入力を消費しません。

正しい木が前提です。親の番号が子より大きくても構いません。辺の重みは $1$ で、既定は無向辺、`directed` を真にすると親から子への有向辺です。辺 ID は読み込み順です。構築を含めて $O(N)$ 時間・空間です。標準入力が途中で尽きたときと、`Reader` 版が失敗したときの挙動は、既存の `read` 系と同じです。構築前で辺のない木にだけ使います。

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

## Verify

- 直径: AOJ GRL_5_A（`tests/verify/tree/GRL_5_A.test.cpp`、`get_diameter_length`）と Library Checker Tree Diameter（`tests/verify/tree/tree_diameter.test.cpp`、`get_tree_diameter`）
- 各頂点の最遠距離: AOJ GRL_5_B（`tests/verify/tree/GRL_5_B.test.cpp`、`get_eccentricities`）
- 部分木の区間: Library Checker Vertex Add Subtree Sum（`tests/verify/tree/vertex_add_subtree_sum.test.cpp`、`get_order` と `get_subtree_range`）。親の配列は `read_parents(0)` で読みます。
- 親配列の入力: Library Checker Lowest Common Ancestor（`tests/verify/tree_features/lca.test.cpp` と `tests/verify/tree_features/static_lca.test.cpp`）。前者は `read_parents(0, true)`、後者は `FastIO` を渡した `read_parents(io, 0, true)` で、親から子への有向木として読みます。
- `FastIO` での入力と、任意の頂点からの距離: AtCoder ABC070 D（`tests/verify/contest_graph_io/abc070_d.test.cpp`）。`read_weighted_undirected(io)` で読み、小文字の `dijkstra(k - 1, false)` で距離を求めます。
- 回帰テスト: `tests/tree.cpp`（各操作と、`read` の `padding`、負の重みを含む外向き木、`read_parents` の各版）と `tests/contest_graph_io.cpp`。後者は、`FastIO` を渡した `read_parents` のほか、`FastIO` を渡した `read_weighted_undirected` と `read_directed` で `Tree` を構築できること、重みなしの入力を `Tree<__int128>` で読めることを確認します。
- 標準入力の共有: `tests/unified_io.cpp`。`INT(n, m)` の後に `Graph` の辺入力を 2 件、続けて `Tree` の辺入力と `read_parents()` を読み、通常版と `INPUT_FASTIO` 版で同じ結果になることを確認します。
