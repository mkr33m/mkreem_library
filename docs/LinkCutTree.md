---
title: LinkCutTree
documentation_of: //DataStructure/LinkCutTree.hpp
---

## 概要

辺の追加 `link` と削除 `cut` で形が変わる**森**を管理します。連結判定、距離、LCA、頂点の値の一点更新、経路の積、経路への一括作用、部分木の積などを、償却 $O(\log n)$ で処理します。頂点は $0$ 始まりの整数 $0, 1, \ldots, n-1$ です。木が固定なら [HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) や [EulerTour_AbelianGroup](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_AbelianGroup.hpp.html) で足ります。

`#include "DataStructure/LinkCutTree.hpp"` で使えます（C++17 以降）。`LinkCutTreeSum` が使う [Monoid](https://mkr33m.github.io/mkreem_library/Others/Monoid.hpp.html) も一緒に読み込まれます。目的に合わせて、次の型から選びます。

| 目的 | 使う型 |
| --- | --- |
| 連結判定・根・親・LCA・距離・`jump` だけ（値なし） | `LinkCutTree<>` |
| 経路和と一点更新 | `LinkCutTreeSum<T>` |
| 経路の積。非可換でもよい（関数の合成、文字列の連結など） | `LinkCutTree<S, op, e>` |
| 経路の積で、`op` が可換 | `LinkCutTree<S, op, e, void, nullptr, nullptr, nullptr, true>` |
| 部分木・連結成分の積（逆元のある可換群） | `LinkCutTreeGroup<S, op, e, inverse>` |
| 経路への一様な作用と積 | `LinkCutTree<S, op, e, F, mapping, composition, id, Commutative>` |
| 経路への一様な作用と、部分木・連結成分の積 | 作用つきの型で `Commutative = true` にして、末尾に `inverse` を足す（`op` は可換な群） |

最初の森が辺リストで与えられるときは、辺リストつきのコンストラクタで線形時間に構築できます。根を変えずに経路の積を求める `path_prod(u, v)` と、隣り合う頂点の片側の積を求める `edge_side_prod(p, v)` も使えます。

## オンライン版とオフライン版の使い分け

このページの `LinkCutTree` は、操作を 1 つずつ受け取り、その場で答えを返します（オンライン）。`link` の成否、LCA、`jump`、経路への作用など、結果を見て次の操作を決める使い方ができます。

すべての操作が先に分かっていて、答えをまとめて求めてよいなら、操作を記録して `solve()` で一括して答える次の 2 つも使えます。

- [OfflineDynamicTreePath](https://mkr33m.github.io/mkreem_library/DataStructure/OfflineDynamicTreePath.hpp.html): 常に 1 本の木で、木を保つ辺の交換、頂点への代入、向きのある経路積を扱います。
- [OfflineDynamicForestSum](https://mkr33m.github.io/mkreem_library/DataStructure/OfflineDynamicForestSum.hpp.html): 孤立点から始めて常に森を保ち、点加算と、連結成分や隣接辺の片側の和を扱います。

どちらも対象は限られます。範囲外の操作（`apply`、`lca`、`jump` など）や、答えに依存する操作が要るときは、この `LinkCutTree` を使います。`OfflineDynamicTreePath` は、内部でもこの `LinkCutTree` に切り替えることがあります。使い方は各ページを見てください。

## 使用例

頂点 $i$ の値を $2^i$ にします。経路和を 2 進数で読むと、通った頂点が分かります。辺を張り、外し、別の頂点につなぎ直して、経路和の変化を `assert` で確かめます。入力は要りません。

```cpp
#include <cassert>
#include <vector>
#include "DataStructure/LinkCutTree.hpp"

int main() {
    // 頂点 i の値は 2^i
    LinkCutTreeSum<long long> tree(std::vector<long long>{1, 2, 4, 8, 16, 32});

    // 辺 0-1, 1-2, 2-3, 1-4, 4-5 を張る。link(u, v) は u の木を v の下につなぐ
    [[maybe_unused]] bool ok = tree.link(1, 0) && tree.link(2, 1) && tree.link(3, 2)
                               && tree.link(4, 1) && tree.link(5, 4);
    assert(ok);
    assert(tree.prod(0, 3) == 1 + 2 + 4 + 8);        // 経路 0, 1, 2, 3
    assert(tree.prod(3, 5) == 8 + 4 + 2 + 16 + 32);  // 経路 3, 2, 1, 4, 5
    assert(tree.dist(3, 5) == 4);

    // 辺 2-3 を外して、3 を 5 につなぎ直す
    ok = tree.cut(2, 3);
    assert(ok && !tree.connected(0, 3) && tree.dist(0, 3) == -1);
    ok = tree.link(3, 5);
    assert(ok);
    assert(tree.dist(0, 3) == 4);
    assert(tree.prod(0, 3) == 1 + 2 + 16 + 32 + 8);  // 経路 0, 1, 4, 5, 3
    assert(tree.prod(2, 3) == 4 + 2 + 16 + 32 + 8);  // 経路 2, 1, 4, 5, 3

    // すでに同じ木なら link は失敗する。辺がない組なら cut も失敗する
    ok = !tree.link(0, 3) && !tree.cut(2, 3);
    assert(ok);

    tree.set(1, 100);  // 頂点 1 の値を 2 から 100 に置き換える
    assert(tree.get(1) == 100 && tree.prod(0, 3) == 1 + 100 + 16 + 32 + 8);
}
```

`LinkCutTreeSum` は逆元を持たないので、部分木や連結成分の和は求められません。それらは `LinkCutTreeGroup` を使います（下の例）。

### 木の構造だけを使う

値を持たない `LinkCutTree<>` で、根、親、LCA、距離、`jump` を使います。`root`, `depth`, `parent`, `lca` は今の根を基準に答えるので、使う前に `make_root` で根を決めます。

```cpp
#include <cassert>
#include "DataStructure/LinkCutTree.hpp"

int main() {
    LinkCutTree<> tree(7);  // 頂点 0, ..., 6。辺はまだない
    // 辺 0-1, 0-2, 1-3, 1-4, 2-5。頂点 6 は孤立。link_unchecked(u, v) は u の木を v の下につなぐ
    tree.link_unchecked(1, 0);
    tree.link_unchecked(2, 0);
    tree.link_unchecked(3, 1);
    tree.link_unchecked(4, 1);
    tree.link_unchecked(5, 2);

    tree.make_root(0);
    assert(tree.root(5) == 0 && tree.depth(5) == 2 && tree.parent(5) == 2);
    assert(tree.parent(0) == -1);  // 根の親はない
    assert(tree.lca(3, 4) == 1 && tree.lca(3, 5) == 0);
    assert(tree.lca(3, 6) == -1 && !tree.connected(3, 6));

    assert(tree.dist(3, 5) == 4);  // 経路 3, 1, 0, 2, 5。dist の後は 3 が根になる
    assert(tree.jump(3, 5, 0) == 3 && tree.jump(3, 5, 2) == 0 && tree.jump(3, 5, 4) == 5);
    assert(tree.jump(3, 5, 5) == -1);  // 経路は 5 頂点なので、第 5 頂点はない
    assert(tree.root(5) == 3 && tree.parent(0) == 1);

    tree.make_root(0);  // 根に依存する操作の前に、根を決め直す
    assert(tree.root(5) == 0 && tree.parent(1) == 0 && tree.lca(3, 4) == 1);
}
```

### 非可換な積

経路の積は $u$ から $v$ へ進む順です。`op(x, y)` は $x$ の後ろに $y$ をつなげた積です。文字列の連結で、向きによる違いを見ます。

```cpp
#include <cassert>
#include <string>
#include <vector>
#include "DataStructure/LinkCutTree.hpp"

std::string concat(const std::string& x, const std::string& y) { return x + y; }
std::string empty_string() { return {}; }

int main() {
    LinkCutTree<std::string, concat, empty_string> tree(
        std::vector<std::string>{"a", "b", "c", "d", "e"});
    // 辺 0-1, 1-2, 1-3, 3-4
    tree.link_unchecked(1, 0);
    tree.link_unchecked(2, 1);
    tree.link_unchecked(3, 1);
    tree.link_unchecked(4, 3);

    assert(tree.prod(2, 4) == "cbde");  // 経路 2, 1, 3, 4
    assert(tree.prod(4, 2) == "edbc");  // 向きを変えると逆順
    assert(tree.prod(1, 1) == "b");     // 両端を含むので、u == v なら 1 頂点
    assert(tree.path_prod(4, 2) == "edbc");  // path_prod も同じ向きの積。根は変わらない

    tree.set(1, "xy");
    assert(tree.prod(2, 4) == "cxyde");
}
```

### 辺リストから構築する

最初の森が辺リストで与えられるときは、`link_unchecked` を繰り返さずに、値と辺リストを渡して構築します。辺の向きと順序は問いません。`path_prod(u, v)` は `prod(u, v)` と同じ積を、根を変えずに返します。`edge_side_prod(p, v)` は、隣り合う `p` と `v` の辺を外したときの `v` 側の積です（`inverse` のある型）。

```cpp
#include <cassert>
#include <stdexcept>
#include <utility>
#include <vector>
#include "DataStructure/LinkCutTree.hpp"

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }
long long negate_value(long long x) { return -x; }

int main() {
    using Tree = LinkCutTreeGroup<long long, add, zero, negate_value>;
    std::vector<long long> values{1, 2, 4, 8, 16, 32};
    // 辺 0-1, 1-2, 1-3, 3-4。頂点 5 は孤立。森であること
    std::vector<std::pair<int, int>> edges{ {0, 1}, {1, 2}, {1, 3}, {3, 4} };
    Tree tree(values, edges);

    assert(tree.path_prod(0, 4) == 1 + 2 + 8 + 16);  // 経路 0, 1, 3, 4
    assert(tree.component_prod(0) == 31 && tree.component_prod(5) == 32);

    tree.make_root(2);  // 構築直後の根は決まっていないので、必要なら決める
    assert(tree.edge_side_prod(1, 3) == 8 + 16);     // 辺 1-3 を外したときの 3 側 {3, 4}
    assert(tree.edge_side_prod(3, 1) == 1 + 2 + 4);  // 1 側 {0, 1, 2}
    assert(tree.path_prod(4, 0) == 16 + 8 + 2 + 1);
    assert(tree.root(4) == 2 && tree.root(0) == 2);  // 根は変わらない

    // 辺 2-4 を足すと 2-1-3-4-2 が閉路になり、構築は例外を投げる
    edges.emplace_back(2, 4);
    bool thrown = false;
    try {
        Tree invalid(values, edges);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}
```

### 部分木・連結成分の和

`LinkCutTreeGroup` は、逆元のある可換な演算（加法など）で、部分木と連結成分の積を求めます。`subtree_prod(r, v)` は、`r` を根としたときの `v` の部分木です。

```cpp
#include <cassert>
#include <vector>
#include "DataStructure/LinkCutTree.hpp"

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }
long long negate_value(long long x) { return -x; }

int main() {
    LinkCutTreeGroup<long long, add, zero, negate_value> tree(
        std::vector<long long>{1, 2, 4, 8, 16, 32});
    // 辺 0-1, 0-2, 1-3, 1-4, 2-5
    tree.link_unchecked(1, 0);
    tree.link_unchecked(2, 0);
    tree.link_unchecked(3, 1);
    tree.link_unchecked(4, 1);
    tree.link_unchecked(5, 2);

    assert(tree.subtree_prod(0, 1) == 2 + 8 + 16);            // 0 を根とすると、頂点 1 の部分木は {1, 3, 4}
    assert(tree.subtree_prod(3, 1) == 1 + 2 + 4 + 16 + 32);   // 3 を根とすると、頂点 1 の部分木は 3 以外すべて
    assert(tree.subtree_prod(0, 0) == 63 && tree.component_prod(5) == 63);

    tree.set(3, 100);  // 頂点 3 の値を 8 から 100 に置き換える
    assert(tree.subtree_prod(0, 1) == 2 + 100 + 16);

    [[maybe_unused]] bool ok = tree.cut(0, 1);  // 辺 0-1 を外す
    assert(ok);
    assert(tree.component_prod(0) == 1 + 4 + 32);
    assert(tree.component_prod(1) == 2 + 100 + 16);
}
```

### 経路への作用

経路上の全頂点に同じ値を足し、和を求めます。作用 `F` は加算量です。末尾に `inverse` を足すと、作用つきでも部分木・連結成分の和が使えます。

```cpp
#include <cassert>
#include <vector>
#include "DataStructure/LinkCutTree.hpp"

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }
long long negate_value(long long x) { return -x; }
// len 個の頂点の和 x に、各頂点へ f を足した結果を返す
long long add_to_sum(long long f, long long x, int len) { return x + f * len; }
// composition(f, g): g の後に f を適用する作用
long long add_actions(long long f, long long g) { return f + g; }

int main() {
    // S, op, e, F, mapping, composition, id, Commutative, inverse の順
    using Tree = LinkCutTree<long long, add, zero,
                             long long, add_to_sum, add_actions, zero,
                             true, negate_value>;
    Tree tree(std::vector<long long>{1, 2, 4, 8, 16, 32});
    // 辺 0-1, 0-2, 1-3, 1-4, 2-5
    tree.link_unchecked(1, 0);
    tree.link_unchecked(2, 0);
    tree.link_unchecked(3, 1);
    tree.link_unchecked(4, 1);
    tree.link_unchecked(5, 2);

    tree.apply(3, 5, 10);  // 経路 3, 1, 0, 2, 5 の各頂点に 10 を足す
    tree.apply(4, 0, -1);  // 経路 4, 1, 0 の各頂点から 1 を引く
    // 値は 0:10, 1:11, 2:14, 3:18, 4:15, 5:42
    assert(tree.get(0) == 10 && tree.get(4) == 15);
    assert(tree.prod(4, 5) == 15 + 11 + 10 + 14 + 42);  // 経路 4, 1, 0, 2, 5
    assert(tree.subtree_prod(0, 1) == 11 + 18 + 15);    // 部分木 {1, 3, 4}
    assert(tree.component_prod(3) == 110);
}
```

## 型

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr,
         class F = void, auto mapping = nullptr, auto composition = nullptr,
         auto id = nullptr, bool Commutative = false, auto inverse = nullptr>
class LinkCutTree;

template<class S, auto op, auto e, auto inverse>
using LinkCutTreeGroup = LinkCutTree<S, op, e, void, nullptr, nullptr, nullptr, true, inverse>;

template<class T>
using LinkCutTreeSum = LinkCutTree<T, monoid::Sum<T>::op, monoid::Sum<T>::e,
                                   void, nullptr, nullptr, nullptr, true>;
```

`op`, `e`, `mapping`, `composition`, `id`, `inverse` は、関数名（static メンバ関数も可）で渡します。

| 引数 | 内容 |
| --- | --- |
| `S` | 頂点の値と積の型。`void`（既定）なら値を持たない |
| `op(x, y)`, `e()` | 結合的な積と、その単位元。`op(x, y)` は $x$ の後ろに $y$ をつなげた積 |
| `F`, `mapping`, `composition`, `id` | 経路への作用。`F` を指定すると使える（`S` が必要） |
| `Commutative` | `op` が可換なら `true`。逆向きの積を持たず、軽くなる |
| `inverse(x)` | `x` の逆元。指定すると、部分木・連結成分の積が使える |

### 各型の使い分け

- **`LinkCutTree<>`**: 値を持たず、連結判定、根、親、LCA、距離、`jump` だけを使います。`get`, `set`, `prod`, `apply`, `subtree_prod`, `component_prod` は使えません（コンパイルエラー）。
- **`LinkCutTreeSum<T>`**: `monoid::Sum<T>`（和、単位元は `T{}`）による経路和と一点更新です。`apply`, `subtree_prod`, `component_prod` は使えません。部分木の和が要るなら `LinkCutTreeGroup`、経路への加算が要るなら上の「経路への作用」の例のように作用つきの型を使います。
- **`LinkCutTree<S, op, e>`（一般型）**: 任意のモノイドの経路積を求めます。`op` は非可換でもかまいません。関数の合成、行列の積、文字列の連結などです。`Commutative` の既定は `false` で、順方向と逆方向の積を持ちます。
- **`op` が可換なとき**: `Commutative = true` にできます。逆向きの積を持たないので軽くなります。`op` が可換でないのに `true` にすると、答えが誤ります（検出はされません）。
- **`LinkCutTreeGroup<S, op, e, inverse>`**: 部分木と連結成分の積が使えます。`op` は結合的かつ可換で、`inverse` は `op` についての逆元です（アーベル群）。経路の積も使えます。最小値、最大値、gcd のように逆元のない演算では、部分木・連結成分の積は求められません。
- **作用つき**: `F`, `mapping`, `composition`, `id` を足した型です。`S` の指定が必要です。`Commutative` は `op` に合わせて選び、`inverse` を足せば部分木・連結成分の積も使えます。

### 作用の選び方

- 頂点を 1 つずつ書き換えるだけなら、`set` で足ります。作用は付けません。作用を付けない型では `get` が $O(1)$ です。
- 経路上の全頂点に**同じ変更**（加算、アフィン変換など）を行い、その後で経路の積を求めたいときに作用を付けます。
- 部分木の全頂点への更新は扱えません。作用は経路にだけ掛かります。

作用は次を満たします。

| 関数 | 内容 |
| --- | --- |
| `mapping(f, x)` または `mapping(f, x, len)` | 積 `x`（`len` 個の頂点の積）の各頂点に作用 `f` を適用した後の積を返す。`len` は 1 以上 |
| `composition(f, g)` | $f \circ g$。`g` の後に `f` を適用する作用。`apply` を続けて呼ぶと、後の作用が `f` になる |
| `id()` | 単位作用 |

- `mapping` は 2 引数版と 3 引数版のどちらか 1 つだけを、関数名で渡します。オーバーロードや関数テンプレートの名前だけでは、どの関数か確定しないため渡せません。型を明示して関数を 1 つに確定すれば（キャストや、テンプレート引数の明示など）、利用できます。`len` を使わない作用（加算と最小値など）は 2 引数で書けます。和に対する加算のように `len` が要る作用は 3 引数で書きます。
- 作用は、経路上の各頂点に**同じ $f$ を適用する一様な作用**に限ります。内部では順方向の積と逆方向の積の両方に同じ `mapping` を使うので、`mapping(f, x, len)` は「各頂点に $f$ を作用させてから積を取り直した値」でなければなりません。頂点の位置や並びに依存する作用は使えません。
- 次の式を満たす必要があります。`a`, `b` は積に含まれる頂点数です。`composition` は非可換でもかまいません。
  - `mapping(f, op(x, y), a + b) == op(mapping(f, x, a), mapping(f, y, b))`
  - `mapping(composition(f, g), x, len) == mapping(f, mapping(g, x, len), len)`
  - `mapping(id(), x, len) == x`、`composition(id(), f) == composition(f, id()) == f`

| やりたいこと | 積 `S` | `mapping` | `composition(f, g)` | `id()` |
| --- | --- | --- | --- | --- |
| 経路に加算して和を求める | 和 | `x + f * len`（3 引数） | `f + g` | `0` |
| 経路を $x \mapsto ax + b$ で変換して和を求める | 和 | `a * x + b * len`（3 引数、`f = (a, b)`） | $(a_f a_g,\ a_f b_g + b_f)$ | $(1, 0)$ |
| 経路に加算して最小値を求める | 最小 | `x + f`（2 引数） | `f + g` | `0` |

## 操作

`u`, `v`, `r`, `p` は頂点番号で、範囲外は `assert` で検査します（`NDEBUG` を定義すると検査しません）。辺リストの頂点も同じです。下表の「償却」の時間は、辺リストなしで構築した場合の値です。辺リストで構築した場合は、後の「計算量」を見てください。時間は、`op`, `e`, `mapping`, `composition`, `inverse` と、`S`, `F` のコピーが定数時間であるとした値です。

| 操作 | 内容 | 必要な型 | 時間 |
| --- | --- | --- | --- |
| `LinkCutTree(n = 0)` | 頂点 $0, \ldots, n-1$、辺のない森を作る。値ありなら全頂点が `e()` | 全部 | $O(n)$ |
| `LinkCutTree(values)` | 頂点 `i` の値が `values[i]`、辺のない森を作る | 値あり | $O(n)$ |
| `LinkCutTree(n, edges)` | 頂点 $0, \ldots, n-1$ と辺リスト `edges`（`std::vector<std::pair<int, int>>`）の森を作る。閉路があれば `std::invalid_argument` | 全部 | $O(n + m)$（$m$ は辺の数） |
| `LinkCutTree(values, edges)` | 値つきで、辺リストの森を作る。閉路があれば `std::invalid_argument` | 値あり | $O(n + m)$ |
| `size()` | 頂点数（`const`） | 全部 | $O(1)$ |
| `make_root(v)` | `v` を、`v` の属する木の根にする | 全部 | 償却 $O(\log n)$ |
| `root(v)` | `v` の属する木の根 | 全部 | 償却 $O(\log n)$ |
| `depth(v)` | 根から `v` までの辺の数 | 全部 | 償却 $O(\log n)$ |
| `parent(v)` | `v` の親。`v` が根なら `-1` | 全部 | 償却 $O(\log n)$ |
| `lca(u, v)` | 根から見た LCA。別の木なら `-1` | 全部 | 償却 $O(\log n)$ |
| `connected(u, v)` | 同じ木に属するか（`u == v` なら真） | 全部 | 償却 $O(\log n)$ |
| `link(u, v)` | 別の木なら、`u` の木を `v` の下につないで `true`。同じ木なら何もせず `false` | 全部 | 償却 $O(\log n)$ |
| `link_unchecked(u, v)` | `link` から検査を省く。別の木と分かっているときだけ使う | 全部 | 償却 $O(\log n)$ |
| `cut(u, v)` | `u` と `v` を結ぶ辺があれば外して `true`、なければ `false` | 全部 | 償却 $O(\log n)$ |
| `dist(u, v)` | `u` から `v` への辺の数。別の木なら `-1` | 全部 | 償却 $O(\log n)$ |
| `jump(u, v, k)` | 経路 `u` から `v` の第 `k` 頂点。`u` が第 0 頂点。条件を外れると `-1` | 全部 | 償却 $O(\log n)$ |
| `get(v)` | `v` の値 | 値あり | 作用なしなら $O(1)$、作用ありなら償却 $O(\log n)$ |
| `set(v, x)` | `v` の値を `x` に置き換える | 値あり | 償却 $O(\log n)$ |
| `prod(u, v)` | 経路 `u` から `v` の積 | 値あり | 償却 $O(\log n)$ |
| `path_prod(u, v)` | `prod(u, v)` と同じ積。根を変えない | 値あり | 償却 $O(\log n)$ |
| `apply(u, v, f)` | 経路 `u` から `v` の全頂点に作用 `f` を適用する | 作用あり | 償却 $O(\log n)$ |
| `subtree_prod(r, v)` | `r` を根としたときの、`v` の部分木の積 | `inverse` あり | 償却 $O(\log n)$ |
| `edge_side_prod(p, v)` | 隣り合う `p` と `v` の辺を外したときの、`v` 側の連結成分の積。根を変えない | `inverse` あり | 償却 $O(\log n)$ |
| `component_prod(v)` | `v` の属する連結成分の全頂点の積 | `inverse` あり | 償却 $O(\log n)$ |

「必要な型」を満たさない関数を呼ぶと、コンパイルエラーになります。`size` 以外の関数は、参照だけの操作（`get`, `connected`, `prod` など）も内部の構造を書き換えるため、`const` ではありません。

## 仕様と注意

### 経路

- 経路は `u` から `v` への単純路で、**両端を含み**ます。頂点数は `dist(u, v) + 1` です。`u == v` なら `u` だけです。
- `prod(u, v)` は、経路上の頂点を `u` 側から順に `op` で掛けた積です。`prod(v, u)` は逆順の積になります。`u == v` なら `u` の値です。
- `path_prod(u, v)` は、`prod(u, v)` と同じ値を返します。違いは根で、`prod` は `u` を根にしますが、`path_prod` は根を変えません。根に依存する `root`, `parent` などを続けて使うときや、根を動かしたくないときに使います。`u`, `v` が同じ木にあることが必要で、`assert` で検査します。
- `apply(u, v, f)` は、両端を含む経路上の全頂点に `f` を適用します。続けて呼ぶと、後の作用ほど後に適用されます。
- `jump(u, v, k)` は、経路を `u` から数えた第 `k` 頂点です。`u` が第 0 頂点、`v` が第 `dist(u, v)` 頂点です。
- `prod`, `apply`, `subtree_prod` は、引数の頂点が**同じ木に属している**ことが必要です。`assert` で検査し、`NDEBUG` では結果が不定です。事前に `connected` で確かめてください。

### `-1` を返す場合

| 関数 | `-1` を返す場合 |
| --- | --- |
| `parent(v)` | `v` が根のとき（孤立した頂点も根） |
| `lca(u, v)` | `u` と `v` が別の木 |
| `dist(u, v)` | `u` と `v` が別の木 |
| `jump(u, v, k)` | `u` と `v` が別の木、`k < 0`、または `k > dist(u, v)` |

`lca(u, u)` は `u`、`dist(u, u)` は `0`、`connected(u, u)` は真です。`root`, `depth` は `-1` を返しません。

### 根

各木は根を 1 つ持ち、`root`, `depth`, `parent`, `lca` は今の根を基準に答えます。根は他の操作でも動くので、これらの結果が根に依存するときは、直前に `make_root(r)` で根を決めてください。辺リストで構築した直後は、各木の根は決まっていません。`dist`, `jump`, `prod`, `path_prod`, `apply`, `subtree_prod`, `edge_side_prod` の結果は、直前の根に依存しません。

| 操作 | 根の変化 |
| --- | --- |
| `make_root(v)` | `v` の属する木の根が `v` になる |
| `link(u, v)`, `link_unchecked(u, v)` | `u` の木は `u` を根として `v` の子になる。つないだ木の根は、`v` の木の元の根。成功直後は `parent(u) == v`。`link` が失敗したときは、どの木の根も変わらない |
| `cut(u, v)` | `u != v` なら、失敗しても `u` の属する木の根が `u` になる。成功すると、`u` と `v` がそれぞれの木の根になる。`u == v` なら何も変わらない |
| `dist(u, v)`, `jump(u, v, k)`, `prod(u, v)`, `apply(u, v, f)` | 先頭の引数 `u` の属する木の根が `u` になる（`-1` を返すときも同じ） |
| `subtree_prod(r, v)` | `r` の属する木の根が `r` になる |
| その他（`root`, `depth`, `parent`, `lca`, `connected`, `get`, `set`, `path_prod`, `edge_side_prod`, `component_prod`） | 変わらない |

`root(v)` を連結成分の代表として使うときは、間に根を動かす操作を挟まないでください。連結判定だけなら `connected` を使います。

### `link`, `cut`

- `link(u, v)` は、`u` と `v` が別の木のときだけ、両者を結ぶ辺を張ります。`u == v` や、すでに同じ木にあるときは `false` を返し、何も変えません（閉路や多重辺は作れません）。
- `link_unchecked(u, v)` は、同じ木かどうかの検査を省きます。`u` と `v` が**別の木に属する**ことが必須です。同じ木に呼ぶと（`u == v` を含む）構造が壊れ、以降の結果は不定です。構築のように、別の木と分かっているときに使います。
- `cut(u, v)` は、`u` と `v` を結ぶ辺があれば外します。`cut(v, u)` でも同じ辺を外せます。辺がなければ `false` です（別の木、同じ木で隣り合っていない、`u == v` のすべてを含みます）。

### 辺リストからの構築

- `LinkCutTree(n, edges)`, `LinkCutTree(values, edges)` は、`edges` の各 `(u, v)` を辺とする森を作ります。辺の向きと順序は問いません。木ごとの根は決まっていません。
- 辺リストが閉路を含むと、`std::invalid_argument` を投げます。自己ループと多重辺も閉路です。頂点番号が範囲外のときは `assert` で検査します。
- 構築は、葉から順に辺を取り除く線形時間の処理で、`link_unchecked` を繰り返しません。
- 構築した直後は、すべての辺が内部で仮想辺（優先パスに含まれない辺）になっています。そのため、最初の 1 回の操作が $O(n)$ かかることがあります。

### 部分木と連結成分

- `subtree_prod(r, v)` は、`r` を根としたとき、`v` と、`v` から見て `r` と反対側にある頂点の値の積です。頂点 `p` が `v` に隣り合うなら、`subtree_prod(p, v)` は、`p` と `v` を結ぶ辺を外したときの `v` 側の連結成分の積になります。`subtree_prod(v, v)` は `component_prod(v)` と同じです。
- `edge_side_prod(p, v)` は、`p` と `v` を結ぶ辺を外したときの `v` 側の連結成分の積です。`subtree_prod(p, v)` と同じ値ですが、根を変えません。`p` と `v` が隣り合うことが必要で、`assert` で検査します（`NDEBUG` を定義すると検査されず、隣り合わない `p`, `v` を渡したときの結果は保証されません）。`edge_side_prod(v, p)` は `p` 側の積で、両側の 2 つの積を `op` で結合した値が `component_prod(v)` になります（一般の可換群で成り立つ関係で、加算に限りません）。
- `component_prod(v)` は、`v` を含む木の全頂点の積です。引数は 1 つで、根にも向きにも依存しません。
- 部分木・連結成分の積は、逆元のある可換群（`inverse` を指定した型）でだけ使えます。`inverse` を指定するには `Commutative = true` が必要です（`static_assert`）。
- 部分木の全頂点への作用は扱えません。作用は経路だけです。作用つきの型に `inverse` を足すと、経路への作用の後でも、部分木・連結成分の積が正しく求まります。

### 計算量

- 辺リストなしの構築は $O(n)$、辺リストつきは $O(n + m)$（$m$ は辺の数）です。空間は $O(n)$ です。
- `size` と、作用なしの型の `get` は $O(1)$ です。そのほかの操作は、いずれも償却 $O(\log n)$ です。作用ありの型の `get` も同じです。`path_prod`, `edge_side_prod` も償却 $O(\log n)$ です。
- 辺リストで構築すると、全辺が仮想辺の状態から始まるので、最初の 1 操作に $O(n)$ かかることがあります。構築から $q$ 回の操作までの合計は $O((n + q)\log(n + 1))$ です。
- 償却なので、1 回ごとの時間は保証されません。操作列全体で見積もってください。
- `op`, `e`, `mapping`, `composition`, `inverse` と、`S`, `F` のコピーは、定数時間と仮定します。`std::string` のように大きさが変わる型では、その分が掛かります。

### オーバーフロー

桁あふれの検出も補正もありません。符号付き整数の桁あふれは未定義動作です。答えが収まっていても、内部の次の値が `S`, `F` に収まる必要があります。

- 経路や部分木の**途中の積**。いずれも一部の頂点の値の積で、和なら、その木の全頂点の値（絶対値）の総和が収まれば足ります。
- `mapping` の途中結果。`f * len` のように頂点数 `len`（最大 $n$）を掛けるときは、`F` が `int` でも `long long` で計算してください。
- `composition` で溜まった、未反映の作用。加算なら `apply` を重ねた合計が、アフィン変換なら係数の積が `F` に収まる必要があります。

係数が大きくなる作用や、答えを mod で求める問題では、ModInt のように桁あふれしない型を `S`, `F` に使ってください。

### その他

- 頂点数を渡すコンストラクタの引数は `int` です。`n < 0` のとき、またはベクトル版で `values.size() > INT_MAX` のとき、`std::length_error` を投げます。`int` に収まらない値は、`int` 引数への変換の時点で検出できないため、呼ぶ前に範囲を確認してください。
- 値は頂点にしか持てません。辺に値を持たせたいときは、辺ごとに頂点を 1 つ足して、辺を $u$–（辺の頂点）–$v$ とつなぎ、その頂点に値を持たせます。
- 操作は再帰せず、木の深さに比例するスタックも要らないので（`path_prod` が使うのは定数長の配列 2 本だけです）、長さ $2 \times 10^5$ の鎖のような深い木でも使えます。
- 参照だけの関数も内部の構造を書き換えるので、同じ木を複数スレッドから同時に使わないでください。

## アルゴリズム

森を、根から下る**優先パス**に分け、各パスを splay 木で持ちます。`expose(v)`（根から `v` までを 1 本の優先パスにつなぎ替え、`v` を splay 木の根にする）の後は、根から `v` までの積が splay 木全体の積として読めます。`make_root` は、`expose` の後に経路を反転して、`v` を根にします。反転と作用は遅延して、下の節点へ必要なときに降ろします。

非可換な積は、反転しても向きを保つために、順方向と逆方向の積を両方持ち、反転で入れ替えます。部分木の積は、各頂点が、優先パスに属さない子の部分木の積を持ちます。`expose` で優先パスが替わるたびに、逆元を使って付け替えます。作用は優先パス上の頂点にだけ掛かり、優先パスに属さない部分木の積には影響しないので、そのまま両立します。どの操作も `expose` と splay に帰着するので、償却 $O(\log n)$ です。

次の 3 つは、短い場合に構造を変えずに済ませる高速化です。前提条件、計算量、結果は変わりません。

- **`path_prod`（作用なしの型）**: `u`, `v` の両端から、補助木の親と仮想辺を順にたどります。たどる列が短ければ、2 本の列に共通する末尾部分の先頭の節点（補助木の親と仮想辺をたどった列の合流点）を求めます。共通する末尾を取り除いた後の列が空になる場合もあります。これは元の木の LCA とは限りません。各節点の反転フラグに従って向きを追いながら、回転なしで両側の積を集めて接続します。列が長い場合は、従来どおり `expose` を使います。作用つきの型は常に `expose` を使います。`expose` を使う手順では、元の木の LCA で、最初の端点 `u` 側の優先辺を残します。
- **`edge_side_prod`（作用なしの型）**: 隣り合う 2 点の補助木の関係から、短い親列の上で反転を追跡し、片側の積を直接求めます。必要なら、全体の積と逆元を使って反対側の積にします。親列が長いときは、従来どおり `expose` を使います。作用つきの型は常に `expose` を使います。
- **`set`**: 作用も逆元もない型で補助木が浅ければ、`v` の値を書き換えて、親の側へ積を計算し直すだけです。構造は変わりません。浅くないとき、逆元つきの型（仮想辺に積を持つ）、作用つきの型は、従来どおり splay や `expose` で反映します。

## Verify

- Library Checker「Dynamic Tree Vertex Add Path Sum」: `LinkCutTreeSum<long long>` で、辺リストつきのコンストラクタ `LinkCutTreeSum<long long> tree(a, edges)` による構築、`cut` と `link_unchecked` による辺の張り替え、`set` による加算、`path_prod` による経路和を行います（`tests/verify/link_cut_tree/dynamic_tree_vertex_add_path_sum.test.cpp`）。
- Library Checker「Dynamic Tree Vertex Add Subtree Sum」: `LinkCutTreeGroup<long long, add, zero, neg>` を辺リストつきで構築し、頂点の加算と辺の張り替えを行い、頂点 `v` の親を `p` とした部分木の和を `edge_side_prod(p, v)` で求めます（`tests/verify/link_cut_tree/dynamic_tree_vertex_add_subtree_sum.test.cpp`）。
- Library Checker「Dynamic Tree Vertex Set Path Composite」: 非可換な `LinkCutTree<Affine, op, e>` を辺リストつきで構築し、頂点の 1 次関数（ModInt の係数）を `set` で書き換え、`path_prod(u, v)` で経路に沿った合成を求めます（`tests/verify/link_cut_tree/dynamic_tree_vertex_set_path_composite.test.cpp`）。
- 回帰テスト: `tests/link_cut_tree.cpp`（頂点数 31, 63, 64, 65, 129, 500 の鎖で、非可換な文字列連結と `LinkCutTreeSum` の `path_prod` を愚直な計算と照合。`make_root` と `set` を混ぜ、`path_prod` の直接集計と `expose` への切り替えの境界を跨ぐ。`prod` も一部で照合。頂点数 1, 2, 9, 31 の森に対するランダムな操作列を、隣接行列で持つ愚直な森と照合。`link` と `cut` の成否（`link_unchecked` は `void` で成否を返さないので、異なる成分の連結になることを確認）、`set`, `apply`, `prod`（非可換な文字列では両方向）、`path_prod`（実行の前後で根が変わらないことも確認）、`subtree_prod`, `edge_side_prod`（両方向、根が変わらないこと）、`component_prod`、`make_root` の後の `root`, `depth`, `parent`, `lca`、`connected`, `dist`, `jump`, `get` を確認。値なしの `LinkCutTree<>`、作用・逆元つきの可換な和、文字ごとのアフィン変換を作用に持つ非可換な文字列連結の 3 種類を使う。長さ $2 \times 10^5$ の鎖で、両向きの `apply`、`jump`、`subtree_prod`、`cut`、`component_prod`、および `LinkCutTreeSum` の `link` と `cut` の失敗時の挙動を確認。辺リストからの構築は、値なし・値ありで頂点 7 の小さな森を作り、`dist`, `connected`, `component_prod`, `make_root` 後の `apply`, `path_prod`, `edge_side_prod` を確認し、閉路を含む辺リストで `std::invalid_argument` が投げられることも確認）。
