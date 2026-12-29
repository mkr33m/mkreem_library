---
title: Graph
documentation_of: //Graph/Graph.hpp
---

## 概要

辺を追加して隣接リストのグラフを作り、最短路、DAG の処理、強連結成分分解、閉路の復元、最小全域森などを求めます。頂点は $0$ 始まりの整数、`T` は辺の重みと距離の型です。C++17 以降で使えます。

最短路は、辺の重みで API を選びます。

| 条件 | 使う API |
| --- | --- |
| 重みなし（辺数が最短） | `BFS` |
| 重みが $0$ か $1$ | `BFS01` |
| 重みが非負 | `Dijkstra` |
| 負の重みがある（始点が一つ） | `bellman_ford` / `bellman_ford_with_negative_cycle` |
| 全頂点対の距離（$N$ が小さいとき） | `warshall_floyd` |
| 終点が一つで、経路も欲しい（確定したら探索を止める） | `bfs_to` / `bfs01_to` / `dijkstra_to` |
| 辺数が最短の経路の本数 | `count_shortest_paths`（重みは無視） |
| 正の整数重みの最短路の本数 | `count_weighted_shortest_paths` |
| 正の整数重みで、最短路になる辺だけの DAG | `shortest_path_dag` |
| DAG の最長路・経路数 | `dag_longest_path` / `dag_path_count` |

`BFS`、`BFS01`、`Dijkstra`、小文字の `bfs`、`bfs01`、`dijkstra`、`count_shortest_paths` などは、始点を複数まとめて渡す多始点にも対応します。大文字の `BFS`、`BFS01`、`Dijkstra` は `std::pair`（距離と直前の辺）、小文字は `SearchResult` を返し、`trace = false` で直前の辺の配列を省けます。

入力は、読み取り器を渡さない版（`read(M, ...)`、名前付きの `read_undirected`、`read_weighted_directed` など）と、[FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) などの読み取り器を渡す版があります。渡さない版は [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に従い、既定は `std::cin`、`#define INPUT_FASTIO` なら `FastIO` で読みます。`INT(n, m); Graph<> g(n); g.read_undirected(m);` とそのまま書けます。詳しくは「入力」の節にあります。

## 使用例

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<long long> g(4);
    g.add_edge(0, 1, 2);           // 無向辺。辺 ID 0
    g.add_directed_edge(1, 2, 3);  // 有向辺 1 → 2。辺 ID 1
    g.add_directed_edge(2, 3, 1);  // 有向辺 2 → 3。辺 ID 2

    auto [dist, prev] = g.Dijkstra(0);
    // dist == {0, 2, 5, 6}
    auto route = g.path(0, 3, prev);
    // route は辺 0→1、1→2、2→3 の列。各辺の id は 0, 1, 2

    auto [far, none] = g.Dijkstra(3);
    // 3 から出る辺はないので far == {max, max, max, 0}（max は到達不能の値）
    auto empty = g.path(3, 0, none);
    // empty は空（到達不能）

    std::cout << dist[3] << ' ' << route.size() << '\n';  // 6 3
}
```

多始点の最短路、DAG、閉路の復元は次のように使います。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    // 多始点: 各頂点について、0 から・3 からの最短距離の小さい方
    Graph<int> h(5);
    h.add_directed_edge(0, 1, 4);
    h.add_directed_edge(3, 1, 1);
    h.add_directed_edge(1, 2, 2);
    auto [d, p] = h.Dijkstra({0, 3});
    // d == {0, 1, 3, 0, max}。頂点 4 には到達できない
    auto r = h.path(2, p);
    // r は辺 3→1、1→2。始点（直前の辺がない頂点）まで戻る

    // DAG: 辺の重みの和が最大の経路
    Graph<int> dag(4);
    dag.add_directed_edge(0, 1, 2);
    dag.add_directed_edge(0, 2, 5);
    dag.add_directed_edge(1, 3, 4);
    dag.add_directed_edge(2, 3, 3);
    auto order = dag.topological_sort();
    // order.order == {0, 1, 2, 3}, is_dag == true, unique == false
    auto [longest, from] = dag.dag_longest_path(0);
    // longest == {0, 2, 5, 8}。頂点 3 へは 0→2→3（重み 8）が最長

    // 閉路: 有向グラフなら true
    Graph<int> cyc(3);
    cyc.add_directed_edge(0, 1);
    cyc.add_directed_edge(1, 2);
    cyc.add_directed_edge(2, 0);
    auto cycle = cyc.find_cycle(true);
    // cycle.size() == 3。辺は 0→1、1→2、2→0 の順

    std::cout << d[2] << ' ' << longest[3] << ' ' << cycle.size() << '\n';  // 3 8 3
}
```

`FastIO` で重み付き有向グラフを読み、始点から終点への最短路を出力する例です。頂点が $0$ 始まりの入力なので、`padding` は $0$ です。

```cpp
#include "Graph/Graph.hpp"
#include "Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, m, s, t;
    if (!io.read(n, m, s, t)) return 1;
    Graph<long long> g(n);
    if (!g.read_weighted_directed(io, m, 0)) return 1;  // 各行 u v w
    const auto route = g.dijkstra_to(s, t);
    if (!route.reachable()) {
        io.write(-1);
        return 0;
    }
    io.writeln(route.distance, route.path.size());
    for (const auto& e : route.path) io.writeln(e.from, e.to);
}
```

入力 `3 3 0 2`、`0 1 4`、`1 2 3`、`0 2 9`（各行は改行区切り）では、`7 2`、`0 1`、`1 2` を各行に出力します。

## 操作早見表

