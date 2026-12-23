---
title: Functional Graph
documentation_of: //Graph/FunctionalGraph.hpp
---

## 概要

全頂点の出次数がちょうど 1 の有向グラフ（関数グラフ、$i\to P_i$）を、サイクルとそこへ流れ込む木に分解します。前処理・空間とも $O(N)$ で、ダブリング表は持ちません。

- 「$k$ 回移動した先」を $k\le 2^{64}-1$ で求める: `jump(v,k)`
- サイクルの長さ、サイクルまでの距離、最初に入るサイクル上の頂点: `cycle_size`, `dist_to_cycle`, `cycle_entry`
- $u$ から $v$ へ何回で着くか（着かないなら $-1$）: `dist(u,v)`
- 2 つの駒を同時に動かしたとき最初に出会う時刻: `first_meeting(u,v)`
- 移動した頂点の値の積が必要なら [FunctionalGraphMonoid](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphMonoid.hpp.html)（演算がモノイド）または [FunctionalGraphGroup](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphGroup.hpp.html)（逆元もある）を使います。どちらも構築・空間は $O(N)$ です。
- 遷移先や値を更新したい、終端 $-1$ がある場合は [DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html)（`set_next` で付け替え、同じ機能を [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) の名前でも使えます）を使ってください。この `FunctionalGraph` は構築後に変更できず、$-1$ も使えません。更新なしで終端 $-1$ のある遷移を扱うなら [Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html) です。

## 使用例

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "Graph/FunctionalGraph.hpp"

