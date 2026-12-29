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

最初の森が辺リストで与えられるときは、辺リストつきのコンストラクタで線形時間に構築できます。値のベクトルは右辺値（`std::move(values)`）でも渡せます。根を変えずに経路の積を求める `path_prod(u, v)` と、隣り合う頂点の片側の積を求める `edge_side_prod(p, v)` も使えます。

辺を外す関数は 2 つあります。辺があるか分からないとき、または成否で分岐したいときは、`bool` を返す `cut(u, v)` を使います。辺があると分かっているときは、成否を返さない `cut_unchecked(u, v)` が使えます。`NDEBUG` で簡易表現の経路上の辺を外すときは、隣接の検査も省けます。選び方は「仕様と注意」の「`link`, `cut`」にまとめました。

作用なしの値つきの型で、辺リストから 1 本の木を作り、`cut` または `cut_unchecked` の直後に `link_unchecked` で辺を付け替えながら、`set` や `path_prod` などで答える使い方には、内部に専用の高速な処理があります。条件と、通常の補助木へ移る場合は「辺リストから作った 1 本の木の高速な処理」にまとめました。公開されている操作と根の意味は、どの場合も同じです。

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

### 辺を付け替え続ける

頂点数 128 以上の 1 本の木を辺リストで作り、`cut` または `cut_unchecked` の直後に `link_unchecked` で辺を付け替えます。この使い方は、内部で高速に処理されます（「辺リストから作った 1 本の木の高速な処理」）。外す辺があると分かっているので、成否を返さない `cut_unchecked` を使います。成否で分岐するなら `cut` です。頂点数 200 の鎖で、値はすべて 1 です。`values` は後で使わないので、`std::move` で渡します。入力は要りません。

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "DataStructure/LinkCutTree.hpp"