$N$ は頂点数、$M$ は `add_edge` と `add_directed_edge` で追加した辺の本数です。無向辺は隣接リストに二つ入りますが、$M$ は $1$ 本と数えます。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `Graph(N)` | 頂点数 $N$、辺なしのグラフを作る | $O(N+1)$ |
| `add_edge(u, v, w)` / `add_directed_edge(u, v, w)` | 無向辺 / 有向辺を追加する（既定の重みは $1$） | 償却 $O(1)$ |
| `read(M, weighted, directed, padding)` | 標準入力（`Input.hpp` の設定に従う）から $M$ 本の辺を読む | 償却 $O(M+1)$ |
| `read_undirected` / `read_directed` / `read_weighted_undirected` / `read_weighted_directed` | 向きと重みを名前で選んで $M$ 本読む。`FastIO` などを渡す版は読めたかを返す | 償却 $O(M+1)$ |
| `size()` / `edge_count()` | 頂点数 / 辺数 | $O(1)$ |
| `operator[](v)` | 頂点 `v` から出る辺の列 | $O(1)$ |
| `edges()` | 辺 ID 順に一辺一要素の配列 | $O(N+M+1)$ |
| `reversed()` | 辺の向きを逆にした新しいグラフ（辺 ID は保つ） | $O(N+M+1)$ |
| `BFS` | 各辺を長さ $1$ として最短距離と直前の辺 | $O(S+N+M)$ |
| `BFS01` | 重み $0$ か $1$ の最短距離と直前の辺 | $O(S+N+M)$ |
| `Dijkstra` | 非負重みの最短距離と直前の辺 | 64 bit 以下の整数型: $O(S+(N+M)w)$、他: $O(S+(N+M)\log(N+M+2))$ |
| `bfs` / `bfs01` / `dijkstra` | 小文字版。`SearchResult` を返し、`trace` で直前の辺を省ける | 大文字と同じ |
| `bfs_to` / `bfs01_to` / `dijkstra_to` | 終点が確定したら止め、距離と経路を `Route` で返す | 上界は大文字と同じ |
| `bellman_ford` | 負辺ありの最短距離と、負閉路が影響するか | $O(N(M+1))$ |
| `bellman_ford_with_negative_cycle` | 同上。頂点ごとの影響の有無も返す | $O(N(M+1))$ |
| `warshall_floyd` | 全頂点対の最短距離 | $O(N^3+M)$ |
| `path(start, target, prev)` / `path(target, prev)` | 最短路探索の `prev` から辺列を復元 | 経路長 $k$ に対し $O(k+1)$ |
| `count_shortest_paths` | 辺数が最短の経路の本数（重みは無視） | $O(S+N+M)$ |
| `count_weighted_shortest_paths` | 正の整数重みの最短距離と、その経路の本数 | `Dijkstra` と同じ |
| `shortest_path_dag(starts, target)` | 正の整数重みの最短路になる辺だけの DAG | `Dijkstra` と同じ |
| `topological_sort(lexicographical)` | トポロジカル順序と、DAG か・一意か | $O(N+M)$、辞書順は $O(M+N\log(N+2))$ |
| `dag_longest_path(start)` | DAG の最長路（重みの和が最大） | $O(N+M)$ |
| `dag_path_count(start)` | DAG の `start` からの経路数 | $O(N+M)$ |
| `find_cycle(directed)` | 閉路を一つ辺列で返す | $O(N+M)$ |
| `scc_ids()` | 強連結成分の個数と、頂点ごとの成分番号（辺の向きに沿ったトポロジカル順） | $O(N+M)$ |
| `scc(deduplicate)` | 成分番号、成分ごとの頂点列、成分を縮約した DAG、閉路の有無 | $O(N+M)$ |
| `SCC::can_reach_cycle()` | 各成分から有向閉路へ到達できるか（自身を含む） | $O(N+M)$ |
| `connected_components()` | （弱）連結成分 | $O((N+M)\alpha(N))$ |
| `bipartite_coloring()` | 二部グラフの $0/1$ 彩色 | $O(N+M)$ |
| `minimum_spanning_forest()` | 最小全域森（Kruskal 法） | $O(M\log(M+2)+(N+M)\alpha(N))$ |

$S$ は多始点で渡した始点列の長さで、重複した始点も数えます（単一始点なら $1$）。`Dijkstra` の $w$ は `T` のビット幅です。時間の式の $+1$ や $+2$ は、$N=0$ や $M=0$ でも定数時間が必要なことを表します。

## 仕様

```cpp
template <typename T = int>
struct Graph;
```

頂点番号は $[0,N)$ です。`T` は辺の重みと距離の型で、`BFS` でも距離は `T` で返します。辺の追加では端点を検査しません。探索の始点などは一部を `assert` で検査します。いずれも範囲内の番号を渡してください。

## 辺

```cpp
struct Edge {
    int from, to;
    T cost;
    int id;

    Edge();
    Edge(int from, int to, T cost = 1, int id = -1);
    bool operator<(const Edge &rhs) const;
    friend std::ostream& operator<<(std::ostream& os, const Edge& e);
};
```

`from`, `to` は端点、`cost` は重み、`id` は追加順の辺 ID です。無向辺の二方向は同じ ID を共有します。デフォルト構築では全フィールドを $-1$ にします。比較は重みだけを比較し、ストリーム出力は端点・重み・ID を表示します。

## コンストラクタと隣接リスト

```cpp
Graph() = default;
Graph(int N);
void add_edge(const int& u, const int& v, T w = 1);
void add_directed_edge(const int& u, const int& v, T w = 1);
void read(const int& M, bool weighted = false, bool directed = false, int padding = 1);
int size() const;
int edge_count() const;
const std::vector<Edge>& operator[](int v) const;
std::vector<Edge>& operator[](int v);
std::vector<Edge> edges() const;
Graph reversed() const;
```

