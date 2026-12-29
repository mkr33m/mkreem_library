---
title: OfflineDynamicTreePath
documentation_of: //DataStructure/OfflineDynamicTreePath.hpp
---

## 概要

1 本の木に対する、辺の付け替え `relink`、頂点の値の置き換え `set`、2 頂点間の経路の積 `query_prod` を、入力の順に全部登録しておき、`solve()` で全問い合わせの答えをまとめて求めます。木は最初から最後まで 1 本の木のままです。経路の積は両端を含み、`u` から `v` へ向かう順に `op` を掛けるので、関数の合成のような非可換なモノイドも使えます。頂点は $0$ 始まりです。

オフライン処理なので、ある問い合わせの答えを使って後の操作を決めること（強制オンライン）はできません。そのような問題や、森・経路への作用・LCA・部分木の積が要る問題は、[LinkCutTree](https://mkr33m.github.io/mkreem_library/DataStructure/LinkCutTree.hpp.html) を使います。

| やりたいこと | 使うもの |
| --- | --- |
| 答えを見ながら次の操作を決める。森を扱う。辺を 1 本ずつ張る・外す。経路への作用、LCA、距離、部分木の積 | [LinkCutTree](https://mkr33m.github.io/mkreem_library/DataStructure/LinkCutTree.hpp.html)（オンライン） |
| 操作を先にすべて読める。木が 1 本のまま辺を付け替え、頂点の値を置き換え、経路の積を求める | `OfflineDynamicTreePath`（このページ） |
| 操作を先にすべて読める。森に対する頂点への加算と、連結成分・隣接辺の片側の和 | [OfflineDynamicForestSum](https://mkr33m.github.io/mkreem_library/DataStructure/OfflineDynamicForestSum.hpp.html) |

`#include "DataStructure/OfflineDynamicTreePath.hpp"` で使えます（C++17 以降）。`LinkCutTree.hpp` も一緒に読み込まれます。

## 使用例

### 可換な和

頂点 $i$ の値を $2^i$ にして、経路の和を求めます。操作は登録した順に反映され、`query_prod` が返す番号が `solve()` の添字になります。

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "DataStructure/OfflineDynamicTreePath.hpp"

long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }

int main() {
    // 頂点 i の値は 2^i。辺は 0-1, 1-2, 2-3, 1-4, 4-5
    std::vector<long long> a = {1, 2, 4, 8, 16, 32};
    std::vector<std::pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 3}, {1, 4}, {4, 5} };
    OfflineDynamicTreePath<long long, add, zero, true> tree(a, edges);  // 和は可換なので true

    tree.query_prod(0, 3);    // 問い合わせ 0: 経路 0, 1, 2, 3 の和 1 + 2 + 4 + 8
    tree.relink(2, 3, 5, 3);  // 辺 2-3 を外し、辺 5-3 を張る
    tree.query_prod(0, 3);    // 問い合わせ 1: 経路 0, 1, 4, 5, 3 の和 1 + 2 + 16 + 32 + 8
    tree.set(1, 100);         // 頂点 1 の値を 2 から 100 に置き換える
    tree.query_prod(2, 3);    // 問い合わせ 2: 経路 2, 1, 4, 5, 3 の和 4 + 100 + 16 + 32 + 8
    tree.query_prod(3, 3);    // 問い合わせ 3: 頂点 3 だけの和 8

    for (long long x : tree.solve()) std::cout << x << '\n';
    // 15
    // 59
    // 160
    // 8
}
```

和だけなら、`add`, `zero` の代わりに `monoid::Sum<long long>::op`, `monoid::Sum<long long>::e` も使えます（Verify のコードがこの形です）。

### 非可換な積（関数の合成）

頂点に 1 次関数 $x \mapsto ax+b$ を持たせ、経路に沿った合成を求めます。`op(f, g)` は $f$ を先に、$g$ を後に適用する関数で、`query_prod(u, v)` は `u` 側の関数から順に適用した合成です。向きを変えると結果が変わります。

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "DataStructure/OfflineDynamicTreePath.hpp"

struct Affine { long long a, b; };  // x -> a x + b
// f を先に、g を後に適用する合成
Affine compose(Affine f, Affine g) { return {g.a * f.a, g.a * f.b + g.b}; }
Affine identity_map() { return {1, 0}; }

int main() {
    // 頂点 0..3 の関数は 2x+1, x+3, 3x, x-1。辺は 0-1, 1-2, 2-3
    std::vector<Affine> f = { {2, 1}, {1, 3}, {3, 0}, {1, -1} };
    std::vector<std::pair<int, int>> edges = { {0, 1}, {1, 2}, {2, 3} };
    OfflineDynamicTreePath<Affine, compose, identity_map> tree(f, edges);

    tree.query_prod(0, 2);    // 問い合わせ 0: 頂点 0, 1, 2 の順に適用 → 6x + 12
    tree.query_prod(2, 0);    // 問い合わせ 1: 頂点 2, 1, 0 の順に適用 → 6x + 7
    tree.relink(2, 3, 0, 3);  // 辺 2-3 を外し、辺 0-3 を張る
    tree.query_prod(3, 2);    // 問い合わせ 2: 経路 3, 0, 1, 2 → 6x + 6
    tree.set(0, {1, 10});     // 頂点 0 の関数を x+10 に置き換える
    tree.query_prod(3, 2);    // 問い合わせ 3: 経路 3, 0, 1, 2 → 3x + 36

    for (const Affine& g : tree.solve()) std::cout << g.a << ' ' << g.b << '\n';
    // 6 12
    // 6 7
    // 6 6
    // 3 36
}
```