int main() {
    const int n = 200;
    std::vector<long long> values(n, 1);
    std::vector<std::pair<int, int>> edges;
    for (int i = 1; i < n; ++i) edges.emplace_back(i - 1, i);  // 鎖 0-1-2-...-199
    LinkCutTreeSum<long long> tree(std::move(values), edges);  // values は右辺値で渡す
    assert(tree.path_prod(0, 199) == 200);

    // 辺 99-100 は必ずあるので cut_unchecked で外し、すぐに 0 と 100 をつなぐ
    // 経路は 99, 98, ..., 1, 0, 100, 101, ..., 199
    tree.cut_unchecked(99, 100);
    tree.link_unchecked(100, 0);
    assert(tree.root(199) == 99);  // 根は cut のときと同じ。つないだ木の根は、0 の木の元の根 99

    tree.set(0, 1000);
    assert(tree.path_prod(99, 100) == 99 + 1000 + 1);     // 経路 99, ..., 1, 0, 100
    assert(tree.path_prod(99, 199) == 99 + 1000 + 100);   // 経路 99, ..., 1, 0, 100, ..., 199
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
| `LinkCutTree(n, edges)` | 頂点 $0, \ldots, n-1$ と辺リスト `edges`（`std::vector<std::pair<int, int>>`）の森を作る。閉路があれば `std::invalid_argument`。値ありなら全頂点が `e()` | 全部 | $O(n + m)$（$m$ は辺の数） |
| `LinkCutTree(values, edges)` | 値つきで、辺リストの森を作る。閉路があれば `std::invalid_argument`。`values` は右辺値でもよい（簡易な表現で始めるときは移動して使い、そうでなければコピーする） | 値あり | $O(n + m)$ |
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
| `cut_unchecked(u, v)` | 辺があると分かっているときだけ使う（`NDEBUG` で簡易表現の経路上なら隣接の検査を省く。`assert` 有効時や通常の補助木では確認する）。戻り値はなく、根は成功した `cut` と同じ | 全部 | 償却 $O(\log n)$ |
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
| `cut_unchecked(u, v)` | 成功した `cut(u, v)` と同じで、`u` と `v` がそれぞれの木の根になる |
| `dist(u, v)`, `jump(u, v, k)`, `prod(u, v)`, `apply(u, v, f)` | 先頭の引数 `u` の属する木の根が `u` になる（`-1` を返すときも同じ） |
| `subtree_prod(r, v)` | `r` の属する木の根が `r` になる |
| その他（`root`, `depth`, `parent`, `lca`, `connected`, `get`, `set`, `path_prod`, `edge_side_prod`, `component_prod`） | 変わらない |

`root(v)` を連結成分の代表として使うときは、間に根を動かす操作を挟まないでください。連結判定だけなら `connected` を使います。

### `link`, `cut`

- `link(u, v)` は、`u` と `v` が別の木のときだけ、両者を結ぶ辺を張ります。`u == v` や、すでに同じ木にあるときは `false` を返し、何も変えません（閉路や多重辺は作れません）。
- `link_unchecked(u, v)` は、同じ木かどうかの検査を省きます。`u` と `v` が**別の木に属する**ことが必須です。同じ木に呼ぶと（`u == v` を含む）構造が壊れ、以降の結果は不定です。構築のように、別の木と分かっているときに使います。
- `cut(u, v)` は、`u` と `v` を結ぶ辺があれば外します。`cut(v, u)` でも同じ辺を外せます。辺がなければ `false` です（別の木、同じ木で隣り合っていない、`u == v` のすべてを含みます）。
- `cut_unchecked(u, v)` は、`u` と `v` を結ぶ辺が**あることが必須**で、成否を返しません（`void`）。外した後の根は、成功した `cut(u, v)` と同じです（`u` と `v` がそれぞれの木の根になります）。辺がない組（別の木、同じ木で隣り合っていない、`u == v` のすべてを含みます）に呼ぶと、`assert` で検出されます。`NDEBUG` を定義すると検出されず、以降の結果は不定です。

| 状況 | 使う関数 |
| --- | --- |
| `u` と `v` の間に辺があるか分からない。成否で処理を分けたい | `cut` |
| 辺があると分かっている（問題の保証、まだ外していない辺リストの辺、直前に張った辺など） | `cut_unchecked` |

どちらも、辺を外した後の使い方は同じで、直後に `link_unchecked` で付け替えると、辺リストから作った 1 本の木の高速な処理でまとめて扱われます。`cut_unchecked` が隣接の検査（平衡木をたどります）を省くのは、`NDEBUG` を定義していて、簡易表現の経路を持つ木で処理できるときだけです。`assert` が有効なときは隣接を確認します。通常の補助木では `cut` を呼ぶので、検査は省けません。時間の上限はどちらも償却 $O(\log n)$ です。

### 辺リストからの構築

- `LinkCutTree(n, edges)`, `LinkCutTree(values, edges)` は、`edges` の各 `(u, v)` を辺とする森を作ります。辺の向きと順序は問いません。木ごとの根は決まっていません。
- 辺リストが閉路を含むと、`std::invalid_argument` を投げます。自己ループと多重辺も閉路です。頂点番号が範囲外のときは `assert` で検査します。
- `LinkCutTree(values, edges)` の `values` は、右辺値（`std::move(values)`）でも渡せます。次の節の簡易な表現で始めるときは、値を移動して使います。そうでないときはコピーします。右辺値で渡した後の `values` は使わないでください。
- 構築は、葉から順に辺を取り除く線形時間の処理で、`link_unchecked` を繰り返しません。
- 通常の補助木で始める場合、構築した直後はすべての辺が内部で仮想辺（優先パスに含まれない辺）になっています。そのため、最初の 1 回の操作が $O(n)$ かかることがあります。次の節の条件を満たすときは、この状態を作らず、簡易な表現で始めます。

### 辺リストから作った 1 本の木の高速な処理

`LinkCutTree(values, edges)` と `LinkCutTree(n, edges)` が次の条件をすべて満たすとき、通常の補助木を作らずに、専用の簡易な表現で始めます。公開されている操作の結果と、根の意味は変わりません。前者の頂点の値は `values` の指定値、後者は全頂点が単位元 `e()` です。

- 値ありで作用なしの型です（`LinkCutTreeSum`, `LinkCutTreeGroup`、作用を持たない `LinkCutTree<S, op, e>`）。
- 頂点数（`values.size()` または `n`）が 128 以上 `INT_MAX / 4` 以下です。
- `edges.size() + 1` が頂点数に等しく、辺リストが 1 本の木です。閉路があれば、他の構築と同じく `std::invalid_argument` を投げます。

値なしの型（`LinkCutTree<>`）、作用つきの型、複数の木からなる森、頂点数が範囲外のときは、従来どおり通常の補助木です。

木の直径の頂点数が $\lfloor n/2 \rfloor$ 以上なら、その 1 本の経路を平衡木で持ちます（以下、**経路を持つ木**）。経路にない枝は、親を直接たどります。それ以外の木は、親配列だけで持ちます。

この表現が向くのは、先の操作を見ずに 1 つずつ処理し、`cut` または `cut_unchecked` の直後に `link_unchecked` で辺を付け替えながら、`set`, `prod`, `path_prod`, `edge_side_prod`, `component_prod` で答える使い方です。`cut`, `cut_unchecked` の後、`link_unchecked` で再連結するまでを「切断中」と呼びます。

**簡易な表現のまま処理する操作**

- `size`, `get`: いつでも。切断中でも移りません。
- `cut(u, u)`: いつでも `false` を返し、何も変えません。切断中でも移りません。
- `cut(u, v)`（`u != v`）: 切断中でなく、辺があれば、ただちに論理的な状態を切断して `true` を返します。経路を持つ木では、経路上の辺のときです。内部の構造変更は、次が `link_unchecked` なら、切断と再連結をまとめて 1 回で行います。
- `cut_unchecked(u, v)`: 辺があることが前提なので、`cut` と同じ条件（切断中でなく、経路を持つ木では経路上の辺）のとき切断します。`NDEBUG` を定義していれば隣接の検査を省き、`assert` が有効なら確認します。
- `link_unchecked(u, v)`: 切断中で、付け替えが内部の探索の上限に収まるとき。経路の端に近い短い枝の先に付ける場合は、経路の端を縮めたり伸ばしたりして対応します。
- 切断中でないとき（木は 1 本のままです）:
  - `make_root`, `root`: そのまま答えます。
  - `connected` は真、`link` は `false`（何も変えません）を返します。
  - `set`: 作用も逆元もない型ではそのまま行います。逆元つきの型では、親をたどる上限以内のときです。
  - `prod`, `path_prod`: 親をたどる上限以内のとき。ただし例外として、逆元つきの型で経路を持つ木に呼ぶと、上限以内でも通常の補助木へ移ります（下の移行条件）。
  - `edge_side_prod`, `component_prod`（逆元つきの型）: 親をたどる上限に関係なく、そのまま答えます。親配列だけの木の `edge_side_prod` は、後で説明する未集計の辺を戻す分だけ、1 回が長くなることがあります。
  - `subtree_prod(r, v)`: `r == v`、または `r` と `v` が隣り合うとき。根を `r` に変えて答えます。上の 2 つと同様に、上限に関係なく答えます。隣り合う頂点への呼び出しでも、親配列だけの木では、未集計の辺を戻す分だけ 1 回が長くなることがあります。

**通常の補助木へ移る場合**

次のどれかが起きると、その時点の値、根、辺（切断中なら切断も）を保ったまま、通常の splay 木を使う補助木へ移ります。移るのは全体で高々 1 回です。以後は通常の補助木で処理し、簡易な表現には戻りません。

- `depth`, `parent`, `lca`, `dist`, `jump` を呼んだとき。
- `subtree_prod(r, v)` を、`r != v` かつ隣り合わない組に呼んだとき。
- 切断中に、上の「移らない」操作（`size`, `get`, `cut(u, u)`, 条件を満たす `link_unchecked`）以外を呼んだとき。`connected`, `link`, `set`, `root`, 問い合わせ、`cut(u, v)` や `cut_unchecked(u, v)` の続けての呼び出しを含みます。切断を反映した状態で処理します。
- 簡易な表現が扱えない辺に `cut` または `cut_unchecked` を呼んだとき。辺のない組（`u != v`。`cut` は `false` を返します）のほか、経路を持つ木で、経路にない枝の辺を切る場合も含みます。`cut_unchecked` は辺があることが前提なので、後者だけが該当します。
- 付け替えや問い合わせ、逆元つきの `set` が、親を直接たどる上限（定数）を超える深い枝にかかるとき。親配列だけの逆元つきの木では、更新する頂点や新しい辺の両端から、中心または外した辺までの列がこの上限を超えるときです。また、経路の端から遠い内部へのつなぎ替えのように、簡易な表現が扱わない形のとき。
- 逆元つきの型で、経路を持つ木に `prod` または `path_prod` を呼んだとき。親配列だけの木では、枝が浅ければ移りません。

移行には $O(n)$ かかります。移るのは最初の操作とは限りません。移る前の各操作は、償却 $O(\log n)$ です（親をたどる探索の上限は定数で、経路を伸ばすときの `vector` の再確保は単発の $O(n)$）。親配列だけの逆元つきの木では、`edge_side_prod` と、隣り合う頂点への `subtree_prod` の 1 回が $O(n)$ かかることがありますが、未集計の辺を戻す回数は、それまでに外した回数以下です。外す列の長さは上限以下なので、操作列全体では償却されます。構築 $O(n + m)$、全体 $O((n + q)\log(n + 1))$、空間 $O(n)$ は、通常の補助木のときと同じです。実装の詳細は「アルゴリズム」の最後に書きました。

### 部分木と連結成分

- `subtree_prod(r, v)` は、`r` を根としたとき、`v` と、`v` から見て `r` と反対側にある頂点の値の積です。頂点 `p` が `v` に隣り合うなら、`subtree_prod(p, v)` は、`p` と `v` を結ぶ辺を外したときの `v` 側の連結成分の積になります。`subtree_prod(v, v)` は `component_prod(v)` と同じです。
- `edge_side_prod(p, v)` は、`p` と `v` を結ぶ辺を外したときの `v` 側の連結成分の積です。`subtree_prod(p, v)` と同じ値ですが、根を変えません。`p` と `v` が隣り合うことが必要で、`assert` で検査します（`NDEBUG` を定義すると検査されず、隣り合わない `p`, `v` を渡したときの結果は保証されません）。`edge_side_prod(v, p)` は `p` 側の積で、両側の 2 つの積を `op` で結合した値が `component_prod(v)` になります（一般の可換群で成り立つ関係で、加算に限りません）。
- `component_prod(v)` は、`v` を含む木の全頂点の積です。引数は 1 つで、根にも向きにも依存しません。
- 部分木・連結成分の積は、逆元のある可換群（`inverse` を指定した型）でだけ使えます。`inverse` を指定するには `Commutative = true` が必要です（`static_assert`）。
- 部分木の全頂点への作用は扱えません。作用は経路だけです。作用つきの型に `inverse` を足すと、経路への作用の後でも、部分木・連結成分の積が正しく求まります。

### 計算量

- 辺リストなしの構築は $O(n)$、辺リストつきは $O(n + m)$（$m$ は辺の数）です。空間は $O(n)$ です。
- `size` と、作用なしの型の `get` は $O(1)$ です。そのほかの操作は、いずれも償却 $O(\log n)$ です。作用ありの型の `get` も同じです。`path_prod`, `edge_side_prod` も償却 $O(\log n)$ です。
- 辺リストで構築して通常の補助木で始めると、全辺が仮想辺の状態から始まるので、最初の 1 操作に $O(n)$ かかることがあります。上の「辺リストから作った 1 本の木の高速な処理」で始めた場合、移行前の各操作は償却 $O(\log n)$ です（経路を伸ばすときの `vector` の再確保は単発の $O(n)$）。親配列だけの逆元つきの木では、`edge_side_prod` と、隣り合う頂点への `subtree_prod` の 1 回が $O(n)$ かかることがありますが、未集計の辺を戻す回数は外した回数以下で、外す列の長さは上限（512）以下です。通常の補助木への移行は全体で高々 1 回で、$O(n)$ かかります。最初の操作とは限りません。どちらでも、構築から $q$ 回の操作までの合計は $O((n + q)\log(n + 1))$、空間は $O(n)$ です。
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
- 通常の splay 操作は再帰しません。簡易な表現の平衡木の構築や連結は $O(\log n)$ の深さで再帰し、親をたどる固定長の配列も使いますが、元の木の深さに比例するスタックは使いません。長さ $2 \times 10^5$ の鎖のような深い木でも使えます。
- 参照だけの関数も内部の構造を書き換えるので、同じ木を複数スレッドから同時に使わないでください。

## アルゴリズム

森を、根から下る**優先パス**に分け、各パスを splay 木で持ちます。`expose(v)`（根から `v` までを 1 本の優先パスにつなぎ替え、`v` を splay 木の根にする）の後は、根から `v` までの積が splay 木全体の積として読めます。`make_root` は、`expose` の後に経路を反転して、`v` を根にします。反転と作用は遅延して、下の節点へ必要なときに降ろします。

非可換な積は、反転しても向きを保つために、順方向と逆方向の積を両方持ち、反転で入れ替えます。部分木の積は、各頂点が、優先パスに属さない子の部分木の積を持ちます。`expose` で優先パスが替わるたびに、逆元を使って付け替えます。作用は優先パス上の頂点にだけ掛かり、優先パスに属さない部分木の積には影響しないので、そのまま両立します。どの操作も `expose` と splay に帰着するので、償却 $O(\log n)$ です。

次の 3 つは、短い場合に構造を変えずに済ませる高速化です。前提条件、計算量、結果は変わりません。

- **`path_prod`（作用なしの型）**: `u`, `v` の両端から、補助木の親と仮想辺を順にたどります。たどる列が短ければ、2 本の列に共通する末尾部分の先頭の節点（補助木の親と仮想辺をたどった列の合流点）を求めます。共通する末尾を取り除いた後の列が空になる場合もあります。これは元の木の LCA とは限りません。各節点の反転フラグに従って向きを追いながら、回転なしで両側の積を集めて接続します。列が長い場合は、従来どおり `expose` を使います。作用つきの型は常に `expose` を使います。`expose` を使う手順では、元の木の LCA で、最初の端点 `u` 側の優先辺を残します。
- **`edge_side_prod`（作用なしの型）**: 隣り合う 2 点の補助木の関係から、短い親列の上で反転を追跡し、片側の積を直接求めます。必要なら、全体の積と逆元を使って反対側の積にします。親列が長いときは、従来どおり `expose` を使います。作用つきの型は常に `expose` を使います。
- **`set`**: 作用も逆元もない型で補助木が浅ければ、`v` の値を書き換えて、親の側へ積を計算し直すだけです。構造は変わりません。浅くないとき、逆元つきの型（仮想辺に積を持つ）、作用つきの型は、従来どおり splay や `expose` で反映します。

### 辺リストから作った 1 本の木の簡易表現

「辺リストから作った 1 本の木の高速な処理」の条件を満たす木は、`link_cut_tree_detail::CompactTree` で始めます。上の splay 木と優先パスは、移行するまで作りません。

- **構築**: 葉から順に辺を剥がして、各頂点の親を決めます。最後に残った辺の両側で、最後に剥がれた子をたどると、直径が得られます。
- **形**: 経路を持つ木では、直径の 1 本の経路を、連続した頂点を葉にまとめた平衡木で持ちます（非可換な積では両方向の積を持ち、葉では 1 回の走査で正順と逆順の積を同時に計算します）。経路上で隣り合う頂点を覚える配列は持たず、葉の端から求めます。葉の中なら並びの前後です。葉の端なら、平衡木を上り、その向きに兄弟がある最初の節点で、兄弟の部分木の近い側の端まで降ります（平衡木の高さに比例）。枝の頂点は親を直接たどります。親配列だけの木は、各頂点の親だけを持ちます。
- **逆元つきの型**: 型は可換群で、積 `op` と逆元 `inverse` で管理します。枝の頂点は、自身を根とする部分木の積を持ちます。経路上の頂点は、自身と、経路に含まれない枝の積を持ち、平衡木の葉にもその積を載せます。親配列だけの木は、公開上の根とは別の、内部の固定の根 `center` に向かって親をたどります。頂点が持つ積は、自身と、下の未集計でない子の部分木の積で、全体の積は別に 1 つ持ちます。
  - 辺の子側の部分木の積は、子が持つ値そのものです。親配列だけの木では、下の未集計の辺を戻した後の値です。
  - 親側の積は、全体の積に子側の積の逆元を合成して求めます。全体の積は、経路を持つ木では平衡木全体の積、親配列だけの木では別に持つ値です。
  - 経路上の隣り合う 2 頂点の辺は、平衡木の一部の積で求まります。
  - `component_prod` は全体の積です。一方、経路上の頂点だけの値の積は取り出せないので、経路を持つ木での `prod`, `path_prod` は、通常の補助木へ移ってから求めます。
- **未集計の辺（逆元つき、親配列だけの木）**: 直径の頂点数が $\lfloor n/2 \rfloor$ 未満の木では、`set` や付け替えのたびに祖先の積をすべて計算し直しません。子の寄与を親の積から外した辺を**未集計**として、親ごとの双方向リストに入れておきます。
  - 更新の前に、その頂点の積を親の積から外します。親の積が変わるので、その親の寄与も祖先から外し、と `center` まで進みます。すでに外した辺に着いたら、それより上には触れません。したがって、未集計の辺は、必ず `center` まで連続します。外す列が 512 本を超えるときは、通常の補助木へ移ります。
  - `set` は、外した後に、その頂点の積と全体の積だけを書き換えます。
  - 付け替えでは、新しい辺の両端について、同じように `center` までの辺を外します。切り離した部分木の根から新しい端点までの区間は、親の向きが逆になりますが、この辺はすでに未集計です。そのため、積を計算し直さず、リストの付け替えだけで向きを逆にします。全体の積は付け替えで変わりません。
  - `edge_side_prod(p, v)` は、隣り合う `p`, `v` のうち、親配列で子にあたる頂点の部分木の中の未集計の辺だけを戻して、その部分木の積を得ます。子が `v` ならそのまま `v` 側の積で、子が `p` なら、全体の積と逆元で `v` 側の積を求めます。`component_prod` は戻さずに、全体の積を返します。
  - 1 回の戻しは、未集計の辺が多いと $O(n)$ かかります。しかし、辺を戻す回数は、それまでに外した回数を超えず、外す列は 1 本が 512 本以下（付け替えは両端の 2 本）です。したがって、操作 1 回あたりでは、償却で上限（512）の定数倍です。
- **切断と再連結**: `cut`, `cut_unchecked` は、辺と切断の位置を覚えるだけで、構造は変えません。`cut_unchecked` は、辺があることを前提に、`NDEBUG` のとき、経路上の頂点の隣接の検査を省きます（`assert` が有効なときは確認します）。経路を持つ木では、経路上の辺だけを受け付け、枝の辺は移行して通常の補助木で切ります。次が `link_unchecked` なら、経路では平衡木を切断の位置で分けて、新しい辺でつなぎ直します。親配列では、切り離した部分木の親の向きを付け替えます。新しい辺の両端が、分けた 2 本の経路の端になるように、経路の端を縮めたり（縮めた部分は枝になります）、端につながる短い枝を経路に取り込んで伸ばしたりします。経路の延長は、初期の経路と累積の追加数を合わせて $n$ 頂点までです。超えるときは通常の補助木へ移ります。
- **打ち切り**: 親を直接たどる列は 512 頂点まで、経路の端の調整は 16 頂点以内の枝までです。超えたとき、または「仕様と注意」の同名の節に挙げた、対応しない問い合わせや形が来たときは、通常の補助木へ移ります。
- **移行**: その時点の値と辺から、通常の補助木を線形時間で作ります。切断中なら、この補助木で `cut` をやり直し、そうでなければ今の根を `make_root` で設定します。値、根、辺は移行の前後で変わりません。

## Verify

- Library Checker「Dynamic Tree Vertex Add Path Sum」: `LinkCutTreeSum<long long>` で、値のベクトルを `std::move` で渡す辺リストつきのコンストラクタ `LinkCutTreeSum<long long> tree(std::move(a), edges)` による構築、`cut_unchecked` と `link_unchecked` による辺の張り替え、`set` による加算、`path_prod` による経路和を行います（`tests/verify/link_cut_tree/dynamic_tree_vertex_add_path_sum.test.cpp`）。
- Library Checker「Dynamic Tree Vertex Add Subtree Sum」: `Sum` を `monoid::Sum<long long>` の別名とし、その `Sum::op`, `Sum::e` と、符号を反転する `neg` で `LinkCutTreeGroup<long long, Sum::op, Sum::e, neg>` を、値のベクトルを `std::move` で渡して辺リストつきで構築します。`cut_unchecked` と `link_unchecked` による辺の張り替えと、`set` による加算を行い、頂点 `v` の親を `p` とした部分木の和を `edge_side_prod(p, v)` で求めます（`tests/verify/link_cut_tree/dynamic_tree_vertex_add_subtree_sum.test.cpp`）。
- Library Checker「Dynamic Tree Vertex Set Path Composite」: 非可換な `LinkCutTree<Affine, op, e>` を、値のベクトルを `std::move` で渡して辺リストつきで構築し、`cut_unchecked` と `link_unchecked` による辺の張り替え、頂点の 1 次関数（`unsigned` の係数。合成は mod 998244353 で行う）を `set` で書き換える操作、`path_prod(u, v)` による経路に沿った合成を行います（`tests/verify/link_cut_tree/dynamic_tree_vertex_set_path_composite.test.cpp`）。
- 回帰テスト: `tests/link_cut_tree.cpp`（頂点数 31, 63, 64, 65, 129, 500 の鎖で、非可換な文字列連結と `LinkCutTreeSum` の `path_prod` を愚直な計算と照合。`make_root` と `set` を混ぜ、`path_prod` の直接集計と `expose` への切り替えの境界を跨ぐ。`prod` も一部で照合。頂点数 1, 2, 9, 31 の森に対するランダムな操作列を、隣接行列で持つ愚直な森と照合。`link` と `cut` の成否（`link_unchecked` は `void` で成否を返さないので、異なる成分の連結になることを確認）、`set`, `apply`, `prod`（非可換な文字列では両方向）、`path_prod`（実行の前後で根が変わらないことも確認）、`subtree_prod`, `edge_side_prod`（両方向、根が変わらないこと）、`component_prod`、`make_root` の後の `root`, `depth`, `parent`, `lca`、`connected`, `dist`, `jump`, `get` を確認。値なしの `LinkCutTree<>`、作用・逆元つきの可換な和、文字ごとのアフィン変換を作用に持つ非可換な文字列連結の 3 種類を使う。長さ $2 \times 10^5$ の鎖で、両向きの `apply`、`jump`、`subtree_prod`、`cut`、`component_prod`、および `LinkCutTreeSum` の `link` と `cut` の失敗時の挙動を確認。辺リストからの構築は、値なし・値ありで頂点 7 の小さな森を作り、`dist`, `connected`, `component_prod`, `make_root` 後の `apply`, `path_prod`, `edge_side_prod` を確認し、閉路を含む辺リストで `std::invalid_argument` が投げられることも確認）。
- 回帰テスト（辺リストから作った 1 本の木の高速な処理）: `tests/link_cut_tree.cpp` の次の 7 つ。`changing_paths`, `changing_branches`, `stretch_ends`, `dirty_branches` は、遅延作用つきの型が常に通常の補助木で処理されることを使い、それに同じ操作列を行った結果と照合します（`dirty_branches` は一部を愚直な和とも照合）。`double_trim` は愚直な計算と、`long_dirty_chain` と `conversion_limits` は固定の期待値と照合します。
  - `changing_paths`: 頂点数 127, 128, 261, 1025, 8193。長い 1 本の経路の両端に、頂点数 3 と 5 の枝がある木を、辺の順をシャッフルして作ります。経路の途中の辺を外し、2 つの部分の向きを選んでつなぎ直す操作を 512 回繰り返し、`set` の後の `get`, `root` と、`path_prod`, `prod`（`LinkCutTreeGroup` では `edge_side_prod` の両方向と `component_prod`）を照合します。最後に、経路の内部への接続、その後の `parent`, `connected`, `link`, `dist`、通常の補助木への移行後の挙動も確認します。型は `LinkCutTreeSum`、`LinkCutTreeGroup`、非可換な文字列連結（頂点数 1000 未満のみ）です。127 は高速な処理の条件（頂点数 128 以上）を満たさない場合、128 は境界です。
  - `changing_branches`: 頂点 $v$ の親が $\lfloor (v-1)/2 \rfloor$ である頂点数 512 の木（直径が短い）。葉ではない頂点とその子からなる小さな部分木を、別の頂点の下へ付け替えるたびに、`root`, `set`, `path_prod`, `edge_side_prod` の両方向を照合します。また、切断だけして連結せずに問い合わせる場合と、コピーした森の独立性、重複した辺（閉路）を含む辺リストで `std::invalid_argument` が投げられることも確認します。
  - `stretch_ends`: 頂点数 300。頂点 0 から 296 までの 297 頂点の経路と、頂点 4 につく 3 頂点の枝からなる木で、辺 150-151 を外して経路の端 296 と枝の先 299 をつなぎます。経路の端を縮めて、枝を取り込む操作になります。`LinkCutTreeSum` の `path_prod`、`LinkCutTreeGroup` の `edge_side_prod` の両方向、`root` を全頂点で照合し、最後に `cut(297, 4)` で非連結になることを確認します。
  - `dirty_branches`: 頂点 $v$ の親が $\lfloor (v-1)/3 \rfloor$ である頂点数 128 の木（直径が短く、親配列だけで持つ）に、`LinkCutTreeGroup` を使います。ランダムな辺を外し、切断した両側から選んだ任意の頂点どうしをつなぐ操作を 2048 回行います（再連結まで `tree` には問い合わせません）。外す前に、辺の両端とランダムな 2 頂点を `set` し、付け替えるたびに `root(0)` と `component_prod(0)` を照合します。7 回に 1 回は付け替えた辺の `edge_side_prod` の両方向を愚直な和と、64 回に 1 回は全辺の両方向を遅延作用つきの型と照合します。未集計の辺をためた後に、一部だけ戻す場合と、全部戻す場合を調べます。
  - `long_dirty_chain`: 頂点数 20000 の `LinkCutTreeGroup`（値はすべて 1）。頂点 0 を中心とする星から始め、頂点 2 から順に `cut_unchecked(0, i)` の直後に `link_unchecked(i, i-1)` を行い、鎖に変えます。未集計の辺が長く続く状態で、`set` の後の `edge_side_prod(0, 1)`, `edge_side_prod(1, 0)` の期待値を確認します。コピーを使って 2 つの場合を調べます。集計が済んだ後の深い位置への `set` が親列の上限に達して通常の補助木へ移るときの、`edge_side_prod`, `get`, `component_prod`。切断中の再連結で上限に達するときの、`root`, `edge_side_prod`, `path_prod`。
  - `double_trim`: 頂点数 190。頂点 0 から 159 までの鎖に、頂点 16 につく 15 頂点の枝（160 から 174）と、頂点 $159-d$ につく 15 頂点の枝（175 から 189）がある木です。`d` は 16 と 17 で試します。辺 79-80 を外して枝の先 174 と 189 をつなぎ、次にその辺を外して 79-80 に戻し、最後に 79-80 を外して 0 と 159 をつなぎます（3 回の付け替え）。最初の付け替えは、経路の両端を縮めて枝を取り込む場合です。縮める頂点数は、左が 16（0 から 15）、右が `d`（159 から）で、上限は 16 です。`d = 17` では右が上限を超えるので、左を処理した後に通常の補助木へ移ります。各回で、`LinkCutTreeGroup`（`cut` で外す）の `edge_side_prod` の両方向と `root`、非可換な文字列連結（`cut_unchecked` で外す）の `path_prod` の両方向と `root` を、愚直な計算と照合します。
  - `conversion_limits`: 頂点数 128 の鎖（境界）。`LinkCutTreeSum` を `(n, edges)` で作り（値は単位元）、`set`、`path_prod`、`cut` の直後の `link_unchecked`、`root` を確認します。続けて、コピーに辺でない組の `cut` を呼ぶと `false` で、`path_prod` の答えが変わらないこと、`cut_unchecked` の後に非連結になり、外した 2 頂点がそれぞれの木の根になることを確認します。`std::vector<bool>` の右辺値で作る可換性を仮定しない一般型の `LinkCutTree<bool, either, no>`（`either` は論理和なので、演算自体は可換）でも、`cut_unchecked` の直後の `link_unchecked` と `path_prod` を確認します。`LinkCutTreeGroup` は、`connected` が真で `link` が失敗すること、`subtree_prod` が `r == v` と隣接する組で根を変えて答えること、切断中のコピーを別々に操作しても元の森に影響しないことを確認します。さらに、端の枝を取り込む容量を超える付け替えで通常の補助木へ移った後も、`root`, `edge_side_prod`, `path_prod`, `dist`, `component_prod` が付け替え後の木と一致することを確認します。