- `Graph(N)` は $N\ge0$ 頂点で辺のないグラフを作ります。時間・空間 $O(N+1)$。デフォルト構築では頂点数 $0$ のグラフを作ります。
- `add_edge` は無向辺、`add_directed_edge` は有向辺を追加します。追加は償却 $O(1)$ 時間です。無向辺は両端の隣接リストに同じ ID で入ります。自己ループを `add_edge` で追加すると、同じ頂点の隣接リストに二本入ります。
- `add_edge` の引数に、隣接リストの要素（`g[v][i].to` など）を渡しても安全です。端点は、隣接リストが再確保される前に読み取ります。ただし、追加すると `g[v]` への参照やイテレータは使えなくなることがあります。
- `read` は標準入力（[Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に従います）から `M` 本の辺を追加します。各行を `u v` または `weighted` が真なら `u v w` として読み、両端から `padding` を引きます。`directed` が真なら有向辺として追加します。償却 $O(M+1)$ 時間です。名前付きの版と読み取り器を渡す版は、次の「入力」の節にあります。
- `size` は頂点数、`edge_count` は辺数、`operator[]` は隣接リストへの参照を $O(1)$ 時間で返します。直接変更する場合は端点と辺 ID の整合性を保つ必要があります。
- `edges` は辺 ID 順に一辺につき一要素を返します。無向辺では端点の大きい方から出る向きが残ります。全隣接リストを走査するため時間 $O(N+M+1)$、返り値の空間 $O(M+1)$ です。
- `reversed` は全ての辺の向きを逆にしたグラフを返します。辺 ID、重み、`is_weighted` は保たれます。無向辺は両方向とも残るので、向きの入れ替えで形は変わりません。

公開フラグ `is_weighted` の初期値は偽で、重みが $1$ 以外の辺を加えたとき、または重み付き入力を読んだときに真になります。グラフの保持空間は $O(N+M+1)$ です。

## 入力

```cpp
// 標準入力から読む（既定は std::cin、INPUT_FASTIO なら FastIO）。戻り値はない。
void read(const int& M, bool weighted = false, bool directed = false, int padding = 1);
void read_undirected(int m, int padding = 1);
void read_directed(int m, int padding = 1);
void read_weighted_undirected(int m, int padding = 1);
void read_weighted_directed(int m, int padding = 1);

// 読み取り器 io から読む。M 本読めたら true。
template <class Reader>
bool read(Reader& io, int m, bool weighted = false, bool directed = false, int padding = 1);
template <class Reader> bool read_undirected(Reader& io, int m, int padding = 1);
template <class Reader> bool read_directed(Reader& io, int m, int padding = 1);
template <class Reader> bool read_weighted_undirected(Reader& io, int m, int padding = 1);
template <class Reader> bool read_weighted_directed(Reader& io, int m, int padding = 1);
```

`read_*` は `read(m, weighted, directed, padding)` の短い書き方です。名前の `undirected` / `directed` が辺の向き、`weighted` が重み付き（各行 `u v w`）です。重みなしの辺は重み $1$ で追加します。どの版も、各行の両端から `padding` を引きます。既定は $1$（頂点が $1$ 始まりの入力）で、$0$ 始まりなら $0$ を渡します。

- 読み取り器を渡さない版は、[Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) が決める標準入力から読み、戻り値がありません。設定がなければ `std::cin`、`FastIO.hpp` を include して `#define INPUT_FASTIO` してから `Input.hpp` を include すれば `FastIO` です（`INT(n, m);` の直後でも、先読みで食い違わずに続きを読めます）。`Graph.hpp` を先に include してもよいですが、使う前に設定し、全翻訳単位で同じにします。入力が尽きたら、そこで黙って止まります。それまでに読んだ辺は追加済みです。
- 読み取り器を渡す版は、`m` 本全て読めたら `true` を返します。途中で読めなくなったら `false` を返し、読み切れなかった行の辺は追加しません。それ以前の辺は残ります。
- 読み取り器は、`int` の変数二つを受ける `io.read(u, v)`（重み付きならさらに `T` の変数を受ける `io.read(w)`）で読み、成功を `bool` に変換できる値で返す型です。独自の読み取り器では、`io.read(int&)` の呼び出しも式として `bool` に変換できる必要があります。[FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) をそのまま渡せます。`std::cin` などの `std::istream` は渡せません。
- `FastIO` を引数で明示的に渡す場合、重みを `io.read` で読むので、`T` は `bool` 以外の 64 bit 以下の整数型である必要があります。名前付きの `read_undirected` / `read_directed` は重みを読まないので、`Graph<double>` や `Graph<__int128>` でも `FastIO` を渡して読めます。汎用の `read(io, m, ...)` は、実行時に `weighted = false` でも重みを読む分岐までコンパイルするので、重み付きと同じ制約になります。
- 読み取り器を省略した高速モード（`INPUT_FASTIO`）では、重みも `Input` を経由して読みます。そのため `Graph<double>` の `read_weighted_*` のように、整数以外の `T` も読めます。`double` や `__int128_t` は、同じバッファから空白区切りの 1 語を取り出して変換します。上の `FastIO` を明示的に渡す場合の制約は、この形には当てはまりません。
- 明示的に渡す版の仕様は従来どおりです。`FastIO` はバッファに先読みするので、同じ入力に `std::cin` や `scanf`、別の `FastIO` を混在させません。通常時（`INPUT_FASTIO` なし）は `std::cin` / `std::cout` と併用できます。高速モードでは、標準入出力が共有の `FastIO` を使うので、直接 `std::cin` / `std::cout` を併用しないでください。

コンテスト中は、読み取り器を渡さない書き方が短く済みます。

```cpp
#include "Graph/Graph.hpp"
#include "Others/FastIO.hpp"
#define INPUT_FASTIO
#include "Others/Input.hpp"

// 以下は main の中身
INT(n, m);
Graph<> g(n);
g.read_undirected(m);   // 頂点は 1 始まり
out(g.edge_count());
```

入力 `3 2`、`1 2`、`2 3` では `2` を出力します。読み取り器を明示する版は、次のとおりです。

```cpp
#include "Graph/Graph.hpp"
#include "Others/FastIO.hpp"

int main() {
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 1;       // 入力が空なら 1 で終了
    Graph<> g(n);
    if (!g.read_undirected(io, m)) return 1;  // 頂点は 1 始まり。足りない行があれば false
    io.write(g.edge_count());
}
```

入力は同じで、出力も `2` です。

## 最短路と経路復元

```cpp
using Paths = std::pair<std::vector<T>, std::vector<Edge>>;

Paths BFS(const int& start) const;
Paths BFS(const std::vector<int>& starts) const;
Paths BFS(std::initializer_list<int> starts) const;
Paths BFS01(const int& start) const;        // starts 版も同様
Paths Dijkstra(int start) const;            // starts 版も同様
std::pair<std::vector<T>, bool> bellman_ford(int start) const;
std::vector<Edge> path(const int& start, const int& target, const std::vector<Edge>& prev) const;
std::vector<Edge> path(int target, const std::vector<Edge>& prev) const;
```

`BFS`, `BFS01`, `Dijkstra` は距離配列と、各頂点への経路上の直前の辺の配列をこの順に返します。始点の距離は $0$、到達不能な頂点の距離は `std::numeric_limits<T>::max()` です。始点と到達不能な頂点の直前の辺はデフォルト構築された `Edge`（`id` が $-1$）です。

| 操作 | 重みと戻り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `BFS` | 各辺を長さ $1$ として幅優先探索します。重みは無視します。 | $O(S+N+M)$ | $O(N)$ |
| `BFS01` | 重み $0,1$ を許す deque を使った探索です。 | $O(S+N+M)$ | 上界 $O(N+M)$ |
| `Dijkstra` | 非負重みを処理します。`T` が 64 bit 以下の整数型なら radix heap、それ以外は `priority_queue` です。 | 64 bit 以下の整数型 $O(S+(N+M)w)$、他 $O(S+(N+M)\log(N+M+2))$ | $O(N+M)$ |
| `bellman_ford` | 負辺を許します。距離配列と、始点から到達可能な負閉路が検出されたかを返します。無向辺は二方向に緩和します。 | $O(N(M+1))$ | $O(N)$ |

### 多始点

`starts` に頂点の列（`std::vector<int>` または `{0, 3}` のような波括弧）を渡すと、全ての始点を距離 $0$ として同時に探索し、各頂点について、各始点からその頂点への最短距離（有向グラフでは辺の向きに沿った距離）の最小値を返します。重複した始点は無視しますが、始点列の長さ $S$ の走査に $O(S)$ かかります。空の列を渡すと全頂点が到達不能になります。始点の頂点番号は `assert` で検査します。

多始点の `prev` は、どの始点から来たかを持ちません。経路は `path(target, prev)` で復元します。この版は `prev` の直前の辺をたどり、直前の辺がない頂点（始点）で止まって、始点側から順の辺列を返します。到達不能な頂点や、始点自身では空です。始点を指定する `path(start, target, prev)` は、単一始点の探索結果に使います。到達不能、または `start == target` なら空です。経路長 $k$ に対して時間・出力空間は $O(k+1)$ です。

### 距離の上限と番兵

到達不能の番兵は `T` の最大値です。そのため、距離が `T` の最大値以上になる頂点は到達不能と区別できません。

- `Dijkstra` は、加算すると `T` の最大値を超える辺をたどらず、最大値と等しくなる距離も更新しません。そのような頂点は到達不能のままです。
- `BFS01` も、距離が `T` の最大値になる頂点は到達不能のままです。
- `BFS` は、`T` が `int` より小さい整数型のとき、距離が最大値になる頂点を作ろうとすると `std::overflow_error` を送出します。`int` 以上の型では頂点数が距離の上界なので問題になりません。
- 距離の加算が `T` に収まり、有限の距離が番兵と衝突しないようにしてください。

### 重みの前提

- `BFS01` は、走査した辺（到達可能な頂点から出る辺）の重みが $0$ か $1$ であることを `assert` で検査します（`NDEBUG` では検査しません）。
- `Dijkstra` は、走査した辺の重みが負だと `std::invalid_argument` を送出します。検査されるのは、到達可能な頂点から出る辺だけです。

### 小文字版と終点での打切り

```cpp
struct SearchResult {
    std::vector<T> dist;
    std::vector<Edge> prev;
    bool reachable(int v) const;
    std::vector<Edge> path_to(int v) const;
};
struct Route {
    T distance;
    std::vector<Edge> path;
    bool reachable() const;
};

template <class Sources = std::initializer_list<int>>
SearchResult bfs(const Sources& starts, bool trace = true) const;   // bfs01, dijkstra も同様
template <class Sources = std::initializer_list<int>>
Route bfs_to(const Sources& starts, int target, bool trace = true) const;   // bfs01_to, dijkstra_to も同様
```

`bfs`、`bfs01`、`dijkstra` は大文字の `BFS`、`BFS01`、`Dijkstra` と同じ探索を、`SearchResult` で返します。`starts` は頂点一つ（`g.dijkstra(0)`）、`std::vector<int>`、`{0, 3}` のいずれかで、多始点の扱い、番兵、重みの前提は大文字と同じです。

- `dist` は大文字の距離配列と同じです。`reachable(v)` は `v` の距離が到達不能の値（`T` の最大値）でないかを返します。
- `path_to(v)` は、始点側から順の辺列を返します。`v` が始点か到達不能なら空です。`Graph` を参照せず、`SearchResult` だけで復元できます。
- `trace` が真（既定）なら `prev` に直前の辺を持ちます。偽なら `prev` は空で、$N$ 個の `Edge` を確保しません。この場合の `path_to` は `std::logic_error` を送出するので、距離だけが必要なときに使います。
- `bfs_to`、`bfs01_to`、`dijkstra_to` は、`target` の距離が確定した時点で探索を止めます。`distance` は始点から `target` までの距離で、到達不能なら `T` の最大値です。`reachable()` は、`distance` が到達不能の値でないかを返します。他の頂点の途中の距離は返しません。
- `Route::path` は、`target` が始点か到達不能なら空です。`trace` が偽でも空になるので、`trace = false` では `distance` だけを使います。
- 打ち切っても、最悪の時間は大文字と同じです。各呼び出しで距離配列 $O(N)$ を確保するので、同じ始点から多数の終点を調べるときは、`dijkstra` を一度だけ呼んで `dist` を引きます。
- `Dijkstra` の負の重みや `BFS01` の重みの検査は、止める前に走査した辺だけが対象です。`target` の頂点から出る辺は走査しません。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<long long> g(4);
    g.add_edge(0, 1, 5);  // 辺 ID 0
    g.add_edge(1, 2, 2);  // 辺 ID 1
    g.add_edge(0, 2, 9);  // 辺 ID 2。頂点 3 は孤立

    auto all = g.dijkstra({0, 3});        // 多始点。dist == {0, 5, 7, 0}
    auto route = g.dijkstra_to(0, 2);     // route.distance == 7
    // route.path は辺 0→1（ID 0）、1→2（ID 1）
    auto light = g.dijkstra(0, false);    // prev を作らない
    // light.reachable(3) == false。light.path_to(2) は std::logic_error

    std::cout << all.dist[2] << ' ' << route.path.size() << ' ' << route.reachable() << '\n';  // 7 2 1
}
```

## 辺数が最短の経路の本数

```cpp
template <class Count = long long>
std::pair<std::vector<T>, std::vector<Count>> count_shortest_paths(int start) const;
// starts 版（std::vector<int>、std::initializer_list<int>）もある
```

辺の重みを無視し、辺数が最小の経路が何本あるかを数えます。戻り値は、`BFS` と同じ距離配列（辺数）と、各頂点までの経路の本数です。始点の本数は $1$、到達不能な頂点は $0$ です。平行辺は別々に数えます。多始点では、各頂点への辺数の最短距離を達成する相異なる始点だけについて、その始点からの本数を合算します（最短距離より長くなる始点は数えません）。時間 $O(S+N+M)$、追加空間 $O(N)$ です。

`Count` が有界な整数型で、和が表せる範囲を超えると `std::overflow_error` を送出します（128 bit 整数でこの検査が働くかは、処理系の `std::numeric_limits` の扱いによります）。本数が $2^{63}$ を超えそうなら `count_shortest_paths<__int128_t>(start)` のように `Count` を広げます。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<int> g(4);
    g.add_directed_edge(0, 1);
    g.add_directed_edge(0, 2);
    g.add_directed_edge(1, 3);
    g.add_directed_edge(2, 3);
    g.add_directed_edge(2, 3);  // 平行辺は別の経路
    auto [hops, ways] = g.count_shortest_paths(0);
    // hops == {0, 1, 1, 2}、ways == {1, 1, 1, 3}
    std::cout << ways[3] << '\n';  // 3
}
```

