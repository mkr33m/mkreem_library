---
title: HeavyLightLazy
documentation_of: //Graph/HeavyLightLazy.hpp
---

## 概要

木の頂点または辺に値を持たせ、**パス**と**部分木**への一括作用と、その範囲の積（和・最小・最大など）を求めます。HL 分解で並べた列を遅延セグメント木で管理するので、パスは $O(\log^2 N)$、部分木と一点は $O(\log N)$ です。配列用の [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) と**同じ作用の定義 `A`**（下の「作用の定義」）を使えるので、配列で書いた作用をそのまま木に使えます。C++17 以降、GCC / Clang で使えます（`__int128` を使います）。

- `HeavyLightLazyFor<A, Commutative = false>`: 作用の定義 `A`（任意のモノイド `S` と作用 `F`）を渡す版です。`op` が非可換でもよく、パスの積は `u` から `v` へ進む順に取ります。`op` が可換なときだけ `Commutative = true` にでき、逆順の積を省けます。
- `HeavyLightLazyMonoid<S, op, e, F, mapping, composition>`: 6 引数で書く従来の形式です。`HeavyLightLazyFor<LazyAction<S, op, e, F, mapping, composition>>` と同じです。
- `HeavyLightLazy<T, Sum>`: 区間加算・区間代入と、和・最小・最大。`A` の定義は要りません。

どれも `Tree<W>` から構築します（`tree.build()` は不要）。値を頂点に置くか辺に置くかは `HeavyLightTarget::Vertex`（既定）と `HeavyLightTarget::Edge` で選びます。内部は [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) を `Order::HeavyFirst` で作ったもの（上の 3 つは `HeavyFirst` 固定）で、`lca`, `jump`, `depth`, `in`, `out`, `vertex_at` などもそのまま使えます。