int main() {
    FunctionalGraph fg({1, 2, 1, 0});                 // 3 -> 0 -> 1 -> 2 -> 1 -> ...
    std::cout << fg.dist(3, 2) << '\n';               // 3
    std::cout << fg.cycle_size(3) << '\n';            // 2
    std::cout << fg.cycle_entry(3) << '\n';           // 1
    std::cout << fg.dist_to_cycle(3) << '\n';         // 2
    std::cout << fg.jump(3, UINT64_MAX) << '\n';      // 2
    for (int v : fg.get_orbit(3)) std::cout << v << ' ';   // 3 0 1 2
    std::cout << '\n';

    FunctionalGraph g({2, 2, 3, 3});                  // 0 -> 2, 1 -> 2, 2 -> 3, 3 -> 3
    std::cout << g.first_meeting(0, 1) << '\n';       // 1（1 回後にどちらも 2）
    std::cout << g.first_meeting(0, 2) << '\n';       // 2（2 回後にどちらも 3）
    std::cout << g.dist(3, 0) << '\n';                // -1（3 から 0 へは着かない）

    // 複数の成分: 0 <-> 1 のサイクル、2 の自己ループに 3, 4 が流れ込む
    FunctionalGraph h({1, 0, 2, 2, 3});               // 4 -> 3 -> 2 -> 2
    std::cout << h.get_cycles().size() << '\n';       // 2
    std::cout << h.component_size(4) << '\n';         // 3
    std::cout << h.same_component(0, 4) << '\n';      // 0
    std::cout << h.first_meeting(4, 3) << '\n';       // 2（2 回後にどちらも 2）
    std::cout << h.first_meeting(0, 1) << '\n';       // -1（サイクル上で位置がずれたまま）
}
```

出力は 3, 2, 1, 2, 2, `3 0 1 2`, 1, 2, -1, 2, 3, 0, 2, -1 の順です。

## 構築

`FunctionalGraph(P)` または `build(P)` です。全ての $P_i$ が $0\le P_i<N$ である必要があり、外れると `std::invalid_argument` です（終端 $-1$ は使えません）。検査は内部状態を書き換える前に行うので、失敗したときは以前の状態のままです。空グラフも構築できます。`build` を呼び直すと、以前に得た `get_cycle` などの参照は無効になります。

## 操作

以下で $v$ などの頂点が $0..N-1$ の外だと `std::out_of_range` です。

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `next_vertex(v)` | 1 回移動した先 | $O(1)$ |
| `jump(v,k)`, `to(v,k)` | $k$ 回移動した先（$k$ は `uint64_t` 全域） | サイクル到達後は $O(1)$、それ以前は $O(1+\log N)$ |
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
| `first_meeting(u,v)` | 同時に動かして初めて同じ頂点になる回数。なければ $-1$ | 深さが異なれば $O(1)$、同じなら $O(1+\log N)$ |

`get_cycle(id)` は不正な ID で `std::out_of_range` を投げます。

### 仕様の補足

- 成分は 1 つのサイクルを必ず持つので、サイクル ID と弱連結成分 ID は同じです。現在の実装では ID は、各サイクルの最小頂点番号の昇順で、`get_cycle` の先頭はそのサイクルの最小頂点です。ただし、これに依存せず `cycle_pos` で位置を取得してください。
- 流入木の頂点でも、`cycle_pos(v)` は `cycle_entry(v)` の位置です。
- `dist(u,v)`: $v$ がサイクル上なら、$u$ が同じ成分にある限り必ず着きます。$v$ が木の頂点なら、$u$ が $v$ の流入木の部分木（$v$ 自身を含む）にあるときだけ着きます。`dist(u,u) = 0` です。
- `first_meeting(u,v)` は、時刻 0 から 2 つの駒を毎回 1 回ずつ動かし、`jump(u,t) == jump(v,t)` となる最小の $t\ge0$ です。同じ頂点を別の時刻に通るだけでは出会いません。両方がサイクル上で異なる頂点にいると、決して出会いません。
- `jump(v,k)` の `k` は `uint64_t` です。符号付き整数の負数を渡すと大きな値に変換されます（`Doubling` のように負数を拒否しません）。サイクルに入った後は周期 `cycle_size` で計算するので、$k=2^{64}-1$ でも剰余 1 回です。
- 辺の重みや頂点の値は持ちません。

## 計算量

構築は時間・空間とも $O(N)$、各操作は上の表のとおりです。`jump` と `first_meeting` が $O(\log N)$ になりうるのは、流入木の中を動く部分だけです。

## アルゴリズム

1. **サイクルの検出**: 入次数 0 の頂点を順に取り除きます（Kahn 法）。残った頂点がサイクルです。取り除くときに、各頂点の部分木の大きさと、最も大きい子（重い子）を記録します。
2. **サイクルの番号付け**: 頂点番号の小さい順に未訪問のサイクルを辿り、ID、サイクル内の添字、成分の頂点数を決めます。
3. **重軽分解**: 各サイクル頂点を根とする流入木を、重い子を先にした DFS で巡ります。再帰せず、スタックを使う反復なので、深さ $10^5$ を超える鎖でも動きます。この順で各頂点に、DFS 順の番号、深さ（サイクルまでの距離）、到達するサイクル上の添字、重いパスの先頭を割り当てます。重いパスは DFS 順で連続するので、パス内の $k$ 個上の祖先は番号を $k$ 戻すだけで得られます。

これらを使って各操作を次のように計算します。

- **サイクル到達後の移動**: 深さ $d$ のとき、$k\ge d$ なら $(k-d)$ をサイクル長で割った余りだけサイクル上で進みます。$O(1)$ です。
- **流入木内の移動**（$k<d$）: 重いパスを先頭まで上り、軽い辺で別のパスに移ることを繰り返します。軽い辺を上るたびに部分木の大きさが 2 倍以上になるので、軽い辺は $O(\log N)$ 本、最悪 $O(1+\log N)$ です。
- **`dist(u,v)`**: まず同じ成分か確認し、違えば $-1$ です。$v$ がサイクル上なら、$u$ の入口から $v$ までの添字の差をサイクル長で割った余り（負なら足して非負にしたもの）に、$u$ の深さを足します。$v$ が木の頂点なら、DFS 順の区間 $[\mathrm{in}_v,\mathrm{in}_v+\mathrm{subtree}_v)$ に $u$ の番号が入っているかで判定します。いずれも $O(1)$ です。
- **`first_meeting(u,v)`**: まず同じ成分か確認し、違えば $-1$ です。深さが異なると、浅い方が先にサイクルに入ります。深い方の深さを $d$ とすると、最初に出会う候補の時刻は $d$ で、そのときの 2 つのサイクル上の位置が一致するかを調べます。一致すれば、それ以降は常に同じ頂点なので、答えは $d$ です。一致しなければ $-1$ です。$O(1)$ です。深さが同じなら、同じ添字のサイクル頂点に流れ込む 2 頂点のときだけ出会い、出会う時刻は両者の最も近い共通の祖先の深さを使って決まります。共通の祖先は重いパスの先頭を上げて探すので、最悪 $O(1+\log N)$ です。

## 検証

`jump` を [ABC167 D](https://atcoder.jp/contests/abc167/tasks/abc167_d) で検証しています（`tests/verify/doubling/abc167_d.test.cpp`）。`tests/doubling.cpp` では、総当たりとの照合に加え、$N=2\times10^5$ の鎖・サイクルで `dist`, `jump`, `first_meeting` を確認しています。