## 操作早見表

$n$ は頂点数、$q$ は登録した操作（`relink`, `set`, `query_prod`）の合計です。

```cpp
template<class S, auto op, auto e, bool Commutative = false>
class OfflineDynamicTreePath {
public:
    OfflineDynamicTreePath(std::vector<S> values, std::vector<std::pair<int, int>> edges);
    void reserve(int m);
    void relink(int u, int v, int w, int x);
    void set(int u, const S& value);
    int query_prod(int u, int v);
    std::vector<S> solve() const;
};
```

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `OfflineDynamicTreePath(values, edges)` | 頂点 `i` の初期値を `values[i]`、最初の木の辺を `edges` にする | $O(n)$ |
| `reserve(m)` | 操作 `m` 個分の記録領域を確保する（呼ばなくても動く） | $O(m)$ |
| `relink(u, v, w, x)` | 辺 $u$–$v$ を外し、辺 $w$–$x$ を張る | 償却 $O(1)$ |
| `set(u, value)` | 頂点 `u` の値を `value` に置き換える | 償却 $O(1)$ |
| `query_prod(u, v)` | 経路 `u` から `v` の積を求める問い合わせを登録し、$0$ 始まりの問い合わせ番号を返す | 償却 $O(1)$ |
| `solve()` | 全問い合わせの答えを、登録した順に並べて返す（`const`） | $O((n+q)\log(n+1))$ |

登録の時間は、`S` のコピーを定数時間としたものです。

## 仕様

### 型引数

| 引数 | 内容 |
| --- | --- |
| `S` | 頂点の値と積の型 |
| `op(x, y)`, `e()` | 結合的な積と、その単位元。`op(x, y)` は $x$ の後ろに $y$ をつなげた積。関数名（static メンバ関数も可）で渡す |
| `Commutative` | `op` が可換なら `true`。逆向きの積を持たず、軽くなる。既定は `false` |

`op` が可換でないのに `Commutative = true` にすると答えが誤ります（検出はされません）。可換な `op` に `false` を指定しても正しく動きますが、その分だけ重くなります。

### 操作の意味

