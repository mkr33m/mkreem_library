---
title: VirtualTree
documentation_of: //Graph/VirtualTree.hpp
---

## 概要

根付き木から、指定した頂点と、その頂点どうしの LCA（最近共通祖先）だけを残した小さな木（補助木、仮想木）を作ります。クエリごとに頂点の集合 $k$ 個が与えられ、木 DP や距離の計算を元の木の頂点数 $N$ ではなく $k$ に比例する時間で行いたいときに使います。

`VirtualTree vt(index, vertices)`（または `vt.build(index, vertices)`）で作ります。`index` は元の木から作った [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html)（別名 `HeavyLightDecomposition`）、`vertices` は指定する頂点の列です。結果は次の公開メンバから読みます。

| メンバ | 内容 |
| --- | --- |
| `vertex[i]` | 補助木の頂点 `i` に対応する、元の木の頂点番号 |
| `parent[i]` | 補助木での親の番号。根（`i = 0`）は $-1$ |
| `length[i]` | 元の木での、親までの辺の本数。根は $0$ |
| `marked[i]` | 指定した頂点なら $1$、LCA として加わっただけなら $0$ |
| `edge_weight(tree, i)` | 元の木での、親までの距離（重みの和）。根は $0$ |

二頂点の LCA だけが要るなら [LCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) か `EulerTourIndex::lca` で足ります。

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "Graph/VirtualTree.hpp"

int main() {
    // 根は 0。1, 2, 3 は 0 の子、4, 5 は 1 の子、6 は 3 の子、7 は 6 の子
    Tree<long long> t(8);
    t.add_edge(0, 1, 3);
    t.add_edge(0, 2, 1);
    t.add_edge(0, 3, 2);
    t.add_edge(1, 4, 5);
    t.add_edge(1, 5, 4);
    t.add_edge(3, 6, 6);
    t.add_edge(6, 7, 7);
    t.build();                     // edge_weight を使うときは必要
    EulerTourIndex index(t);

    VirtualTree vt(index, {7, 4, 5, 7});  // 重複や順不同があってもよい
    // vt.size() == 5。頂点 1 と 0 は LCA として加わる
    // vt.vertex == {0, 1, 4, 5, 7}   元の頂点番号。DFS 順
    // vt.parent == {-1, 0, 1, 1, 0}  補助木の番号。親の番号は自分より小さい
    // vt.length == {0, 1, 1, 1, 3}   元の木での親との距離（辺の本数）
    // vt.marked == {0, 0, 1, 1, 1}   指定した頂点は 1

    long long total = 0;
    for (int i = 1; i < vt.size(); ++i) total += vt.edge_weight(t, i);
    // 親との距離は 3, 5, 4, 15。指定した頂点を結ぶ最小の部分木の重み
    std::cout << vt.size() << ' ' << total << '\n';  // 5 27
}
```

親の番号は子より小さいので、番号の降順に見れば子から親へ、昇順なら親から子へ DP できます。

```cpp
// 補助木の各頂点の部分木にある、指定した頂点の数
std::vector<int> cnt(vt.size());
for (int i = vt.size() - 1; i >= 0; --i) {
    cnt[i] += vt.marked[i];
    if (i > 0) cnt[vt.parent[i]] += cnt[i];
}
// 上の例では cnt == {3, 2, 1, 1, 1}
```

## 仕様

```cpp
class VirtualTree {
public:
    std::vector<int> vertex, parent, length;
    std::vector<unsigned char> marked;

    VirtualTree() = default;
    VirtualTree(const EulerTourIndex& index, const std::vector<int>& vertices);

    void build(const EulerTourIndex& index, const std::vector<int>& vertices);
    int size() const;
    bool empty() const;

    template <class W>
    W edge_weight(const Tree<W>& tree, int i) const;
};
```

- `build(index, vertices)` は、前の内容を消して作り直します。`vertices` は元の木の頂点番号の列で、重複していても、順不同でもかまいません。`vertices` 自体は変更しません。内部で `index.in` の順に並べて重複を除きます。すでにその順なら並べ替えを省きます。空の列を渡すと、頂点数 $0$ の空の補助木になります（`empty()` は真）。
- 補助木の頂点は、指定した頂点と、その任意の二頂点の LCA の和集合です。全体の LCA も含みます。重複を除いた指定頂点の数を $m$ とすると、$m\ge 1$ のとき頂点数は高々 $\min(N,2m-1)$ です。
- 頂点は、元の木の DFS 順（`index.in` の昇順）に番号を振り直します。$m\ge 1$ のとき、`vertex[0]` は指定した頂点全体の LCA で、補助木の根です。元の木の根とは限りません。`parent[0]` は $-1$、`length[0]` は $0$ です。
- $i>0$ について、`parent[i]` は、元の木で `vertex[i]` の真の祖先のうち、補助木にある最も深い頂点の番号です。常に `parent[i] < i` で、`length[i]` は元の木での二頂点の深さの差（正の整数）です。
- 二頂点を渡すと、`vertex[0]` がその LCA です。
- `edge_weight(tree, i)` は、`vertex[i]` から `vertex[parent[i]]` までの元の木での距離を返します。`tree.get_weighted_depth` の差なので、負の重みでも使えます。`i = 0` では `W(0)` です。`tree` は、`index` を作った木と同じ木（同じ根）で、`build()` 済みのものを渡します。`build()` 済みでないと、`assert` に違反します（`NDEBUG` では検査しません）。`index` と同じ木かどうかは検査しません。`i` の範囲も `assert` で検査します。
- 元の頂点番号から補助木の番号を引く機能はありません。必要なら、`pos[vt.vertex[i]] = i` のように自分で配列を作ります。
- 頂点番号の範囲は `index` 側の `assert` で検査するだけです。範囲外の頂点を渡さないでください。

## 計算量

指定頂点の個数（重複を含む）を $k$、元の木の頂点数を $N$ とします。

- `build` は、並べ替えが要るとき $O(k\log (k+1)+k\log (N+1))$、すでに `index.in` の順なら $O(k\log (N+1))$ です。重複を除いた後の隣り合う頂点の対ごとに、高々一度 `index.lca`（重軽分解で $O(\log (N+1))$）を呼びます。一方が他方の祖先なら呼びません。
- 補助木の構築は再帰を使わず、頂点ごとに一度ずつ処理します。鎖状の深い木でも、深さでスタックがあふれることはありません。
- 空間は $O(k)$ です。`build` を繰り返すと、内部の配列の容量を再利用します。
- `size`、`empty` は $O(1)$、`edge_weight` も $O(1)$ です。

## Verify

- Library Checker [Lowest Common Ancestor](https://judge.yosupo.jp/problem/lca): `tests/verify/tree_features/lca.test.cpp`。入力の二頂点で `build` し、`vertex[0]` を LCA として出力します。`LCA` クラスの `lca`、`is_ancestor`、`is_on_path` の答えとも照合します。
- 単体テスト: `tests/tree_features.cpp`。乱数の木（有向辺・無向辺の両方、根は任意）で、重複あり・空・並べ替え済み・順不同の頂点列について、頂点の集合、`marked`、`parent`、`length`、`edge_weight` を総当たりと比べます。頂点数 $2\times10^5$ の一本道で、全頂点を指定した場合も確認します。
