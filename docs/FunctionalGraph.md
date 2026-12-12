---
title: Functional Graph
documentation_of: //Graph/FunctionalGraph.hpp
---

## 概要

各頂点の出次数がちょうど1の関数グラフを、各弱連結成分のサイクルと流入木に分解します。サイクル上の巨大な移動回数は剰余で処理します。

## 使用例

```cpp
#include "Graph/FunctionalGraph.hpp"

FunctionalGraph fg({1, 2, 1, 0});
int d = fg.dist(3, 2);       // 3
int c = fg.cycle_size(3);    // 2
int entry = fg.cycle_entry(3); // 1
int v = fg.jump(3, UINT64_MAX); // 2
auto orbit = fg.get_orbit(3); // 3, 0, 1, 2
```

## 構築

`FunctionalGraph(P)` または `build(P)` で固定グラフを構築します。全ての行き先は $0\le P_i<N$ である必要があり、終端 -1 は許容しません。空グラフも構築できます。

## 操作

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `next_vertex(v)` | 直後の頂点 | $O(1)$ |
| `is_on_cycle(v)` | サイクル上か | $O(1)$ |
| `cycle_id(v)` | 到達するサイクルの ID | $O(1)$ |
| `cycle_size(v)` | 到達するサイクルの頂点数 | $O(1)$ |
| `cycle_entry(v)` | 最初に到達するサイクル頂点 | $O(1)$ |
| `cycle_pos(v)` | サイクル上の entry の添字 | $O(1)$ |
| `dist_to_cycle(v)` | サイクルまでの距離 | $O(1)$ |
| `get_cycle(id)` | サイクルを遷移順に列挙（const 参照） | $O(1)$ |
| `get_cycles()` | 全サイクル（const 参照） | $O(1)$ |
| `component_id(v)` | 弱連結成分の ID（cycle_id と一致） | $O(1)$ |
| `component_size(v)` | 弱連結成分の頂点数 | $O(1)$ |
| `same_component(u,v)` | 同じ成分か | $O(1)$ |
| `reachable(u,v)` | u から v に到達可能か | $O(1)$ |
| `dist(u,v)` | 最小移動回数（不能なら -1） | $O(1)$ |
| `jump(v,k)`, `to(v,k)` | k 回移動した先（64 bit 全域） | $O(1+\log N)$ |
| `orbit_size(v)` | 訪問する相異なる頂点数 | $O(1)$ |
| `first_meeting(u,v)` | 同時刻の合流を最初に起こす回数（不能なら -1） | $O(1+\log N)$ |
| `get_orbit(v)` | 重複する直前までの訪問頂点列 | 出力長に比例 |

サイクル以外の頂点でも `cycle_pos(v)` はその入口の位置です。`first_meeting` は時刻0から同じ速度で動く場合であり、別々の時刻に同じ頂点に到達することとは異なります。サイクル順は遷移方向で、ID は構築時に決定します。再構築すると参照は無効になります。

## 計算量

入次数0の頂点を順に除外してサイクルを分解し、逆向き木の DFS 順区間から到達可能性を判定します。分解自体は $O(N)$。最大のサイクルまでの距離を $D$ とすると、移動・合流用の補助ダブリングを含む構築時間と空間は $O(N(1+\log(D+1)))$ です。DFS は反復実装なので深い木でも再帰によるスタック消費はありません。
