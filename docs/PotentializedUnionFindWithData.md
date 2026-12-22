---
title: PotentializedUnionFindWithData
documentation_of: //DataStructure/PotentializedUnionFindWithData.hpp
---

## 概要

[Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) に、連結成分ごとの値を持たせた版です。二頂点の差を管理する操作（`merge`、`diff` など）はそのまま使え、成分を結合するたびに両方の成分の値を `Monoid::op` で合成します。成分の大きさ、合計、最大値などを、結合の途中でいつでも `component_data(v)` で取り出せます。

- 値は可換モノイド `Monoid` の要素です。代表元は結合で変わることがありますが、`component_data(v)` はどの頂点で尋ねても、成分の全頂点の値を合成した結果（`apply` や `set_component_data` を使った分を含む）を返します。
- ポテンシャルが不要で、成分ごとの値だけがほしいなら [UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) も使えます。
- 頂点は 0-indexed です。C++17 以上が必要です。

## 使用例

```cpp
#include "DataStructure/PotentializedUnionFindWithData.hpp"
#include <iostream>
#include <vector>

// 成分の値は和。結合的・可換で単位元があればよく、inv は要らない。
struct Sum {
    using S = long long;
    static S op(S a, S b) { return a + b; }
    static S e() { return 0; }
};

int main() {
    // ポテンシャルは long long の差、頂点 0..3 の値は 2, 3, 5, 7
    PotentializedUnionFindWithData<PotentialAdditiveGroup<long long>, Sum>
        uf(std::vector<long long>{2, 3, 5, 7});

    uf.merge(1, 0, 10);  // p(1) - p(0) = 10。成分は {0, 1}
    uf.merge(2, 3, -4);  // p(2) - p(3) = -4。成分は {2, 3}
    std::cout << uf.component_data(1) << '\n';  // 5 = 2 + 3
    std::cout << uf.component_data(2) << '\n';  // 12 = 5 + 7

    uf.apply(0, 100);    // {0, 1} の値に 100 を合成する
    uf.merge(3, 1, 1);   // p(3) - p(1) = 1。全頂点が 1 つの成分になる
    std::cout << uf.component_data(2) << '\n';  // 117 = (5 + 100) + 12
    std::cout << uf.diff(2, 0) << '\n';         // 7 = p(2) - p(0)
}
```

`std::cout` の行のコメントは、その行の出力です。

## クエリの選び方

| やりたいこと | 使うもの |
| --- | --- |
| 成分の大きさ、合計、最大値などを読む | `component_data(v)` |
| 成分に値を 1 つ足す | `apply(v, x)`。成分の値を `op(現在の値, x)` にする |
| 成分の値を丸ごと置き換える | `set_component_data(v, x)` |
| 頂点ごとに異なる初期値で始める | `std::vector<T>` を渡して構築または `reset` する |
| 関係の追加、矛盾の確認、差の取得 | [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) と同じ操作（`merge`、`try_merge`、`add_constraint`、`consistent`、`diff`、`try_diff` など） |

## API 早見表

| テンプレート引数 | 内容 |
| --- | --- |
| `Group` | ポテンシャルの群。条件は [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) の「群と重みの規約」と同じ（`S`、`op`、`e`、`inv`） |
| `Monoid` | 成分の値の可換モノイド。`using S = ...;`、`static S op(a, b)`、`static S e()` を持つ。`inv` は不要 |

ポテンシャルの型 `S` は `Group::S`、成分の値の型 `T` は `Monoid::S` です。

| 操作 | 内容 |
| --- | --- |
| `PotentializedUnionFindWithData<Group, Monoid> uf(n)` | $n\ge0$ 個の孤立頂点を作り、すべての頂点の値を `Monoid::e()` にする。`n` を省くと $0$ 個。$n<0$ は `std::length_error` |
| `PotentializedUnionFindWithData<Group, Monoid> uf(values)` | `std::vector<T> values` の要素数を頂点数とし、頂点 $i$ の値を `values[i]` にする |
| `reset(n)`、`reset(values)` | 上の構築と同じ状態に作り直す |
| `component_data(v)` | `v` の成分の値（成分内の全頂点の値を合成したもの）。`T` のコピーを返す |
| `apply(v, x)` | `v` の成分の値を `op(現在の値, x)` にする |
| `set_component_data(v, x)` | `v` の成分の値を `x` に置き換える |
| そのほか | `merge`、`try_merge`、`add_constraint`、`consistent`、`diff`、`weight`、`try_diff`、`find`、`root`、`same`、`size`、`component_count`、`roots`、`groups`、`potentials` は [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) と同じ |

