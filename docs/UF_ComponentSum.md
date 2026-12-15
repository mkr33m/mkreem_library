---
title: UF_ComponentSum
documentation_of: //DataStructure/UF_ComponentSum.hpp
---

## 概要

連結成分を結合するたびに、成分の合計や要素一覧も更新したいときに使います。結合時のコールバックには、残る代表元と吸収される代表元がこの順に渡ります。

## 使用例

```cpp
#include "DataStructure/UF_ComponentSum.hpp"

std::vector<long long> total{5, 8, 1};
UF_ComponentSum uf(3, [&](int keep, int absorbed) {
    total[keep] += total[absorbed];
});
bool changed = uf.merge(0, 1);  // true
auto sum = total[uf.root(1)];   // 13
```

## テンプレート引数とコンストラクタ

```cpp
template <typename Op>
class UF_ComponentSum : public UnionFind;
```

```cpp
UF_ComponentSum(int N, const Op& op);
```

$N\ge0$ 個の単独頂点を構築し、`op` をコピーします。`op(remaining, removed)` は成分を本当に結合した場合に一度だけ呼ばれます。成分の値を結合順によらず集約する場合は、コールバック側の演算に結合性と可換性を持たせます。構築時間・空間は $O(N+1)$ です。

## 操作

```cpp
bool merge(int u, int v);
```

$0\le u,v<N$。異なる成分を結合して `true` を返します。同じ成分ならコールバックを呼ばず `false` を返します。時間はコールバックを除き償却 $O(\alpha(N))$ です。

基底クラスの `root`, `same`, `size`, `component_count`, `groups` も利用できます。基底型 `UnionFind` を通じて `merge` を呼ぶとコールバックは実行されません。