## 正の整数重みの経路数と最短路 DAG

```cpp
template <class Count = long long, class Sources = std::initializer_list<int>>
std::pair<std::vector<T>, std::vector<Count>> count_weighted_shortest_paths(const Sources& starts) const;

struct ShortestPathDAG {
    std::vector<T> dist;
    std::vector<int> vertices;
    std::vector<std::vector<Edge>> out;
    bool contains(int v) const;
};
template <class Sources = std::initializer_list<int>>
ShortestPathDAG shortest_path_dag(const Sources& starts, int target = -1) const;
```

どちらも、辺の重みを使った最短路を扱います。`T` は整数型（浮動小数点数は `static_assert` で拒否）で、走査する辺の重みが全て $1$ 以上である必要があります。重みが $0$ か負の辺を走査すると `std::invalid_argument` を送出します。重みが正なら、`Dijkstra` で距離が確定した順が、最短路になる辺だけを集めた DAG のトポロジカル順になります。`starts` は小文字の `dijkstra` と同じく、頂点一つ、`std::vector<int>`、`{0, 3}` のいずれかです。

- `count_weighted_shortest_paths` は、`Dijkstra` と同じ距離配列と、その距離を達成する経路の本数を返します。始点の本数は $1$、到達不能な頂点は $0$ です。平行辺は別々に数えます。多始点では、各頂点への最短距離を達成する全ての始点からの本数を合算します。
- `Count` は `count_shortest_paths` と同じ扱いで、有界な整数型で和が範囲を超えると `std::overflow_error` を送出します。既定の `long long` では本数が $2^{63}$ 以上になると溢れるので、超えそうなら `Count` を広げます。`ModInt1000000007` のような剰余の型も指定でき、その場合は桁あふれの検査をしません。
- `shortest_path_dag` は、始点から到達できる頂点と、最短路上の辺（`dist[to] == dist[from] + cost` を満たす辺）を返します。`vertices` は距離の小さい順の頂点列で、そのままトポロジカル順です。距離が等しい頂点の順は決まっていません。`out[v]` は `v` から出る最短路上の辺で、平行辺は別々に入り、`id` は元の辺 ID です。無向辺は、距離が増える向きだけが入ります。`contains(v)` は `v` が DAG に含まれるかです。
- `target` を指定すると、始点から `target` への最短路のどれかに含まれる頂点と辺だけに絞ります。`target` へ届かない頂点は `vertices` から除かれ、`out` は長さ $N$ のままで、その頂点の `out[v]` は空になります。また、`dist` も到達不能の値（`T` の最大値）になります。つまり `target` を指定したときの `dist` は、全頂点の最短距離ではありません。`target` に到達できなければ `vertices` は空です。`target` は $-1$（絞らない）または $[0,N)$ とし、`assert` で検査します。
- 時間は `Dijkstra` と同じで、DAG の構築に $O(N+M)$、追加空間 $O(N+M)$ です。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<long long> g(5);
    g.add_edge(0, 1, 1);  // 辺 ID 0
    g.add_edge(0, 2, 1);  // 辺 ID 1
    g.add_edge(1, 3, 2);  // 辺 ID 2
    g.add_edge(2, 3, 2);  // 辺 ID 3
    g.add_edge(3, 4, 1);  // 辺 ID 4
    g.add_edge(0, 3, 5);  // 辺 ID 5。最短路にならない

    auto [dist, ways] = g.count_weighted_shortest_paths(0);
    // dist == {0, 1, 1, 3, 4}、ways == {1, 1, 1, 2, 2}
    auto dag = g.shortest_path_dag(0, 3);
    // 頂点 3 への最短路になる頂点 0, 1, 2, 3 だけ。頂点 4 は含まない
    // dag.out[0] は辺 ID 0 と 1、dag.out[1] は ID 2、dag.out[2] は ID 3、dag.out[3] は空
    std::cout << ways[4] << ' ' << dag.vertices.size() << ' ' << dag.contains(4) << '\n';  // 2 4 0
}
```

## 負閉路

```cpp
std::pair<std::vector<T>, std::vector<bool>> bellman_ford_with_negative_cycle(int start) const;
std::pair<std::vector<T>, bool> bellman_ford(int start) const;
```

`bellman_ford_with_negative_cycle` は距離配列と、各頂点が負閉路の影響を受けるかを返します。始点から到達可能な負閉路を通る、またはそこから到達できる頂点は影響を受け、距離は `std::numeric_limits<T>::lowest()` です。それ以外の頂点は、有限なら最短距離、到達不能なら `std::numeric_limits<T>::max()` です。`bellman_ford` は同じ配列と、影響を受ける頂点が一つでもあるかを返します。

- 負の無向辺は、その辺の往復で負閉路を作ります。
- 始点から到達できない負閉路は結果に影響しません。
- 整数型では 64 bit まで内部で 128 bit に広げて計算します。最終的な有限距離が `T` の範囲（最大値は到達不能と衝突するため含まない）に収まらないと `std::overflow_error` を送出します。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<int> g(5);
    g.add_directed_edge(0, 1, 5);
    g.add_directed_edge(1, 2, -1);
    g.add_directed_edge(2, 1, -1);  // 1 と 2 の負閉路
    g.add_directed_edge(2, 3, 2);   // 閉路から出る辺
    // 頂点 4 には辺がない
    auto [dist, affected] = g.bellman_ford_with_negative_cycle(0);
    // affected == {false, true, true, true, false}
    // dist[0] == 0、dist[1..3] は INT_MIN、dist[4] は INT_MAX（到達不能）
    std::cout << g.bellman_ford(0).second << '\n';  // 1
}
```

