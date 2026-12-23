---
title: BipartiteMatching
documentation_of: //Graph/BipartiteMatching.hpp
---

## 概要

二部グラフの最大マッチングを Hopcroft–Karp 法で求めます。左側 $n$ 頂点、右側 $m$ 頂点の辺を追加し、次のものを取り出せます。

- マッチングの大きさだけなら `max_matching`。
- どれとどれを組にしたかは `pairs`（組の一覧）、`left_match` / `right_match`（頂点ごとの相手）。
- 最小点被覆なら `minimum_vertex_cover`。König の定理より、大きさは最大マッチングに等しくなります。

左右の頂点番号は独立にそれぞれ 0 から振ります。重み付きマッチングや、二部とは限らない一般グラフのマッチングは扱えません。

## 使用例

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Graph/BipartiteMatching.hpp"

int main() {
    // 左 3 頂点、右 3 頂点。左 u と右 v を辺で結ぶ
    BipartiteMatching bm(3, 3);
    bm.add_edge(0, 1);
    bm.add_edge(1, 0);
    bm.add_edge(1, 2);
    bm.add_edge(2, 2);
    assert(bm.max_matching() == 3);
    // この例の完全マッチングは 1 通り。組は左の番号の昇順
    assert((bm.pairs() == std::vector<std::pair<int, int>>{ {0, 1}, {1, 0}, {2, 2} }));
    assert((bm.left_match() == std::vector<int>{1, 0, 2}));   // 左 u の相手。いなければ -1
    assert((bm.right_match() == std::vector<int>{1, 0, 2}));  // 右 v の相手。いなければ -1

    // 最小点被覆: 左 2 頂点が右 1 頂点を取り合う
    BipartiteMatching star(2, 1);
    star.add_edge(0, 0);
    star.add_edge(1, 0);
    assert(star.max_matching() == 1);
    auto [left, right] = star.minimum_vertex_cover();  // (左の頂点集合, 右の頂点集合)
    assert(left.empty() && (right == std::vector<int>{0}));

    // 辺を足して、続きから求め直せる
    BipartiteMatching g(2, 2);
    g.add_edge(0, 0);
    g.add_edge(1, 0);
    assert(g.max_matching() == 1);
    g.add_edge(1, 1);
    assert(g.max_matching() == 2);
}
```

## 操作表

| 操作 | 返り値 | 内容 |
| --- | --- | --- |
| `BipartiteMatching(n, m)` | | 左 $n$ 頂点、右 $m$ 頂点。負なら `std::length_error` |
| `left_size()`, `right_size()` | `int` | $n$, $m$ |
| `add_edge(u, v)` | | 左 $u$ と右 $v$ を結ぶ。$0 \le u < n$, $0 \le v < m$ |
| `max_matching()` | `int` | 最大マッチングの大きさ |
| `pairs()` | `std::vector<std::pair<int, int>>` | `(左, 右)` の組。左の番号の昇順 |
| `left_match()` | `const std::vector<int>&` | 長さ $n$。左 $u$ の相手の右頂点、いなければ $-1$ |
| `right_match()` | `const std::vector<int>&` | 長さ $m$。右 $v$ の相手の左頂点、いなければ $-1$ |
| `minimum_vertex_cover()` | `std::pair<std::vector<int>, std::vector<int>>` | 最小点被覆の（左の頂点, 右の頂点）。合計が最大マッチングの大きさ |

`pairs`, `left_match`, `right_match`, `minimum_vertex_cover` は、必要なら内部で `max_matching` を呼びます。先に呼ぶ必要はありません。この 4 つと `max_matching` は `const` ではありません。

## 仕様と注意

- 範囲外の頂点を `add_edge` に渡すと `assert` で止まります（`NDEBUG` では未定義動作です）。
- 多重辺と、同じ組の辺の重複追加はできます。結果は変わらず、時間だけ余計にかかります。
- 辺を追加したあとで `max_matching` などを呼ぶと、既存のマッチングを引き継いで増やします。辺の削除はできません。最後の計算から辺を足していなければ、すぐに前の結果を返します。
- 最大マッチングは一般に 1 通りではありません。どの組が選ばれるかは辺の追加順などに依存するため、特定の組を前提にしないでください。大きさだけは常に一定です。
- `left_match()` と `right_match()` は内部の配列への参照です。あとで辺を追加して再計算すると中身が変わるので、保持したいときはコピーしてください。
- 最小点被覆も 1 通りとは限りません。`minimum_vertex_cover` の右側の頂点は、昇順とは限りません（対応する左頂点の順に並びます）。
- 辺がまったくなければ、被覆は左右とも空です。

### 最小点被覆から求まるもの

- 最大独立集合の大きさは、全頂点数 $n + m$ から最大マッチングを引いた値です。独立集合そのものは、被覆に含まれない頂点の集合です。
- DAG の頂点素な最小パス被覆は、各頂点を左右に 1 つずつ複製して辺 $u \to v$ を左 $u$ と右 $v$ の辺とし、元の DAG の頂点数から最大マッチングの辺数を引いた値です。

## 計算量

辺数を $E$、頂点数を $V = n + m$（孤立点を含む）として、`max_matching` は最悪 $O((V+E)\sqrt{V})$ です。辺を追加して再計算するときも、1 回の呼び出しの最悪は同じです。DFS は明示的なスタックで行うので、増加路が長くても再帰の深さで落ちません。メモリは $O(V + E)$ です。`pairs`, `minimum_vertex_cover` は、必要な `max_matching` の再計算の費用に加えて $O(V)$ です（再計算が不要なら $O(V)$ です）。