| 目的 | 使うもの |
| --- | --- |
| パス・部分木への加算・代入と、和・最小・最大 | `HeavyLightLazy` |
| 上記以外の作用（アフィン変換、塗りつぶしなど）、非可換な積 | `HeavyLightLazyFor<A>`（従来の書き方なら `HeavyLightLazyMonoid`） |
| 同じ作用を配列の区間に使う | `LazySegtreeFor<A>`（[LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html)） |
| 部分木だけへの一括作用 | [EulerTour_Lazy](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Lazy.hpp.html)（[EulerTour](https://mkr33m.github.io/mkreem_library/Graph/EulerTour.hpp.html) を参照） |
| パスの区間列挙だけ。独自のデータ構造と組み合わせる | `EulerTourIndex` の `for_each_path` |

## 使用例

区間加算・区間和の作用 `AddSum` を、木（`HeavyLightLazyFor`）と、頂点を HL 順に並べた配列（`LazySegtreeFor`）の両方に使います。部分木は HL 順で連続した区間 `[in(v), out(v))` なので、同じ結果になります。`op`（和）は可換なので `Commutative = true` にします。

```cpp
#include <iostream>
#include <vector>
#include "Graph/HeavyLightLazy.hpp"

// 区間加算・区間和。この 1 つの定義を木と配列の両方に使う。
struct AddSum {
    using S = long long;  // 要素と積（区間の和）
    using F = long long;  // 作用（各要素に足す値）
    static S op(S x, S y) { return x + y; }
    static S e() { return 0; }
    static S mapping(F f, S x, int len) { return x + f * len; }  // len 個の各要素に f を足す（積 x は len * f だけ増える）
    static F composition(F f, F g) { return f + g; }             // g の後に f
    static F id() { return 0; }                                  // 省略可
};

int main() {
    Tree<> tree(5);       // 根は 0。tree.build() は不要。
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(2, 3);
    tree.add_edge(2, 4);
    const std::vector<long long> a = {5, 3, 4, 1, 2};  // 頂点 v の初期値は a[v]

    HeavyLightLazyFor<AddSum, true> hld(tree, a);
    std::vector<long long> by_order(hld.size());  // HL 順 {0, 2, 3, 4, 1} に並べた値
    for (int t = 0; t < hld.size(); ++t) by_order[t] = a[hld.vertex_at(t)];
    LazySegtreeFor<AddSum> seg(by_order);

    hld.apply_subtree(2, 100);              // 頂点 2, 3, 4 に 100。値は 0:5, 1:3, 2:104, 3:101, 4:102
    seg.apply(hld.in(2), hld.out(2), 100);  // 部分木 2 は HL 順の [1, 4)
    std::cout << hld.prod_subtree(2) << ' ' << seg.prod(hld.in(2), hld.out(2)) << '\n';  // 307 307

    hld.apply_path(1, 4, 10);  // 頂点 1, 0, 2, 4 に 10。値は 0:15, 1:13, 2:114, 3:101, 4:112
    std::cout << hld.prod_path(1, 4) << ' ' << hld.get(3) << '\n';  // 254 101
}
```

加算・代入と和・最小・最大だけなら `HeavyLightLazy` で足ります。頂点に値を持たせ、パスへの加算と部分木への代入を行います。

```cpp
#include <iostream>
#include <vector>
#include "Graph/HeavyLightLazy.hpp"

int main() {
    Tree<> tree(5);       // 根は 0。tree.build() は不要。
    tree.add_edge(0, 1);  // 辺 ID 0
    tree.add_edge(0, 2);  // 辺 ID 1
    tree.add_edge(2, 3);  // 辺 ID 2
    tree.add_edge(2, 4);  // 辺 ID 3

    // 頂点 v の初期値は a[v]
    HeavyLightLazy<> hld(tree, std::vector<long long>{5, 3, 4, 1, 2});
    std::cout << hld.sum_path(1, 4) << '\n';  // 14。1 → 0 → 2 → 4 の 3 + 5 + 4 + 2

    hld.add_path(1, 4, 10);  // 頂点 1, 0, 2, 4 に 10 を足す。値は 0:15, 1:13, 2:14, 3:1, 4:12
    std::cout << hld.sum_path(1, 4) << ' ' << hld.min_subtree(2) << '\n';  // 54 1

    hld.assign_subtree(2, 0);  // 頂点 2, 3, 4 を 0 にする
    std::cout << hld.sum_path(1, 4) << ' ' << hld.max_path(1, 4) << '\n';  // 28 15
    std::cout << hld.get(3) << '\n';  // 0
}
```

辺に値を持たせます。辺の初期値は木の重みで、重みを省いた辺は 1 です。

```cpp
#include <iostream>
#include "Graph/HeavyLightLazy.hpp"

int main() {
    Tree<> tree(4);
    tree.add_edge(0, 1, 2);  // 辺 ID 0、重み 2
    tree.add_edge(1, 2, 3);  // 辺 ID 1、重み 3
    tree.add_edge(1, 3, 4);  // 辺 ID 2、重み 4

    HeavyLightLazy<> hld(tree, HeavyLightTarget::Edge);  // 辺 i の初期値は木の重み
    std::cout << hld.sum_path(2, 3) << '\n';  // 7。2 → 1 → 3 の辺 1, 2 の 3 + 4

    hld.add_path(0, 3, 1);  // 0 → 1 → 3 の辺 0, 2 に 1 を足す
    std::cout << hld.get(0) << ' ' << hld.get(1) << ' ' << hld.get(2) << '\n';  // 3 3 5
    std::cout << hld.sum_subtree(1) << '\n';  // 8。頂点 1 の部分木にある辺 1, 2。辺 0（頂点 1 と親を結ぶ）は含まない
    std::cout << hld.sum_path(2, 2) << '\n';  // 0。u == v のパスに辺はない
}
```

非可換なモノイドへの作用です。要素は文字列、積は連結、作用は区間の塗りつぶしです。`HeavyLightLazyMonoid` の代わりに `HeavyLightLazyFor<LazyAction<Text, concat, unit, char, paint, overwrite>>` と書いても同じです。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "Graph/HeavyLightLazy.hpp"

using Text = std::string;
Text concat(const Text& a, const Text& b) { return a + b; }  // op
Text unit() { return {}; }                                    // e
Text paint(char c, const Text&, int n) { return Text(n, c); } // n 個の要素をすべて c にした積
char overwrite(char f, char) { return f; }                    // composition(f, g): g の後に f。後の作用が勝つ

int main() {
    Tree<> tree(5);
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(2, 3);
    tree.add_edge(2, 4);

    HeavyLightLazyMonoid<Text, concat, unit, char, paint, overwrite> hld(
        tree, std::vector<Text>{"a", "b", "c", "d", "e"});  // 頂点 v の初期値は a[v]
    std::cout << hld.prod_path(1, 4) << ' ' << hld.prod_path(4, 1) << '\n';  // bace ecab
    std::cout << hld.prod_subtree(0) << '\n';  // acdeb。重い子 2 の部分木を先に、頂点 1 は最後

    hld.apply_path(1, 3, 'x');  // 頂点 1, 0, 2, 3 を x にする
    std::cout << hld.prod_path(4, 1) << ' ' << hld.prod_subtree(2) << '\n';  // exxx xxe

    hld.set(4, "E");    // 頂点 4 の値を "E" に置き換える
    hld.apply(1, 'y');  // 頂点 1 だけ y にする
    std::cout << hld.prod_path(4, 1) << ' ' << hld.get(1) << '\n';  // Exxy y
}
```

## 作用の定義

`HeavyLightLazyFor<A>` と配列用の `LazySegtreeFor<A>` は、同じ `A` を受け取ります。`A` は次のどちらかで用意します。

- 型 `S`, `F` と、static メンバ `op`, `e`, `mapping`, `composition`（任意で `id`）を持つ構造体。
- `LazyAction<S, op, e, F, mapping, composition>`。`id` もあるなら末尾に `id` を足します。`op`, `e`, `mapping`, `composition`, `id` は関数名で渡します。`LazySegtree<S, op, e, F, mapping, composition, id>` は、これを `LazySegtreeFor` に渡した別名です。

| メンバ | 内容 |
| --- | --- |
| `S` | 要素の型。積も `S` |
| `F` | 作用の型 |
| `op(x, y)` | 結合的な積。**左から右**の順で、可換でなくてよい。木では、`prod_path(u, v)` は `u` 側が左、`prod_subtree(v)` は後述の DFS 順 |
| `e()` | `op` の単位元。空の積の値 |
| `mapping(f, x, len)` または `mapping(f, x)` | `len` 個の要素の積 `x` に対し、各要素へ `f` を作用させた後の積を返す。`mapping` は通常の関数として、2 引数版か 3 引数版のどちらか 1 つだけを定義する（オーバーロードや関数テンプレートにはできない。配列側の `LazySegtreeFor` も同じ）。`len` を使わない作用（区間加算と最小値など）は 2 引数で書ける |
| `composition(f, g)` | `g` の後に `f` を適用する合成作用。`apply_*` を続けて呼ぶと、後の作用が `f` になる |
| `id()`（任意） | 単位作用 |

`mapping`, `composition` は、通常の遅延セグメント木と同じく、**長さを考慮した作用と積の連結が両立する**ことを要求します。`a`, `b` は各積の要素数です。

- `mapping(f, op(x, y), a + b) == op(mapping(f, x, a), mapping(f, y, b))`
- `mapping(composition(f, g), x, len) == mapping(f, mapping(g, x, len), len)`
- `id` を渡すときは、`mapping(id(), x, len) == x`、`composition(id(), f) == composition(f, id()) == f`。

補足です。

- `len` は、その積に含まれる**実際の要素数**で、1 以上です（セグメント木の余白は含みません）。一点への作用では 1 です。空の範囲に作用させたときは、何もせず `mapping` も呼ばれません。
- 未作用の状態は、通常 `std::optional<F>` で別に持つので、`F` に既定構築・比較・単位作用は要りません。`id()` があり、`F` を `==` で比較できるときだけ、そのフラグを省き、`id()` と等しい作用を何もしないものとして扱います（比較できない `F` の `id` は使われません）。
- 作用の合成 `composition` は非可換でもかまいません。`op` の可換性とは別で、`Commutative` は `op` だけに関係します。
- ライブラリは桁あふれを検出も拡張もしません。`S` の積、`mapping` の結果、そして `composition` で溜めた未反映の作用（区間加算なら、重ねた加算量の合計）が、それぞれ `S`, `F` に収まる必要があります。符号付き整数の桁あふれは未定義動作です。mod の計算なら、毎回 mod を取るか modint を使ってください。

## 操作

`u`, `v` は頂点番号です。`i` は、頂点モードなら頂点番号、辺モードなら辺 ID（`add_edge`, `add_directed_edge` を呼んだ順の $0,1,\ldots$）です。辺モードの `*_subtree(v)` は、`v` の部分木の中にある辺が対象で、`v` と親を結ぶ辺は含みません。

以下の時間は、`S`, `F`（`HeavyLightLazy` では `T`, `Sum`）が定数サイズで、コピー・演算・作用などが定数時間であるとした値です。文字列の例のように要素の大きさが長さに依存する型では、その分が掛かります。

### `HeavyLightLazyFor<A, Commutative = false>`

`S`, `F`, `action_type`（= `A`）を型として持ちます。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `HeavyLightLazyFor(tree, a, target = Vertex)` | 初期値は `a[i]`。`a.size()` は頂点モードなら $N$、辺モードなら $N-1$（違うと `std::invalid_argument`）。値を省く構築はない | $O(N)$ |
| `get(i)` | 値の取得（`const`） | $O(\log N)$ |
| `set(i, x)` | 値を `x` に置き換える | $O(\log N)$ |
| `apply(i, f)` | 1 要素に作用 `f` を適用する | $O(\log N)$ |
| `apply_path(u, v, f)` | `u` から `v` へのパス上の各頂点（辺）に作用 `f` を適用する | $O(\log^2 N)$ |
| `apply_subtree(v, f)` | 部分木の各頂点（辺）に作用 `f` を適用する | $O(\log N)$ |
| `prod_path(u, v)` | `u` から `v` へ進む順の積。空なら `e()`（`const`） | $O(\log^2 N)$ |
| `prod_subtree(v)` | 部分木の積（順序は下記）。空なら `e()`（`const`） | $O(\log N)$ |
| `on_edges()` | 辺モードなら真 | $O(1)$ |

`Commutative` は、`op` が可換なときだけ `true` にします。逆向きの積を持たなくなり、構築・更新・集計の定数倍が軽くなります。

### `HeavyLightLazyMonoid<S, op, e, F, mapping, composition>`

`HeavyLightLazyFor<LazyAction<S, op, e, F, mapping, composition>>`（`Commutative = false`、`id` なし）を継承し、構築と操作は上の表と同じです。`op`, `e`, `mapping`, `composition` は関数名で渡します。

### `HeavyLightLazy<T, Sum>`

`T` は値の型（既定は `long long`）、`Sum` は区間和の型です。`Sum` の既定は、`T` が 4 バイト以下の整数なら `long long`、それ以外は `T` です。値は `T` に、各区間の和は `Sum` に収まる必要があります。`long long` の値の和が溢れうるなら `HeavyLightLazy<long long, __int128>` とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `HeavyLightLazy(tree, target = Vertex)` | 頂点モードの初期値は全部 0。辺モードの初期値は木の辺の重み（下記） | $O(N)$ |
| `HeavyLightLazy(tree, a, target = Vertex)` | 初期値は `a[i]`。`a.size()` は頂点モードなら $N$、辺モードなら $N-1$ | $O(N)$ |
| `get(i)`, `set(i, x)` | 値の取得、`x` への代入 | $O(\log N)$ |
| `add_path(u, v, x)`, `assign_path(u, v, x)` | `u` から `v` へのパス上の頂点（辺）に `x` を足す、`x` を代入する | $O(\log^2 N)$ |
| `add_subtree(v, x)`, `assign_subtree(v, x)` | `v` の部分木の頂点（辺）に `x` を足す、`x` を代入する | $O(\log N)$ |
| `sum_path(u, v)`, `min_path(u, v)`, `max_path(u, v)` | パス上の和（`Sum`）、最小、最大 | $O(\log^2 N)$ |
| `sum_subtree(v)`, `min_subtree(v)`, `max_subtree(v)` | 部分木の和、最小、最大 | $O(\log N)$ |
| `prod_path(u, v)`, `prod_subtree(v)` | 和・最小・最大・個数を `Node`（`sum`, `min`, `max`, `len`）にまとめて返す | $O(\log^2 N)$, $O(\log N)$ |
| `on_edges()` | 辺モードなら真 | $O(1)$ |

## 注意

- 木は連結で、辺が $N-1$ 本の根付き木です。有向木（`add_directed_edge(親, 子)`）も使えますが、パスは辺の向きによらず無向木としての最短パスです。条件を満たさない木や、値の個数が合わない場合は `std::invalid_argument` を投げることがありますが、すべての不正な入力を検出できるとは限りません。正しい木を渡してください（詳細は [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html)）。構築後は `tree` を参照しません。
- 頂点番号と、`i` の範囲外は `assert` で検査します（`NDEBUG` を定義すると検査しません）。
- `HeavyLightLazy` で値を省く辺モードの初期値は、`add_edge`, `add_directed_edge` に渡した重みです。重みを省くと 1 なので、0 から始めたいときは重み 0 を渡すか、値の配列 `a` を渡します。`T` が木の重みの型 `W` から構築できないときは、この構築で `std::invalid_argument` を投げます。
- 辺モードで `u == v` のパスには辺が 1 本もありません。`add_path`, `assign_path`, `apply_path` は何もせず（`mapping` も呼ばれません）、積は空です。空の積は、`sum_path` が 0、`min_path` が `std::numeric_limits<T>::max()`、`max_path` が `std::numeric_limits<T>::lowest()`、`HeavyLightLazyFor::prod_path` が `e()` です。葉の `*_subtree` や、$N=1$ の辺モードも同じです。
- `HeavyLightLazyFor` で 1 要素だけに作用させるには `apply(i, f)` を使います。辺モードでは `i` が辺 ID です。頂点モードの `apply_path(v, v, f)` も同じ働きです。
- `prod_path(u, v)` は、`op` の左側が `u` 側です。`prod_path(v, u)` は逆順の積になります。
- `Commutative = true` は、`op` が可換なときだけ指定します。逆向きの積を持たず、パスを下から上へたどる区間にも順方向の積を使うので、`op` が非可換だと答えが誤り、検出もされません。
- `prod_subtree(v)` の順序は、`EulerTourIndex` の `Order::HeavyFirst` の DFS 順、つまり重い子（部分木が最大の子。同じ大きさなら隣接リストで先の子）の部分木を先に訪れ、残りの子は隣接リストの順です。隣接リスト順の DFS 順とは異なることがあります（上の例の `acdeb`）。辺モードでは、各辺を子側の頂点の位置で並べた順です。
- `Commutative = false` では、各節点が順方向と逆方向の積を持ち、同じ `mapping` を両方に作用させます。`mapping` が「作用の定義」の 2 つの式を満たせば、並びを逆にした積にも正しく働きます。

## 実装メモ

- `EulerTourIndex(tree, Order::HeavyFirst)` では `in(v)` と `chain_pos(v)` が一致するので、パスの区間（`for_each_path`）と部分木の区間 `[in(v), out(v))` を同じ列に対して使えます。パスは $O(\log N)$ 個の区間に分かれ、それぞれ遅延セグメント木を 1 回操作します。
- 辺は子側の頂点の位置に置きます。根の位置は使わないので 1 つ詰め、セグメント木の長さは $N-1$ です。パスでは LCA の位置を除きます。部分木は、詰める前の位置では `[in(v) + 1, out(v))` として `v` の親辺を含めず、詰めたセグメント木上では `[in(v), out(v) - 1)` です。
- 非可換な積のため、節点ごとに順方向と逆方向の積を持ちます。`for_each_path` が `rev` を真にして渡す区間では、逆方向の積を使います。`Commutative = true` では、順方向の積だけを持ちます。
- 更新は、区間の両端を通る節点だけで遅延を子へ降ろします。`HeavyLightLazyFor` の `get`, `prod_path`, `prod_subtree` は降ろさず（そのため `const`）、節点の積に未反映の作用を下から順に重ねて読みます。
- 未作用は `std::optional<F>` で表すので、`F` に単位作用は要りません。`id()` と `==` が使えるときは、フラグを持たず `id()` との比較で判定します。

## Verify

- AOJ GRL_5_E: 辺モードの `HeavyLightLazy` で、根から `v` へのパスへの加算 `add_path(0, v, w)` と、パスの和 `sum_path(0, v)` を行います（`tests/verify/contest_hld_topk/GRL_5_E.test.cpp`）。
- Library Checker「Vertex Set Path Composite」: `HeavyLightLazyMonoid` で頂点の 1 次関数を持ち、`apply_path(u, u, f)` で点を書き換え、`prod_path(u, v)` で合成します（`tests/verify/contest_hld_topk/vertex_set_path_composite.test.cpp`）。
- 回帰テスト: `tests/contest_hld_topk.cpp`（スター・パス・ランダムな木について、有向・無向、`build()` の有無、頂点・辺の各モードで、加算・代入・一点代入・和・最小・最大・塗りつぶし・非可換な文字変換の積を愚直解と照合。`HeavyFirst` の頂点順と区間、値の個数の不一致で `std::invalid_argument`、長さ $2\times10^5$ のパスと `int` の値）。
- 回帰テスト: `tests/generic_lazy_tree.cpp`（頂点数 1〜65 のランダムな木の頂点・辺の各モードで、`get`, `set`, `apply`, `apply_path`, `apply_subtree`, `prod_path`（両方向）, `prod_subtree` を愚直解と照合。順序を検出する非可換な積（`Commutative = false`、`id` なし。`mapping` の `len` が実要素数に一致することも確認）と、可換な和にアフィン作用を載せたもの（`Commutative = true`、`id` あり）の 2 種類を使う。非可換な積は、HL 順の配列に対する `LazySegtreeFor` の結果とも比較）。