## 全頂点対

```cpp
std::vector<std::vector<T>> warshall_floyd() const;
```

$N\times N$ の距離行列を返します。到達不能は `std::numeric_limits<T>::max()`、`d[v][v]` は通常 $0$ です。時間 $O(N^3+M)$、空間 $O(N^2)$ です。負閉路があると、閉路上の頂点 `v` で `d[v][v] < 0` になります。負閉路に影響される組の値は保証しません。`T` の最大値以上になる距離は、到達不能と同じ値です。符号付き 64 bit までの整数型で負辺があるときは、途中の値が `T` を超える経路も扱います。平行辺は最小の重みを使い、自己ループの負の重みは `d[v][v]` に反映されます。

## DAG

```cpp
struct TopologicalOrder {
    std::vector<int> order;
    bool is_dag = true, unique = true;
};
TopologicalOrder topological_sort(bool lexicographical = false) const;
Paths dag_longest_path(int start = -1) const;
template <class Count = long long>
std::vector<Count> dag_path_count(int start) const;
```

- `topological_sort` は、全ての辺で `from` が `to` より前に来る頂点の並びを `order` に返します。`unique` は、取り出せる候補が常に一つだけ（順序が一意）なら真です。`lexicographical` が真なら、候補のうち番号の小さい頂点を先に取り、辞書順最小の順序になります。時間は $O(N+M)$、`lexicographical` が真なら $O(M+N\log(N+2))$ です。
- 閉路があると `is_dag` と `unique` は偽になり、`order` には取り出せた頂点だけが入ります。無向辺は両方向に入るため、無向辺が一本でもあれば閉路扱いです。
- 頂点数 $0$ のグラフは DAG で、`order` は空、`unique` は真です。
- `dag_longest_path(start)` は、辺の重みの和が最大の経路を求めます。負の重みも使えます。`start` を指定すると、`start` から到達可能な頂点の距離が有効で、到達不能な頂点の距離は `std::numeric_limits<T>::lowest()` です。`start = -1`（既定）なら全頂点を始点候補とし、長さ $0$ の経路を認めるので、距離は $0$ 以上です。`path(target, prev)` で辺列を復元します。DAG でないと `std::invalid_argument` を送出します。距離の型が有界な整数型で加算が桁あふれすると `std::overflow_error` です。
- `dag_path_count(start)` は、`start` から各頂点への経路（辺の列）の本数を返します。`start` 自身は長さ $0$ の経路が一本で $1$、平行辺は別々に数えます。DAG でないと `std::invalid_argument`、`Count` が有界な整数型で桁あふれすると `std::overflow_error` を送出します。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<int> g(4);
    g.add_directed_edge(0, 1);
    g.add_directed_edge(0, 2);
    g.add_directed_edge(1, 3);
    g.add_directed_edge(2, 3);
    auto lex = g.topological_sort(true);
    // lex.order == {0, 1, 2, 3}、is_dag == true、unique == false
    auto ways = g.dag_path_count(0);
    // ways == {1, 1, 1, 2}
    auto [longest, from] = g.dag_longest_path();
    // start 省略。longest == {0, 1, 1, 2}。頂点 3 へは 0→1→3 か 0→2→3（辺数 2）
    std::cout << ways[3] << ' ' << longest[3] << '\n';  // 2 2
}
```

## 閉路の復元

```cpp
std::vector<Edge> find_cycle() const;
std::vector<Edge> find_cycle(bool directed) const;
```

閉路を一つ、辺の列で返します。閉路がなければ空です。辺 `e[i]` について `e[i].to == e[i+1].from` で、最後の辺の `to` は最初の辺の `from` です。返す辺は走査した向きで、`id` は元の辺 ID です。時間・空間 $O(N+M)$ で、再帰を使いません。

- `find_cycle(true)` は有向閉路を探します。有向辺だけのグラフに使います。
- `find_cycle(false)` は無向グラフの単純な閉路を探します。直前にたどった辺（同じ ID）だけを戻る辺として除くので、平行辺は長さ $2$、自己ループは長さ $1$ の閉路になります。無向辺だけのグラフに使います。
- 有向辺と無向辺が混在するグラフには対応しません。無向辺は両方向の有向辺として扱われるため、`find_cycle(true)` に無向辺を含めると、その辺の往復が長さ $2$ の閉路になります。
- 引数なしの `find_cycle()` は、有向辺（`add_directed_edge`、`read` の `directed`）が一本でもあれば有向、なければ無向として探します。純粋な有向・無向のグラフでは `find_cycle(directed)` と同じ結果です。曖昧さを避けるため、引数を明示することを勧めます。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<> g(4);
    g.add_edge(0, 1);   // ID 0
    g.add_edge(1, 2);   // ID 1
    g.add_edge(2, 0);   // ID 2
    g.add_edge(2, 3);   // ID 3
    auto cycle = g.find_cycle(false);
    // 隣接リストの順にたどるので、この例では辺 0→1、1→2、2→0（ID は 0, 1, 2）。頂点 3 は含まない
    std::cout << cycle.size() << '\n';  // 3
}
```

