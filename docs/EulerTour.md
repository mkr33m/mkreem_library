---
title: EulerTour
documentation_of: //Graph/EulerTour.hpp
---

## 概要

オイラーツアーを使う木のクラスをまとめて読み込むヘッダです。`EulerTour` は [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) の別名で、LCA やパス上の $k$ 番目の頂点を求めます。頂点や辺の値の更新と集計が必要なときは、下の表のクラスを使います。

## 使用例

```cpp
#include <iostream>
#include "Graph/EulerTour.hpp"

int main() {
    Tree<> tree(4);  // 根は 0。tree.build() は不要。
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(2, 3);
    EulerTour tour(tree);  // EulerTourIndex と同じ。
    std::cout << tour.lca(1, 3) << ' ' << tour.jump(1, 3, 2) << '\n';  // 0 2。パス 1 → 0 → 2 → 3 の 2 歩先は 2。
}
```

## 使い分け

| 求めたいもの | クラス |
| --- | --- |
| LCA、$k$ 個上の祖先、パス上の $k$ 番目、部分木の DFS 順の区間 | [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html)（別名 `EulerTour`） |
| 値の更新と、部分木・パスの積（モノイド） | [EulerTour_Monoid](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html) |
| 値の更新と、根からの積・パスの積（群。非可換でもよい） | [EulerTour_Group](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Group.hpp.html) |
| 値の更新と、部分木・パスの積（可換群）。和用の `EulerTourSum`、XOR 用の `EulerTourXor` もある | [EulerTour_AbelianGroup](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_AbelianGroup.hpp.html) |
| 部分木への一括作用と、部分木の積 | [EulerTour_Lazy](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Lazy.hpp.html) |

どのクラスも `Tree<W>`（[Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html)）から $O(N)$ で構築でき、`tree.build()` は不要です。値を持つクラスは `EulerTourIndex` を継承するので、`lca` や `jump` も使えます。`Graph/EulerTour.hpp` は 5 つのヘッダをすべて読み込み、`EulerTour_Lazy` のためにこのライブラリの `DataStructure/LazySegtree.hpp` も読み込みます。外部ライブラリは不要です。必要なクラスだけなら個別のヘッダを include してください。
