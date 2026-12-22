---
title: RerootingDP
documentation_of: //DataStructure/RerootingDP.hpp
---

## 概要

木の全頂点について、その頂点を根としたときの木 DP の値を、まとめて $O(N)$ で求めます（全方位木 DP）。隣の頂点から来る値の合成 `merge`、辺を通る変換 `add_edge`、頂点を加える変換 `add_vertex` を渡すと、頂点 `v` を根とした答えが `dp[v]` で得られます。辺を 1 本切った片側の値（`side`、`both_sides`）も取り出せます。森にも使えます。C++17 が必要です。

5 引数で構築する従来の書き方（クラステンプレートの引数推論）と、公開メンバ `ans`、`bottom_up_dp` はそのまま使えます。

## 使用例

```cpp
#include "Graph/Graph.hpp"
#include "DataStructure/RerootingDP.hpp"

Graph<int> tree(3);
tree.add_edge(0, 1, 2);
tree.add_edge(1, 2, 3);
// 各頂点から最も遠い頂点までの距離を求める。
RerootingDP dp(tree,
    [](int a, int b) { return std::max(a, b); },
    [](int d, const auto& e) { return d + e.cost; },
    [](int d, int) { return d; },
    0);
auto farthest = dp.ans;               // {5, 3, 5}
int from0 = dp[0];                    // 5。頂点 0 を根とした答えで、farthest[0] と同じ。
int side1 = dp.side(1, 2);            // 2。辺 1-2 を切った頂点 1 側（頂点 0, 1）で、1 から最も遠い距離。辺の長さ 3 は含まない。
auto [s1, s2] = dp.both_sides(1, 2);  // s1 = 2、s2 = 0（頂点 2 だけの側）
```

## 操作早見表

頂点の引数は $[0,N)$ とします。