- 操作は、登録した順に起こります。`query_prod` の答えは、それより前に登録した `relink` と `set` をすべて反映した木に対するものです。
- `relink(u, v, w, x)` は、その時点の木にある辺 $u$–$v$ を外し、$w$–$x$ を張ります。辺は無向なので、`u` と `v`、`w` と `x` の順は問いません。外した後の 2 つの成分を $w$–$x$ がつなぎ、木が保たれる必要があります。同じ辺を張り直すことも可能で、何も変わりません。辺の追加だけ、削除だけの操作は登録できません。
- `set(u, value)` は代入です。加算で更新する問題では、呼び出し側が各頂点の現在の値を持ち、足した結果を `set` に渡します（Verify の「Dynamic Tree Vertex Add Path Sum」がこの形です）。
- `query_prod(u, v)` は、`u` から `v` への単純路の頂点を、`u` 側から順に `op` で掛けた積です。両端を含みます。`u == v` なら `u` の値です。`query_prod(v, u)` は逆順の積になります。
- `solve()` の戻り値の添字は、`query_prod` が返した番号です。`relink` と `set` は番号を持ちません。問い合わせが 1 つもなければ空の `vector` を返します。
- `solve()` は `const` で、何度でも呼べます。呼ぶたびに最初から計算し直し、登録済みの全問い合わせの答えを返します。`solve()` の後に操作を足して、もう一度呼んでもかまいません。

### 前提

- 頂点番号の範囲と、辺の本数（`edges.size() + 1 == values.size()`。$n = 0$ のときは辺が $0$ 本）は `assert` で検査します（`NDEBUG` では検査しません）。
- 最初の `edges` が木をなすこと、`relink` が上のとおり実在する辺の付け替えで木を保つこと、頂点番号が範囲内であることは、呼び出し側が保証します。守られないときの動作は保証しません。
- 頂点数が `INT_MAX / 4` を超えると、コンストラクタが `std::length_error` を投げます。操作の件数など内部の番号と件数も `int` に収まる必要があります（検査はしません）。
- `op` は結合的で、`e()` はその単位元とします。`op`, `e` と `S` のコピーは定数時間と仮定します。浮動小数点数のように結合法則が厳密には成り立たない型では、操作を足すと、前から登録済みの問い合わせの丸め結果が変わることがあります。

### 計算量

- `solve()` 1 回の時間は $O((n+q)\log(n+1))$、空間は $O(n+q)$ です。呼ぶたびに同じだけかかります。
- 償却を含むので、1 つの操作ごとの時間は保証されません。操作列全体で見積もってください。

### オーバーフロー

桁あふれの検出も補正もありません。符号付き整数の桁あふれは未定義動作です。途中の積は、いずれもどこかの時点の木の経路の一部の積なので、和であれば、どの時点でも全頂点の値（絶対値）の総和が `S` に収まれば足ります。mod で答える問題では、ModInt のように桁あふれしない型を使います。

## アルゴリズム

登録した操作を先に調べ、入力に合わせて次の方法を選びます。

