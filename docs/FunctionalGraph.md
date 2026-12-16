---
title: Functional Graph
documentation_of: //Graph/FunctionalGraph.hpp
---

## 概要

全頂点の出次数がちょうど 1 の有向グラフ（関数グラフ、$i\to P_i$）を、サイクルとそこへ流れ込む木に分解します。

- 「$k$ 回移動した先」を $k\le 2^{64}-1$ で求める: `jump(v,k)`
- サイクルの長さ、サイクルまでの距離、最初に入るサイクル上の頂点: `cycle_size`, `dist_to_cycle`, `cycle_entry`
- $u$ から $v$ へ何回で着くか（着かないなら $-1$）: `dist(u,v)`
- 2 つの駒を同時に動かしたとき最初に出会う時刻: `first_meeting(u,v)`
- 移動した頂点の値の積が必要なら `FunctionalGraphMonoid`（演算がモノイド）または `FunctionalGraphGroup`（逆元もある）を使います。終端 $-1$ のある遷移は扱えないので `Doubling` を使ってください。

## 使用例

```cpp
#include "Graph/FunctionalGraph.hpp"

FunctionalGraph fg({1, 2, 1, 0});     // 3 -> 0 -> 1 -> 2 -> 1 -> ...
int d = fg.dist(3, 2);                // 3
int c = fg.cycle_size(3);             // 2
int entry = fg.cycle_entry(3);        // 1
int v = fg.jump(3, UINT64_MAX);       // 2
auto orbit = fg.get_orbit(3);         // {3, 0, 1, 2}

FunctionalGraph g({2, 2, 3, 3});      // 0 -> 2, 1 -> 2, 2 -> 3, 3 -> 3
int t1 = g.first_meeting(0, 1);       // 1（1 回後にどちらも 2）
int t2 = g.first_meeting(0, 2);       // 2（2 回後にどちらも 3）
int t3 = g.dist(3, 0);                // -1（3 から 0 へは着かない）
```

## 構築

`FunctionalGraph(P)` または `build(P)` です。全ての $P_i$ が $0\le P_i<N$ である必要があり、外れると `std::invalid_argument` です（終端 $-1$ は使えません）。空グラフも構築できます。`build` を呼び直すと、以前に得た `get_cycle` などの参照は無効になります。

## 操作

以下で $v$ などの頂点が $0..N-1$ の外だと `std::out_of_range` です。

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `next_vertex(v)` | 1 回移動した先 | $O(1)$ |
| `jump(v,k)`, `to(v,k)` | $k$ 回移動した先（$k$ は `uint64_t` 全域） | $O(1+\log N)$ |
| `is_on_cycle(v)` | サイクル上か | $O(1)$ |
| `cycle_id(v)` | $v$ から到達するサイクルの ID | $O(1)$ |
| `cycle_size(v)` | そのサイクルの頂点数 | $O(1)$ |
| `cycle_entry(v)` | 最初に着くサイクル上の頂点（サイクル上なら $v$ 自身） | $O(1)$ |
| `cycle_pos(v)` | `cycle_entry(v)` のサイクル内の添字 | $O(1)$ |
| `dist_to_cycle(v)` | サイクルまでの移動回数（サイクル上は 0） | $O(1)$ |
| `get_cycle(id)` | サイクルの頂点を遷移順に並べた列（const 参照） | $O(1)$ |
| `get_cycles()` | 全サイクル（const 参照） | $O(1)$ |
| `component_id(v)` | 弱連結成分の ID（`cycle_id` と同じ値） | $O(1)$ |
| `component_size(v)` | 弱連結成分の頂点数 | $O(1)$ |
| `same_component(u,v)` | 同じ弱連結成分か | $O(1)$ |
| `dist(u,v)` | $u$ から $v$ に着くまでの最小の移動回数。着かなければ $-1$ | $O(1)$ |
| `reachable(u,v)` | `dist(u,v) != -1` | $O(1)$ |
| `orbit_size(v)` | $v$ から出発して現れる相異なる頂点の数 | $O(1)$ |
| `get_orbit(v)` | 同じ頂点が再び現れる直前までの頂点列（$v$ から） | 出力長 |
| `first_meeting(u,v)` | 同時に動かして初めて同じ頂点になる回数。なければ $-1$ | $O(1+\log N)$ |

`get_cycle(id)` は不正な ID で `std::out_of_range` を投げます。

### 仕様の補足

- 成分は 1 つのサイクルを必ず持つので、サイクル ID と弱連結成分 ID は同じです。現在の実装では ID は、各サイクルの最小頂点番号の昇順で、`get_cycle` の先頭はそのサイクルの最小頂点です。ただし、これに依存せず `cycle_pos` で位置を取得してください。
- 流入木の頂点でも、`cycle_pos(v)` は `cycle_entry(v)` の位置です。
- `dist(u,v)`: $v$ がサイクル上なら、$u$ が同じ成分にある限り必ず着きます。$v$ が木の頂点なら、$u$ が $v$ の流入木の部分木（$v$ 自身を含む）にあるときだけ着きます。`dist(u,u) = 0` です。
- `first_meeting(u,v)` は、時刻 0 から 2 つの駒を毎回 1 回ずつ動かし、`jump(u,t) == jump(v,t)` となる最小の $t\ge0$ です。同じ頂点を別の時刻に通るだけでは出会いません。両方がサイクル上で異なる頂点にいると、決して出会いません。
- `jump(v,k)` は `k` を `uint64_t` として受け取ります。符号付き整数の負数を渡すと大きな値に変換されます。サイクルに入った後は周期 `cycle_size` で計算するので、$k=2^{64}-1$ でも $O(1)$ 回の剰余で済みます。

## 計算量

入次数 0 の頂点を順に取り除いてサイクルを見つけ、流入木の DFS 順（反復実装で、深い木でも再帰しない）の区間で `dist` を判定します。サイクルから最も遠い頂点の距離を $D$ とすると、サイクルの分解は $O(N)$、`jump` と `first_meeting` 用の補助ダブリング表は $O(N(1+\log(D+1)))$ 時間・空間です。$D=0$（全頂点がサイクル上）でも線形の表と分解があるため、構築全体は $O(N(1+\log(D+1)))$ です。サイクルに入る前の移動（$k<$ `dist_to_cycle(v)`）だけがこの表を使います。