| 操作 | 戻り値 |
| --- | --- |
| `dp[v]`, `get(v)` | `v` を根とした答え（`V`）。`[]` の戻り値は `std::vector<V>::const_reference` で、`V = bool` のときだけ `bool` の値（参照ではない）、それ以外は `const V&`。`get` は `V` のコピー |
| `ans`, `answers()`, `all()` | 全頂点の答え `std::vector<V>`。`answers()`, `all()` は `ans` への `const` 参照。`begin()`, `end()` も `ans` を走査する |
| `size()`, `empty()` | 頂点数 $N$、$N=0$ か |
| `get_root()`, `get_parent(v)` | 根（$N=0$ なら $-1$）、親（各成分の根は $-1$） |
| `subtree(v)`, `bottom_up_dp[v]` | `v` の属する連結成分の根（グラフが連結なら `get_root()`）を根としたときの `v` の部分木の値 |
| `outside(v)` | `v` の親辺を切ったときの親側の値。親を根として評価し、`side(get_parent(v), v)` と同じ。`v` が根のときは使えない |
| `side(u, v)`, `exclude(u, v)` | 辺 `u`–`v` を切った `u` 側の値。`u` を根として評価し、切った辺の変換は含めない。`u`, `v` は隣接していること |
| `both_sides(u, v)` | `{side(u, v), side(v, u)}`（`std::pair<V, V>`） |
| `contribution(u, v)` | `v` から `u` に渡る寄与（`T`）。`side(v, u)` に、`G[u]` にある `u` から `v` への辺で `add_edge` を適用した値 |
| `subtree(v, r, jump)` | `r` を根としたときの `v` の部分木の値（`v` を根として評価）。`v == r` なら `dp[v]`。`v` と `r` は同じ連結成分の頂点とする。`jump(v, r, 1)` が使える [LCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) や [TreeDoubling](https://mkr33m.github.io/mkreem_library/Graph/TreeDoubling.hpp.html) を、`G` と同じ木から作って渡す |
| `rebuild()` | すべてを同じ根で作り直す。コールバックが参照する値を変えたあとに呼ぶ。通常の構築では、`G` に辺を足したあとにも呼ぶ。`rerooting_built_tree` のときは `Tree` の構造を変えないこと |

## 仕様

```cpp
template <class Tree, class T, class Merge, class AddEdge, class AddRoot, class V = T>
struct RerootingDP;

RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id, int root = 0);
RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id, RerootingBuiltTree);

template <class V, class Tree, class Merge, class AddEdge, class AddRoot, class T, class Root = int>
auto make_rerooting_dp(Tree& g, Merge merge, AddEdge edge, AddRoot vertex, T id, Root root = 0);
```

`Tree` は `size()` と、`.to` を持つ辺の列を返す `G[v]` を持つ型です（[Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html)、[Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html) など）。`T` は辺を通った寄与（`merge` の対象）の型、`V` は頂点を加えた値（`ans` の要素）の型です。クラステンプレートの引数推論では `V = T` となり、`T` は `id` の型で決まります（`long long` なら `0LL` と書きます）。`V` を `T` と別にするときは `make_rerooting_dp<V>(...)` を使います。`V` は既定構築できなくても構いません。

| コールバック | 呼び出し | 意味 |
| --- | --- | --- |
| `merge` | `merge(a, b)` で `T` | 寄与の合成。`id` は単位元。指定方法は次の節 |
| `add_edge` | `add_edge(x, e)` または `add_edge(x, from, to, e)` で `T` | 寄与を渡す頂点 `from` 側の値 `x`（`V`）を、辺を通した寄与にする |
| `add_vertex` | `add_vertex(x, v)` で `V` | 寄与を畳み込んだ `x`（寄与がなければ `id`）に頂点 `v` を加える |

`e` は寄与を受け取る頂点 `to` の隣接リスト `G[to]` にある辺で、`e.to == from` です。送り手側の辺ではありません。同じ辺でも向きが逆の寄与には、もう一方の端点の隣接リストにある辺が渡ります。2 引数で呼べる場合は 2 引数の形が使われます。

構築時にすべての答えを求めます。`G` は参照で保持します。`G`、`merge`、`add_edge`、`add_vertex`、`id`、`N`、`bottom_up_dp`、`ans` は公開メンバです。

`G` は、辺が両端の隣接リストに入った無向の木か森（`Graph::add_edge` で作ったもの）とし、閉路、多重辺、自己ループは含めません。空グラフも渡せます。森では、各頂点の答えがその連結成分の中で求まります。`root`（$0\le root<N$、既定は $0$）の頂点が自分の成分の根になり、ほかの成分は最小番号の頂点が根です。`ans` は根によりませんが、`get_root`、`get_parent`、`subtree`、`outside`、`bottom_up_dp` は根に依存します。`Tree<T>` を渡す場合も、根は `root` で決まります。

最後の引数に `rerooting_built_tree` を渡すと、`build()` 済みの連結な `Tree<T>` の根・親・DFS 順をそのまま使います。`get_root`、`get_parent` が `Tree` と一致します。`Tree<T>` 専用で、`Graph<T>` には使えません。

## merge の指定

関数やラムダを渡すと、結合的な演算（モノイド）として扱い、隣接リストの順に畳みます。可換でなくても構いません。演算の性質が分かっているときは、`merge` の代わりに次を渡せます。`id` は単位元にします。畳む順は隣接リストの順と限らず、前提を満たさないと答えが誤ります。通常の `merge` でも解けるので、指定は任意です。

| 渡すもの | 前提 |
| --- | --- |
| `rerooting_commutative(op)` | `op` は可換モノイド |
| `rerooting_group(op, inverse)` | `op` は可換群。`inverse(x)` が逆元、または `inverse(a, x)` が `a` から `x` を取り除いた値（`a - x` 相当） |
| `rerooting_sum<T>()` | `T` の `+`、`-`（可換群） |
| `rerooting_xor<T>()` | `T` の `^`（可換群） |
| `rerooting_max<T>()`, `rerooting_min<T>()` | `T` を `>`、`<` で比較できる。`id` は max なら取りうる値以下、min なら以上 |

## 計算量

コールバックと値のコピーが $O(1)$ なら、構築と `rebuild` は時間・追加空間とも $O(N)$、`dp[v]` や `side`、`outside` などの参照は $O(1)$ 時間です。`contribution` は `add_edge` を 1 回、`subtree(v, r, jump)` は `jump` を高々 1 回（`v == r` では呼びません）呼びます。渡す `jump` が `LCA` や `TreeDoubling` なら、`subtree(v, r, jump)` は $O(\log N)$ 時間です。処理は反復で行い、再帰は使いません。

`merge` に関数やラムダを渡した場合、連結な木で $N\ge2$、葉（次数 1 の頂点）の数を $L$ とすると、`merge` の呼び出しは $N+2L-6$ 回、`add_edge` は $2(N-1)$ 回、`add_vertex` は $3N-2$ 回です。`rerooting_*` を指定した場合の回数は保証しません。

## 注意

- [macros](https://mkr33m.github.io/mkreem_library/Others/macros.hpp.html) の `all(x)` マクロがあると、`dp.all()` は展開されて使えません。`answers()` を使ってください。
- `rebuild()` のあとは、それ以前に得た `dp[v]` や `side` などの参照を使わないでください。
- `subtree(v, r, jump)` に渡す `LCA` は `const` にできません（`LCA::jump` が非 const のため）。`TreeDoubling` は `const` でも構いません。
- 頂点番号の範囲、`side` の 2 頂点が隣接していること、`outside` の対象が根でないこと、グラフに閉路がないことは `assert` で検査します。ただし `assert` は誤りに気づくための補助で、入力全体の妥当性の検証は保証しません。前提は呼び出し側で満たしてください。`-DNDEBUG` では検査されません。

## アルゴリズム

子から親の順に部分木の値（`bottom_up_dp`）を求め、親から子の順に、その子を除いた残りの側の値（`outside`）を渡します。通常の `merge` では、隣接リストに沿った前方積と後方積から特定の辺を除いた寄与を作ります。可換群では全体から取り除き、最大・最小では上位 2 つの寄与を持ちます。