1. **核が常に 1 本の経路のとき。** すべての `relink` の $u, v, w, x$ を、最初の木で結ぶ最小の部分木を核と呼びます。核の外の頂点は、核からぶら下がる枝になり、辺が変わりません。操作列を最後まで追っても核の各頂点の次数が $2$ 以下なら、核は常に 1 本の経路です（`relink` が 1 回もないときは、核が頂点 $0$ だけなので 2. になります）。この経路の頂点を、連続する最大 $16$ 個（`Commutative` なら $64$ 個）ずつ葉に詰めた平衡木で持ちます。各節点は部分列の積を、順方向と逆方向の両方で持ち（`Commutative` なら 1 つ）、向きの反転は参照の最下位ビットを変えるだけです。子から親への参照も、親の番号に加えて、自分が左右どちらの子か、親から見て反転しているかを持ちます。`relink` は、列を辺 $u$–$v$ で左右に切り、$w$–$x$ がつなぐ端に合わせて必要なら反転し、連結します。切って外れた内部節点は捨てずに、連結で作る節点として再利用します。`set` は葉から根へ積を更新します。`query_prod` は、2 頂点の葉から親の参照をたどって最初に共通になる節点を求め、その下の経路上で、反転の向きを追いながら、積を作ります。兄弟部分木の積の取り方は、テンプレート引数 `Commutative`（モノイドの性質そのものではなく、指定した値）に従います。`Commutative` が `true` なら、区間の外にある兄弟の代わりに単位元を使って、すべての兄弟を同じ手順で掛けます。`false` なら、区間に入る兄弟だけを残し、それらを順序に従って掛けます。枝の頂点は、両端から親を直接たどって掛けます。核の外で両端からのたどりが合流したら、合流点は一度だけ含めます。核に達したときだけ、2 頂点の核での位置の間の核の積を挟みます。
2. **そうでないとき。** 木を根付き木として、各頂点の親の番号で持ちます。`relink` は、切り離される側で、新しい辺の端点から外す辺の端点までの親の向きを反転して付け替えます。`query_prod` は、2 頂点から根まで親を直接たどって列にします。共通の末尾（LCA より根側）を除き、LCA を 1 回だけ含めて、`u` 側から順に積を取ります。
3. **打ち切り。** 1. と 2. のどちらも、直接たどった量の合計に、頂点数と操作数に比例する上限を設けます。2. では、1 回の `query_prod` でたどる 2 本の親列の長さの合計が $4096$ を超えるときも、残りの上限を待たずに早期に切り替えます。上限を超えたら、そこまでの結果を捨てて、[LinkCutTree](https://mkr33m.github.io/mkreem_library/DataStructure/LinkCutTree.hpp.html) で最初から処理し直します。辺の付け替えは `cut` と `link_unchecked`、頂点の置き換えは `set`、経路の積は根を変えない `path_prod` です。`LinkCutTree` の構築は、辺リストから線形時間で行います。ここで使う `LinkCutTree` は遅延作用なしの値付き 1 本木で、頂点数が $128$ 以上なら、`LinkCutTree` 側の内部最適化（`CompactTree`）が働くことがあります。内部で通常の splay 木へ移行しても、公開 API と結果は変わりません。詳しくは [LinkCutTree](https://mkr33m.github.io/mkreem_library/DataStructure/LinkCutTree.hpp.html) を参照してください。

枝や木が深いと、直接たどる量が上限を超えて、結局 `LinkCutTree` が処理します。上限が線形なので、無駄になる時間を加えても、全体で $O((n+q)\log(n+1))$ です。

## Verify

- Library Checker「Dynamic Tree Vertex Add Path Sum」: 頂点の値を呼び出し側で持ち、加算を `set` に直して、`OfflineDynamicTreePath<long long, monoid::Sum<long long>::op, monoid::Sum<long long>::e, true>` に登録します（`tests/verify/offline_dynamic_tree/dynamic_tree_vertex_add_path_sum.test.cpp`）。
- Library Checker「Dynamic Tree Vertex Set Path Composite」: 頂点の 1 次関数（ModInt の係数）を持つ非可換な `OfflineDynamicTreePath<Affine, op, e>` で、`set`、`relink`、`query_prod` を登録します。`solve()` の合成に、問い合わせごとの $x$ を代入して答えます（`tests/verify/offline_dynamic_tree/dynamic_tree_vertex_set_path_composite.test.cpp`）。
- 回帰テスト: `tests/offline_dynamic_tree.cpp`。ランダムな木、頂点数 $8192$ の鎖、鎖に枝がぶら下がった木で、`relink`、`set`、`query_prod` を混ぜた操作列を、同じ操作を行う `LinkCutTree` と照合します。可換な和と、非可換な 1 次関数の合成（mod $998244353$ の係数。係数 $0$ の関数も含む）を使い、途中の `solve()` と再実行の結果も確かめます。核が 1 本の経路になる入力では、分割と再連結を繰り返しても、向きと左右を持つ親参照と再利用した節点が正しく積を返すことを、この照合で確かめます。頂点数 $0$ のときと、辺の付け替えがない長い鎖への全長の問い合わせの繰り返し（直接たどる上限を超えて `LinkCutTree` に切り替わる）も確認します。