## 制約・計算量・注意点

- `Monoid` の `op` は結合的かつ可換で、`e()` が単位元である必要があります。結合のたびにどちらの代表元が残るかは成分の大きさで決まり、値は `op(残る側, 吸収される側)` の順に合成されます。そのため、可換でない `op`（行列積や文字列の連結など）では結果が内部の結合順に左右されます。
- 成分の値は代表元やポテンシャルの基準点に依存せず、ポテンシャルとは独立に合成されます。ポテンシャルを使う集約（成分内のポテンシャルの最大値など）や、個々の頂点の値の更新・削除（逆元が必要）はできません。
- 同じ成分への `merge`、`try_merge`、`add_constraint` は値を変えません。矛盾して棄却された関係も同じです。
- ポテンシャルが不要なときは、`Group` に `PotentialAdditiveGroup<int>` などを指定し、差に $0$ を渡して `merge(a, b, 0)` と呼びます。
- `PotentialAdditiveGroup<T>` と `PotentialXorGroup<T>` は `S`、`op`、`e` を持つので、和や XOR の `Monoid` としてそのまま使えます。
- 頂点数は `int` に収まる必要があります。`reset(values)` で `values.size()` が `int` の最大値を超えると `std::length_error` です。

### 計算量

- 新しい頂点数を $n$、`reset` 前の頂点数を $m$ とし、`S` と `T` のコピーと破棄を $O(1)$ とすると、構築は $O(n+1)$ 時間・空間です。`reset(n)`、`reset(values)` は旧要素の破棄を含めて、時間の上界が $O(m+n+1)$ です。
- `component_data`、`apply`、`set_component_data` は、`root` の償却 $O(\alpha(N))$ に、`T` のコピーまたは `Monoid::op` 1 回が加わります。
- 結合が成功する `merge`、`try_merge`、`add_constraint` は、償却 $O(\alpha(N))$ に `Monoid::op` 1 回が加わります。ほかの操作は Potentialized_UnionFind と同じです。
- 領域は $O(N)$ で、`T` を $N$ 個持ちます。ただし `reset` で頂点数を減らしても `std::vector` の容量は解放されるとは限らないので、保持する領域は過去最大の頂点数に依存することがあります。

## Verify

- [AtCoder ABC120 D](https://atcoder.jp/contests/abc120/tasks/abc120_d)（[`tests/verify/potentialized_unionfind/abc120_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/potentialized_unionfind/abc120_d.test.cpp.html)）は、公開サンプルによる Verify です。提出が AC になることを確認したものではありません。島の値を 1、`Monoid` を和にして成分の大きさを持たせ、橋を逆順に戻しながら、結合できたときだけ結合前の二成分の大きさの積を引いて、行き来できない島の組の数を求めます。ポテンシャルは使わないので、`merge(a, b, 0)` と呼びます。

回帰テスト `tests/potentialized_components.cpp` は、ランダムな結合と `apply` の後の成分の値を、愚直に求めた合計と比べます。

## 関連ヘッダー

- [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html): 成分ごとの値を持たない基本版です。矛盾を成分ごとに記録する `TrackingPotentializedUnionFind` もあります。
- [BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html): 辺を足しながら二部グラフかを判定し、頂点の色を返します。
- [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html)、[PartiallyPersistentPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentPotentializedUnionFind.hpp.html): 更新の取り消しや、過去の時点の照会ができます。成分ごとの値は持ちません。
- [UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html): ポテンシャルが不要で、成分ごとの値だけが必要なときに使います。