## 強連結成分分解

```cpp
std::pair<int, std::vector<int>> scc_ids() const;

struct SCC {
    std::vector<int> id;
    std::vector<std::vector<int>> groups, dag;
    std::vector<bool> has_cycle;

    int size() const;
    bool same(int u, int v) const;
    std::vector<bool> can_reach_cycle() const;
};
SCC scc(bool deduplicate = true) const;
```

互いに行き来できる頂点どうしを一つの成分にまとめます。辺の重みは使いません。無向辺は両方向の有向辺とみなすので、無向辺の両端は同じ成分に入ります。反復版の Tarjan 法で、再帰を使いません。時間・空間とも $O(N+M)$ です。

- `scc_ids()` は、成分の個数 `k` と、頂点ごとの成分番号 `ids`（各値は $[0,k)$）を返します。成分の数だけが要るときや、縮約した DAG が不要なときは、余分な割り当てをしないこちらを使います。
- `scc(deduplicate)` は次を持つ `Graph<T>::SCC` を返します。
    - `id`: `scc_ids()` の `ids` と同じです。
    - `groups[c]`: 成分 `c` の頂点を昇順に並べた列です。`groups` を番号順にそのまま出力すると、トポロジカル順の強連結成分の一覧になります。
    - `dag[c]`: 成分 `c` から出る辺の行き先の成分番号です。成分の内側の辺（自己ループも含む）は入りません。`deduplicate` が真（既定）なら同じ行き先は一度だけで、多重辺は一本にまとまります。偽なら元の辺一本につき一要素で、多重辺はそのまま残ります。
    - `has_cycle[c]`: 成分 `c` の中に有向閉路があるかです。頂点が二つ以上の成分、または自己ループのある一頂点の成分で真です。自己ループのない一頂点の成分は偽です。
    - `size()` は成分の個数、`same(u, v)` は `u` と `v` が同じ成分かです。
    - `can_reach_cycle()` は、各成分から有向閉路へ到達できるかを返します。その成分自身に閉路があれば真です。`dag` をたどって `has_cycle` が真の成分に着けるときも真です。時間 $O(N+M)$ です。

