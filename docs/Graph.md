---
title: Graph
documentation_of: //Graph/Graph.hpp
---

## 概要

辺を追加してグラフを作り、一つの始点からの最短距離や経路を求めます。重みなしなら `BFS`、重みが $0$ または $1$ なら `BFS01`、任意の非負重みなら `Dijkstra`、負辺を含む場合は `bellman_ford` を使います。

## 使用例

```cpp
#include "Graph/Graph.hpp"

Graph<long long> g(3);
g.add_edge(0, 1, 2);           // 無向辺
g.add_directed_edge(1, 2, 3);  // 有向辺 1 → 2
auto [dist, prev] = g.Dijkstra(0);
auto route = g.path(0, 2, prev);
// dist[2] == 5。route は辺 0 → 1 と 1 → 2 の列。
```

## 最短路と経路復元

```cpp
std::pair<std::vector<T>, std::vector<Edge>> BFS(const int& start);
std::pair<std::vector<T>, std::vector<Edge>> BFS01(const int& start);
std::pair<std::vector<T>, std::vector<Edge>> Dijkstra(int start);
std::pair<std::vector<T>, bool> bellman_ford(int start);
std::vector<Edge> path(const int& start, const int& target, const std::vector<Edge>& prev_edges);
```

`BFS`, `BFS01`, `Dijkstra` は距離配列と、各頂点への経路上の直前の辺の配列をこの順に返します。始点の距離は $0$、到達不能な頂点の距離は `std::numeric_limits<T>::max()` です。始点と到達不能な頂点の直前の辺はデフォルト構築された `Edge` です。距離の加算が `T` に収まり、有限の距離が到達不能の番兵と衝突しないことが必要です。

| 操作 | 重みと戻り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `BFS` | 各辺を長さ $1$ として幅優先探索します。 | $O(N+M)$ | $O(N)$ |
| `BFS01` | 重み $0,1$ を許す deque を使った探索です。 | $O(N+M)$ | 上界 $O(N+M)$ |
| `Dijkstra` | 非負重みをヒープで処理します。 | $O(N+M\log(M+2))$ | $O(N+M)$ |
| `bellman_ford` | 負辺を許します。距離配列と、始点から到達可能な負閉路が検出されたかを返します。無向辺は二方向に緩和します。 | $O(N(M+1))$ | $O(N+M)$ |

`bellman_ford` では、負閉路が検出された場合の配列は有限な最短距離を保証しません。負の無向辺はその辺の往復で負閉路を作ります。

`path` は、同じ `start` で上記の最短路探索から得た `prev_edges` をたどり、`target` への辺列を始点側から順に返します。到達不能または始点と終点が同じ場合は空です。経路長 $k$ に対して時間・出力空間は $O(k+1)$ です。

## 仕様

頂点番号は $0$ 始まりです。`T` は辺の重みと距離の型です。

```cpp
template <typename T = int>
struct Graph;
```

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
const std::vector<Edge>& operator[](int v) const;
std::vector<Edge>& operator[](int v);
std::vector<Edge> edges();
```

- `Graph(N)` は $N\ge0$ 頂点で辺のないグラフを作ります。時間・空間 $O(N+1)$。デフォルト構築では頂点数 $0$ のグラフを作ります。
- `add_edge` は無向辺、`add_directed_edge` は有向辺を追加します。追加は償却 $O(1)$ 時間です。
- `read` は標準入力から `M` 本の辺を追加します。各行を `u v` または `weighted` が真なら `u v w` として読み、両端から `padding` を引きます。`directed` が真なら有向辺として追加します。償却 $O(M+1)$ 時間です。
- `size` は頂点数、`operator[]` は隣接リストへの参照を $O(1)$ 時間で返します。直接変更する場合は端点と辺 ID の整合性を保つ必要があります。
- `edges` は辺 ID 順に一辺につき一要素を返します。無向辺では端点の大きい方から出る向きが残ります。全隣接リストを走査するため時間 $O(N+M+1)$、返り値の空間 $O(M+1)$ です。

公開フラグ `is_weighted` の初期値は偽で、重みが $1$ 以外の辺を加えたとき、または重み付き入力を読んだときに真になります。頂点番号は $[0,N)$ とし、`M` は辺数とします。グラフの保持空間は $O(N+M+1)$ です。