成分番号の向きは、成分をまたぐ辺 $u\to v$（`id[u] != id[v]`）で必ず `id[u] < id[v]` です。つまり、辺の始点側の成分ほど小さい番号です。`dag[c]` の行き先は全て `c` より大きいので、番号の昇順に走査すれば先行する成分から、降順なら後続する成分から DP できます。互いに到達できない成分どうしの番号の大小は決まっていません。

`can_reach_cycle` は、この番号の向きに頼っています。`scc()` が返した値をそのまま使ってください。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<> g(5);
    g.add_directed_edge(0, 1);
    g.add_directed_edge(1, 2);
    g.add_directed_edge(2, 1);  // 1 と 2 は互いに行き来できる
    g.add_directed_edge(2, 3);
    g.add_directed_edge(3, 3);  // 自己ループ
    g.add_directed_edge(3, 4);
    g.add_directed_edge(0, 3);
    g.add_directed_edge(0, 3);  // 多重辺

    auto [k, ids] = g.scc_ids();
    // k == 4、ids == {0, 1, 1, 2, 3}。成分をまたぐ辺 u → v では ids[u] < ids[v]

    auto s = g.scc();
    // s.groups == { {0}, {1, 2}, {3}, {4} }
    // s.dag[0] == {1, 2}。頂点 0 から成分 2（頂点 3）への辺は 2 本あるが 1 本にまとまる
    // g.scc(false).dag[0] == {1, 2, 2}
    // s.has_cycle == {false, true, true, false}。{1, 2} は大きさ 2、{3} は自己ループ
    auto reach = s.can_reach_cycle();
    // reach == {true, true, true, false}。成分 3（頂点 4）だけが閉路に着けない
    std::cout << k << ' ' << s.same(1, 2) << ' ' << int(reach[3]) << '\n';  // 4 1 0
}
```

## 連結成分と二部グラフ

```cpp
std::vector<std::vector<int>> connected_components() const;
std::optional<std::vector<int>> bipartite_coloring() const;
```

- `connected_components` は連結成分を頂点の列の配列で返します。有向辺は向きを無視する弱連結成分です。各成分内の頂点は昇順です。成分の並びは `UnionFind` の代表元の番号順で、最小の頂点番号の順とは限りません。
- `bipartite_coloring` は全頂点を $0/1$ に塗り分けた配列を返します。全ての辺の両端で色が異なれば成功で、そうでなければ `std::nullopt` です。連結成分ごとに最小の頂点番号の頂点を色 $0$ とします。有向辺は向きを無視します。自己ループがあると失敗します。

## 最小全域森

```cpp
template <class Sum>
struct SpanningForest {
    Sum cost;
    std::vector<int> edge_ids;
    int components;
};

template <class Sum = std::conditional_t<std::numeric_limits<T>::is_integer && sizeof(T) < 8,
                                         long long, T>>
SpanningForest<Sum> minimum_spanning_forest() const;
```

Kruskal 法で最小全域森を求めます。`cost` は採用した辺の重みの和、`edge_ids` は採用した辺の ID（重みの昇順、同じ重みなら ID の昇順の採用順）、`components` は元のグラフの連結成分数です。採用する辺は $N-\text{components}$ 本で、連結なら全域木になります。非連結でも各成分の最小全域木の和が得られます。

- 重みの和の型 `Sum` の既定値は、`T` が 64 bit 未満の整数型なら `long long`、それ以外は `T` です。各辺の重みが `Sum` に変換できることが前提です。`Sum` が有界な整数型で和が範囲を超えると `std::overflow_error` を送出します。
- 無向グラフを想定しています。有向辺も向きを無視して扱います（最小有向全域木ではありません）。負の重みも使えます。
- 時間 $O(M\log(M+2)+(N+M)\alpha(N))$、空間 $O(N+M)$ です。

```cpp
#include <iostream>
#include "Graph/Graph.hpp"

int main() {
    Graph<long long> g(5);
    g.add_edge(0, 1, 4);  // ID 0
    g.add_edge(1, 2, 1);  // ID 1
    g.add_edge(0, 2, 3);  // ID 2
    g.add_edge(3, 4, 7);  // ID 3。頂点 3, 4 は別の成分
    auto f = g.minimum_spanning_forest();
    // f.cost == 11、f.edge_ids == {1, 2, 3}、f.components == 2
    std::cout << f.cost << ' ' << f.components << '\n';  // 11 2
}
```

## 注意

- 頂点数 $N$ を最初に決める必要があります。辺を追加してから頂点を増やす API はありません。
- 辺 ID は `add_edge`、`add_directed_edge`、`read` で追加した順に $0$ から振られます。無向辺は一本で一つの ID です。
- `connected_components` と `minimum_spanning_forest` は内部で [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) を使うため、`Graph/Graph.hpp` は `DataStructure/UnionFind.hpp` を include します。
- 橋、関節点、二重辺連結成分は [Lowlink](https://mkr33m.github.io/mkreem_library/Graph/Lowlink.hpp.html)、二部グラフの最大マッチングと最小点被覆は [BipartiteMatching](https://mkr33m.github.io/mkreem_library/Graph/BipartiteMatching.hpp.html) を使います。
- 実装の確認は `tests/graph_extensions.cpp` で、全探索などの別実装と比較しています。強連結成分分解は `tests/connectivity_geometry.cpp` で、乱数で作った有向グラフの到達可能性と、`scc`、`scc_ids`、`can_reach_cycle` の結果を比べます。成分番号の向き、自己ループ、多重辺、隣接リストの要素を渡した `add_edge` も確認します。頂点数 $2\times10^5$ の一本道とその閉路でも動きます。
- 読み取り器を渡さない辺入力が `Input` の設定に従うことは `tests/unified_io.cpp` で確認しています。
- 名前付きの入力、小文字の最短路、正の整数重みの経路数と最短路 DAG は `tests/contest_graph_io.cpp` で確認しています。小さな有向・無向混在グラフを乱数で $1500$ 個作り、単純路を全て列挙した結果と、各 API の距離・経路・本数・DAG を比べます。`FastIO` での入力が途中で尽きる場合、`LLONG_MAX` に近い重み、重み $0$ の辺、本数の桁あふれ、`Graph<double>` も確認します。

## Verify

- 強連結成分分解: Library Checker Strongly Connected Components（`tests/verify/connectivity_geometry/scc.test.cpp`）。`FastIO` と `INPUT_FASTIO` を設定した `Input.hpp` を使い、`INT(n, m)` の直後に `read(m, false, true, 0)` で有向辺を読みます。`scc()` の成分数と `groups` を `out` でそのまま出力します。
- 最短路: Library Checker Shortest Path（`tests/verify/graph_extensions/shortest_path.test.cpp`）
- 最短路と `FastIO`: 同じ問題を `read_weighted_directed(io, m, 0)` と `dijkstra_to` で解きます（`tests/verify/contest_graph_io/shortest_path.test.cpp`）。
- 重み付きの経路数: AtCoder ABC021 C（`tests/verify/contest_graph_io/abc021_c.test.cpp`）。`count_weighted_shortest_paths<ModInt1000000007>` で本数を求めます。
- 最短路 DAG: AtCoder ABC375 G（`tests/verify/contest_graph_io/abc375_g.test.cpp`）。`shortest_path_dag(0, n - 1)` の `vertices` と `out` で、最短路が必ず通る辺を判定します。
- 有向閉路の復元: Library Checker Cycle Detection（`tests/verify/graph_extensions/cycle_detection.test.cpp`）
- 無向閉路の復元: Library Checker Cycle Detection (Undirected)（`tests/verify/graph_extensions/cycle_detection_undirected.test.cpp`）
- 最小全域木: Library Checker Minimum Spanning Tree（`tests/verify/graph_extensions/minimum_spanning_tree.test.cpp`）
