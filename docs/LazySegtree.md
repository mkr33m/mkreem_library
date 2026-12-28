---
title: LazySegtree
documentation_of: //DataStructure/LazySegtree.hpp
---

区間への更新と区間の集計を、どちらも $O(\log N)$ 時間で行う遅延セグメント木です。次の 2 通りで使えます。

- 作用を自分で定義する: `LazySegtree`（関数名を渡す）と `LazySegtreeFor`（作用を 1 つの型にまとめて渡す）。任意のモノイド `S` と作用 `F` を扱えます。
- 競技でよく使う作用があらかじめ用意された 3 種類: 区間加算・区間代入で和・最小・最大を求める `RangeAddSetSum`、区間に $x\leftarrow ax+b$ を作用させて和を求める `RangeAffineSum`、$0/1$ 列の区間反転・代入で個数・転倒数・最長連続を求める `RangeFlip`。

作用を 1 つの型 `A` にまとめておくと、同じ `A` を木の [HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) の `HeavyLightLazyFor<A>` にも渡せます。配列と木で、作用の定義を共有できます。区間は半開区間 $[l,r)$、添字は $0$ 始まりです。C++17 以降で使えます。GCC / Clang の `__int128` を使います。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 区間加算・区間代入、区間の和・最小・最大 | `RangeAddSetSum<T, Sum>` |
| 区間の加算・代入・乗算（まとめて $x\leftarrow ax+b$）、区間和。mod の計算も可 | `RangeAffineSum<T>` |
| $0/1$ 列の区間反転・区間代入、$1$ の個数・転倒数・最長連続 | `RangeFlip` |
| 上のどれにも当てはまらない作用・集計（非可換な積、区間長を使う作用など） | `LazySegtree` / `LazySegtreeFor`（下の「LazySegtree / LazySegtreeFor」） |
| 同じ作用を木のパス・部分木に対して使う | [HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) の `HeavyLightLazyFor<A>` |
| 区間 chmin / chmax と加算、区間和 | [SegmentTreeBeats](https://mkr33m.github.io/mkreem_library/DataStructure/SegmentTreeBeats.hpp.html) |
| 区間を等差数列で上書き・加算 | [LazySegtree_arith](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree_arith.hpp.html) / [LazySegtree_arith_add](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree_arith_add.hpp.html) |
| 区間更新がなく、一点更新と区間積だけ | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |

## 使用例

### 作用を自分で定義する

区間代入と区間和です。関数名を `LazySegtree` に渡します。代入する値はどれも有効な作用で、恒等作用がないので `id` は省略します。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/LazySegtree.hpp"

using ll = long long;
ll op(ll a, ll b) { return a + b; }                // 区間の積（和）
ll e() { return 0; }                               // op の単位元
ll mapping(ll f, ll, int len) { return f * len; }  // len 個の要素をすべて f にしたときの和
ll composition(ll f, ll) { return f; }             // composition(f, g): g の後に f。後の代入が勝つ

int main() {
    LazySegtree<ll, op, e, ll, mapping, composition> seg(std::vector<ll>{3, 1, 4, 1, 5, 9});
    seg.apply(1, 4, 2);  // {3, 2, 2, 2, 5, 9}
    std::cout << seg.prod(0, 6) << ' ' << seg.prod(2, 5) << '\n';  // 23 9

    seg.apply(0, 3, 10);  // {10, 10, 10, 2, 5, 9}
    seg.set(5, 0);        // {10, 10, 10, 2, 5, 0}
    std::cout << seg.get(2) << ' ' << seg.all_prod() << '\n';  // 10 37

    // 左端 0 から和が 25 以下に収まる最大の右端と、右端 6 から和が 10 以下に収まる最小の左端
    std::cout << seg.max_right(0, [](ll s) { return s <= 25; }) << ' '
              << seg.min_left(6, [](ll s) { return s <= 10; }) << '\n';  // 2 3

    for (ll x : seg.to_vector()) std::cout << x << ' ';  // 10 10 10 2 5 0
    std::cout << '\n';
}
```

### 同じ作用を配列と木で使う

区間加算と区間和を 1 つの型 `RangeAddSum` にまとめ、配列の `LazySegtreeFor` と、木の `HeavyLightLazyFor` の両方に渡します。積 `op`（和）が可換なので、木には `Commutative = true` を指定します。

```cpp
#include <iostream>
#include <vector>
#include "Graph/HeavyLightLazy.hpp"  // DataStructure/LazySegtree.hpp も読み込まれる

struct RangeAddSum {
    using S = long long;  // 区間の和
    using F = long long;  // 各要素に足す値
    static S op(S x, S y) { return x + y; }
    static S e() { return 0; }
    static S mapping(F f, S x, int len) { return x + f * len; }
    static F composition(F f, F g) { return f + g; }
    static F id() { return 0; }
};

int main() {
    std::vector<long long> a = {5, 3, 4, 1, 2};

    LazySegtreeFor<RangeAddSum> seg(a);
    seg.apply(1, 4, 10);  // {5, 13, 14, 11, 2}
    std::cout << seg.prod(0, 5) << ' ' << seg.prod(0, 2) << '\n';  // 45 18

    Tree<> tree(5);       // 根は 0。tree.build() は不要。
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(2, 3);
    tree.add_edge(2, 4);
    HeavyLightLazyFor<RangeAddSum, true> hld(tree, a);  // 頂点 v の初期値は a[v]
    hld.apply_path(1, 4, 10);  // 頂点 1, 0, 2, 4 に 10 を足す。値は 0:15, 1:13, 2:14, 3:1, 4:12
    std::cout << hld.prod_path(1, 4) << ' ' << hld.prod_subtree(2) << '\n';  // 54 27
}
```

### 用意された 3 種類

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "DataStructure/LazySegtree.hpp"

int main() {
    // 区間加算・区間代入と、和・最小・最大
    std::vector<long long> a = {5, 3, 8, 1, 9};
    RangeAddSetSum<long long> seg(a);
    seg.add(1, 4, 10);      // {5, 13, 18, 11, 9}
    seg.assign(0, 2, 7);    // {7, 7, 18, 11, 9}
    std::cout << seg.sum(0, 5) << ' ' << seg.min(2, 5) << ' ' << seg.max(0, 3) << '\n';  // 52 9 18
    // 左端 0 からの和が 30 以下に収まる最大の右端
    std::cout << seg.max_right(0, [](const auto& x) { return x.sum <= 30; }) << '\n';    // 2

    // 区間の x <- a x + b と、区間和
    RangeAffineSum<long long> aff(std::vector<long long>{1, 2, 3, 4});
    aff.apply(1, 4, 2, 1);  // x <- 2x + 1。{1, 5, 7, 9}
    aff.add(0, 2, 10);      // {11, 15, 7, 9}
    aff.assign(2, 4, 0);    // {11, 15, 0, 0}
    std::cout << aff.sum(0, 4) << ' ' << aff.get(1) << '\n';  // 26 15

    // 0/1 列の区間反転
    std::string s = "1100101";
    RangeFlip bits(s);
    std::cout << bits.longest(0, 7) << '\n';  // 2（連続する 1 の最長）
    bits.flip(2, 5);                          // "1111001"
    std::cout << bits.longest(0, 7) << ' ' << bits.ones(0, 7) << ' '
              << bits.inversions(0, 7) << '\n';  // 4 5 8
}
```

modint で mod の計算をするときは、型 `T` に modint を指定します。このライブラリの `ModInt998244353` を使う、単独でコンパイルできる例です。

```cpp
#include <iostream>
#include <vector>
#include "Math/ModInt.hpp"
#include "DataStructure/LazySegtree.hpp"

int main() {
    using mint = ModInt998244353;
    std::vector<mint> a = {1, 2, 3, 4};
    RangeAffineSum<mint> seg(a);
    seg.apply(1, 4, 2, 1);  // [1, 4) の各要素を 2 * x + 1 にする。{1, 5, 7, 9}
    std::cout << seg.sum(0, 4).val() << ' ' << seg.sum(1, 3).val() << '\n';  // 22 12
}
```

## LazySegtree / LazySegtreeFor

```cpp
template <class S, auto op, auto e, class F, auto mapping, auto composition, auto id = nullptr>
using LazySegtree = LazySegtreeFor<LazyAction<S, op, e, F, mapping, composition, id>>;

template <class Action> class LazySegtreeFor;
```

### 作用の渡し方

| 書き方 | 内容 |
| --- | --- |
| `LazySegtree<S, op, e, F, mapping, composition, id>` | 関数名で渡す。`id` は省略できる。`LazySegtreeFor<LazyAction<同じ引数>>` の別名 |
| `LazyAction<S, op, e, F, mapping, composition, id>` | 同じ引数を 1 つの型にまとめる。`LazySegtreeFor<A>` と `HeavyLightLazyFor<A>` に渡せる |
| 自作の構造体 `A` | `using S`, `using F` と、`static` な `op`, `e`, `mapping`, `composition`（任意で `id`）を持つ型。`LazySegtreeFor<A>` と `HeavyLightLazyFor<A>` に直接渡せる |

`LazySegtreeFor<A>` は `S`, `F`, `action_type` の型名も持ちます。外部の ACL の `atcoder::lazy_segtree` 用に書いた `op`、`e`、`mapping(f, x)`、`composition`、`id` も、同じ順でそのまま渡せます。

| 引数 | 内容 |
| --- | --- |
| `S` | 要素（区間の積）の型。コピー・代入ができればよく、既定構築・比較は不要 |
| `op(x, y)` | 結合的な積。左から右の順に取る。可換でなくてよい |
| `e()` | `op` の単位元 |
| `F` | 作用の型。コピー・代入ができればよく、既定構築は不要。`==` での比較が要るのは、`id` を使うときだけ |
| `mapping(f, x, len)` または `mapping(f, x)` | `len` 個の要素の積 `x` に、各要素へ `f` を作用させた結果の積を返す。3 引数で呼べれば 3 引数版が使われる。オーバーロードやテンプレートにはしない |
| `composition(f, g)` | `g` の後に `f` を適用する合成作用。`apply` を続けて呼ぶと、後の作用が `f` |
| `id()` | 省略可。恒等作用 |

### 作用に必要な性質

- `(S, op, e)` はモノイドです。`op` は結合的で、`op(e(), x) == op(x, e()) == x`。
- `mapping` は区間の連結と両立します。`mapping(f, op(x, y), a + b) == op(mapping(f, x, a), mapping(f, y, b))`（`a`, `b` は `x`, `y` の要素数）。
- `mapping(composition(f, g), x, len) == mapping(f, mapping(g, x, len), len)`。
- `id` を渡すときは `mapping(id(), x, len) == x`、`composition(id(), g) == g`、`composition(f, id()) == f`。
- `len` は、渡す `x` が表す要素数です。木の末尾の余白は含めず、`0` では呼ばれません。区間長は `mapping` に渡されるので、`S` に長さを持たせる必要はありません。区間加算と和なら `x + f * len` です。
- 溢れの前提: 節点に溜まる作用は、伝播されるまで更新のたびに `composition` で重なります。重ねた作用と、`mapping` が返す区間積が、`F` と `S` に収まる必要があります。`LazySegtreeFor` は型を広げません（`RangeAddSetSum` と `RangeAffineSum` は内部で 128 ビット整数を使います）。`long long` のアフィン変換で 係数 `a` の絶対値が 2 以上の作用を重ねると溢れうるので、modint を使います。`len` は `int` なので、`F` や `S` が `int` のときは `f * len` を `long long` に直してから掛けます。

`id` を省略した場合と、`id` があっても `F` が `==` で比較できない場合は、未作用かどうかを `std::optional<F>` で別に持ちます。恒等作用がなくても、`F` が既定構築できなくても使えます。代入 `f = false` のように、`F` のどの値も有効な作用なら、こちらを使います。`id` を渡し、`F` が `==` で比較できる場合は、フラグと合成時の分岐を省き、`f == id()` の作用は何もしません。

### 操作

$N$ は `size()` です。以下の時間は、`op`、`mapping`、`composition` とコピーが $O(1)$ であるとした値です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `LazySegtreeFor<A>()` | 長さ $0$ | $O(1)$ |
| `LazySegtreeFor<A>(n)` | 長さ `n`。すべて `e()` | $O(N)$ |
| `LazySegtreeFor<A>(n, x)` | 長さ `n`。すべて `x` | $O(N)$ |
| `LazySegtreeFor<A>(a)` | `std::vector<S>` の `a` から作る | $O(N)$ |
| `size()` / `empty()` | 長さ、$N=0$ かどうか | $O(1)$ |
| `clear()` | すべての要素を `e()` にし、未伝播の作用も捨てる。初期値には戻らない | $O(N)$ |
| `get(i)` | 要素 `i`。`const` | $O(\log N)$ |
| `set(i, x)` | 要素 `i` を `x` に置き換える | $O(\log N)$ |
| `apply(i, f)` | 要素 `i` に作用 `f` | $O(\log N)$ |
| `apply(l, r, f)` | $[l,r)$ の各要素に作用 `f`。全体 `apply(0, size(), f)` は根だけを使う | $O(\log N)$、全体は $O(1)$ |
| `prod(l, r)` | $[l,r)$ の積を左から右の順に返す。空区間は `e()`。`const` | $O(\log N)$ |
| `all_prod()` | 全体の積。`const` | $O(1)$ |
| `max_right(l, pred)` / `max_right<pred>(l)` | 下記 | $O(\log N)$ |
| `min_left(r, pred)` / `min_left<pred>(r)` | 下記 | $O(\log N)$ |
| `to_vector()` | 現在の全要素を `std::vector<S>` で返す。内部で伝播するので `const` ではない。以後も更新できる | $O(N)$ |

- 構築は $0\le N\le2^{30}$ で、範囲外（負の数を含む）は `std::length_error` を送出します。実際にはメモリで制限されます。
- 区間は $0\le l\le r\le N$、点の添字は $0\le i<N$ で、違反は `assert` で検出されます（`NDEBUG` 下では検査されません）。
- 空区間への `apply` は何もせず、`prod(l, l)` は `e()` です。
- `n` だけで作る場合と `clear()` の後は、すべて `e()` です。葉に `e()` と違う状態が要るとき（たとえば `S` が値と $10$ の冪の組で、`e()` の冪は $1$、各葉の冪は $10$）は、`(n, x)` か `vector` で作ります。`clear()` の後は `set` で入れ直します。
- `set(i, x)` の後の `get(i)` は `x` です。それまでに `i` へ作用した内容は残りません。

### max_right / min_left

`pred` は `S` を受け取って `bool` を返す関数やラムダで、実行時の変数も取り込めます。`max_right<pred>(l)` のように関数名をテンプレート引数にもできます。

- `max_right(l, pred)` は、`pred(prod(l, r))` が真となる最大の `r`（$l\le r\le N$）を返します。`l == N` なら `N` です。
- `min_left(r, pred)` は、`pred(prod(l, r))` が真となる最小の `l`（$0\le l\le r$）を返します。`r == 0` なら `0` です。
- `pred(e())` は真にします（`assert` で検査。`NDEBUG` 下では検査されません）。
- `pred` は、区間を広げると真から偽へ高々一度だけ変わる（単調な）ものにします。単調でないと、最大・最小とは限りません。このときも、返る `r` は `pred(prod(l, r))` が真で、`r < N` なら `pred(prod(l, r + 1))` が偽です（`min_left` も同様）。
- `pred` の呼び出しは $O(\log N)$ 回です。探索する経路の遅延を伝播するので、どちらも `const` ではありません。

### 木で使う

`LazySegtreeFor<A>` に渡せる `A`（`LazyAction` を含む）は、[HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) の `HeavyLightLazyFor<A, Commutative = false>` にも渡せます。木のパスと部分木は、HL 分解で並べた列の区間として、同じ `mapping` と `composition` で更新・集計されます。`op` が可換なときだけ `Commutative = true` にでき、逆順の積を省けます。非可換な `op` では、逆順の積にも同じ `mapping` が適用されます。パスの向き、辺の ID、空パスなどは HeavyLightLazy を参照してください。

## 3 種類の違い

| | `RangeAddSetSum<T, Sum>` | `RangeAffineSum<T>` | `RangeFlip` |
| --- | --- | --- | --- |
| 要素 | `T`（整数型を想定） | `T`（整数、modint など） | $0$ または $1$ |
| 区間更新 | `add`、`assign` | `apply(l, r, a, b)`、`add`、`assign`、`multiply` | `flip`、`assign` |
| 点操作 | `set`、`get` | `set`、`get` | `set`、`get` |
| 区間集計 | `sum`、`min`、`max` | `sum` | `ones`、`inversions`、`longest` |
| 乗算 | なし | あり | なし |
| 最小・最大 | あり | なし | なし |

`RangeAddSetSum` は加算と代入を混ぜて使えますが、乗算はできません。`RangeAffineSum` は乗算を含む作用を扱えますが、乗算で大小関係が変わるので最小・最大は持ちません。3 種類は互いに組み合わせられません。当てはまらない作用や集計は、`LazySegtree` / `LazySegtreeFor` で自分で定義します。

## 共通の操作

3 種類とも、次の操作を持ちます。$N$ は `size()` です。`prod` と `all_prod` は `const` で、遅延を書き戻しません。`max_right` と `min_left` は探索する経路の遅延を伝播するので `const` ではありません。`get`、`sum`、`min`、`max`、`ones`、`inversions`、`longest` など個別の関数は、内部の値を書き換えませんが、宣言は `const` ではありません。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `size()` / `empty()` | 長さ $N$、$N=0$ かどうか。 | $O(1)$ |
| `prod(l, r)` | $[l,r)$ の集計 `Node` を返す。空区間は何も入っていない `Node{}`。 | $O(\log N)$ |
| `all_prod()` | 全体の集計 `Node`。 | $O(1)$ |
| `max_right(l, f)` | `f(prod(l, r))` が真となる最大の `r`（$l\le r\le N$）。 | $O(\log N)$ |
| `min_left(r, f)` | `f(prod(l, r))` が真となる最小の `l`（$0\le l\le r$）。 | $O(\log N)$ |

`Node` は集計値をまとめた構造体です。`f` は `Node` を受け取る述語で、`f(Node{})` が真で、区間を広げると真から偽へ高々一度だけ変わる（単調な）ものにします。`f(Node{})` は `assert` で検査します。`[k](const auto& x) { return x.len <= k; }`（実行時の変数 `k` を取り込み、$k\ge0$）のような `len` だけを使う述語は、3 種類のどれにも使えます。`x.sum <= K` のように `sum` を使う述語は、`sum` を持つ `RangeAddSetSum` と `RangeAffineSum` で、要素が非負の整数列で `K` も非負なら単調になります（十分条件です）。負数を含むと、単調性は一般には保証されません（`RangeFlip` の `Node` に `sum` はありません）。

構築は $O(N)$ 時間です。長さは $0\le N\le2^{30}$ で、範囲外（負の数を含む）は `std::length_error` を送出します。区間は $0\le l\le r\le N$、点の添字は $0\le i<N$ で、違反は `assert` で検出されます（`NDEBUG` 下では検査されません）。空区間を渡すと、更新は何もせず、集計は単位元（空の `Node`）を返します。

## RangeAddSetSum

```cpp
template <class T = long long, class Sum = /* 下記 */>
class RangeAddSetSum;
```

| 操作 | 内容 |
| --- | --- |
| `RangeAddSetSum(n, value)` | 長さ `n`、すべて `value`（既定は `T{}`）で作る。`n` の既定は $0$。 |
| `RangeAddSetSum(a)` | `std::vector<T>` の `a` で作る。 |
| `add(l, r, x)` | $[l,r)$ の各要素に `x` を加える。 |
| `assign(l, r, x)` | $[l,r)$ の各要素を `x` にする。 |
| `set(i, x)` / `get(i)` | 一点の代入・取得。 |
| `sum(l, r)` | 和（`Sum`）。 |
| `min(l, r)` / `max(l, r)` | 最小・最大（`T`）。 |

`Node` のメンバは `sum`（`Sum`）、`min`、`max`（`T`）、`len`（長さ、`int`）です。空区間では `sum` が $0$、`min` が `std::numeric_limits<T>::max()`、`max` が `std::numeric_limits<T>::lowest()`、`len` が $0$ になります。`min(l, l)` と `max(l, l)` は上の単位元の値を返すだけなので、空でない区間に対して使ってください。

`Sum` の既定は、`T` が 4 バイト以下の整数なら `long long`、それ以外は `T` 自身です。`T = long long` で和が `long long` に収まらないときは、`RangeAddSetSum<long long, __int128>` のように指定します。各要素の値は `T` に、区間和は `Sum` に収まる前提です。遅延として溜めた加算量は内部で 128 ビット整数に持つので、溜めた加算量の合計が `T` を超えても、各要素の最終的な値が `T` に収まっていれば正しく動きます。

## RangeAffineSum

```cpp
template <class T>
class RangeAffineSum;
```

| 操作 | 内容 |
| --- | --- |
| `RangeAffineSum(n, value)` | 長さ `n`、すべて `value`（既定は `T{}`）で作る。 |
| `RangeAffineSum(a)` | `std::vector<T>` の `a` で作る。 |
| `apply(l, r, a, b)` | $[l,r)$ の各要素 $x$ を $ax+b$ にする。 |
| `add(l, r, x)` | 各要素に `x` を足す。`apply(l, r, 1, x)` と同じ。 |
| `assign(l, r, x)` | 各要素を `x` にする。`apply(l, r, 0, x)` と同じ。 |
| `multiply(l, r, x)` | 各要素に `x` を掛ける。`apply(l, r, x, 0)` と同じ。 |
| `set(i, x)` / `get(i)` | 一点の代入・取得。 |
| `sum(l, r)` | 和（`T`）。空区間は `T{}`。 |

`Node` のメンバは `sum`（`T`）と `len`（`int`）です。作用は行った順に適用されます。`T` には、`+`、`*`、`==`、`T(0)`、`T(1)` と、`int` との積（長さ倍）が使える型を指定します。`ModInt998244353` などの modint も使えます。整数型では、作用の適用と合成の積・和を 128 ビット整数で行い、結果を `T` に切り詰めます。区間の和どうしを合わせる `merge` は `T` 同士の加算なので、符号付き整数では区間和や作用の係数などが `T` に収まるようにしてください。素数 mod の計算が目的なら、modint を使ってください。

## RangeFlip

| 操作 | 内容 |
| --- | --- |
| `RangeFlip(n, b)` | 長さ `n`、すべて `b`（$0$ または $1$、既定は $0$）で作る。`n` の既定は $0$。 |
| `RangeFlip(s)` | `'0'` と `'1'` からなる文字列（`std::string_view`、`std::string` など）で作る。 |
| `RangeFlip(a)` | $0$ または $1$ の `std::vector<T>`（`std::vector<bool>` を含む）で作る。 |
| `flip(l, r)` | $[l,r)$ の $0$ と $1$ を入れ替える。 |
| `assign(l, r, b)` | $[l,r)$ をすべて `b` にする。`b` は $0$ か $1$。 |
| `set(i, b)` / `get(i)` | 一点の代入・取得。 |
| `ones(l, r)` | $[l,r)$ にある $1$ の個数。 |
| `inversions(l, r)` | $i<j$ かつ $s_i=1$、$s_j=0$ を満たす組 $(i,j)$ の個数（`long long`）。 |
| `longest(l, r, b)` | $[l,r)$ で `b` が連続する最長の長さ。`b` の既定は $1$。 |

`Node` のメンバは `len`、`ones`、`inversions` と、長さ 2 の配列 `prefix`、`suffix`、`longest` です。配列の添字は値（$0$ か $1$）で、先頭・末尾・内部で、その値が連続する最長の長さを表します。区間を反転すると、転倒数は「$1$ の個数 × $0$ の個数 − 元の転倒数」になります。たとえば `101` の転倒数は $1$ です。`b` に $0$ と $1$ 以外を渡すと、`assert` で検出されます。初期値の検査は、実際に葉を作るときだけです（`n = 0` では葉を作らないので検査しません）。いずれも `NDEBUG` 下では検査されません。

## 計算量とメモリ

構築は $O(N)$、`add`、`assign`、`apply`、`flip` などの区間更新と、`prod`、`sum`、`get` などの集計は $O(\log N)$ です。`all_prod` は $O(1)$、`size` と `empty` も $O(1)$ です。木と遅延の配列は、どちらも $O(N)$ です。

遅延の扱いは操作ごとに違います。

- 区間更新は、区間の両端を通る経路の節点だけを子へ伝播してから作用させ、同じ経路を再計算します。更新後に再計算する子には、作用を合成するだけで積の更新を省きます。
- 点への `set`・`apply` と、`max_right`・`min_left` は、通る経路の節点だけを伝播します。`to_vector` は全体を一度だけ伝播します。
- `prod` と `all_prod` は、汎用版と専用 3 種のどちらでも `const` で、何も書き換えません。未伝播の作用は、下から順に部分積へ重ねて読みます。
- `get` が `const` なのは汎用版（`LazySegtreeFor`）だけです。専用 3 種の `get` は内部の値を書き換えませんが、宣言は `const` ではありません。

区間が全体のときは根だけを使うので、更新も集計も $O(1)$ です。作用が恒等のとき（`add(l, r, 0)` や `apply(l, r, 1, 0)`、`LazySegtreeFor` で `id` を渡して `f == id()` など）は、何もしません。

## Verify

- `RangeFlip`: AtCoder ABC322 F（`tests/verify/segment_variants/abc322_f.test.cpp`）
- `RangeAffineSum<ModInt998244353>`: Library Checker Range Affine Range Sum（`tests/verify/segment_variants/range_affine_range_sum.test.cpp`）
- `LazySegtree<Mint, op, e, Affine, mapping, composition, id>`: Library Checker Range Affine Range Sum。作用 `Affine` は `==` で比較でき、`mapping(f, x, len)` が `f.a * x + f.b * len` を返す（`tests/verify/generic_lazy_segtree/range_affine_range_sum.test.cpp`）
- `LazySegtreeFor<ReplaceDigits>`: AtCoder ACL Beginner Contest E Replace Digits。`S` は値と桁の冪の組で `op` は非可換、`F` は `int`、`id` は省略、`mapping` が `len` を使い、`(n, x)` で葉を作る（`tests/verify/generic_lazy_segtree/abl_e.test.cpp`）
- 回帰テスト: `tests/segment_variants.cpp`。3 種類を独立した素朴な計算と比較する。`RangeAddSetSum` はこの回帰テストのみで、対応するオンラインジャッジ用の Verify はない。`long long` の極端な値や `short`、`unsigned long long` の確認も含む。
- 回帰テスト: `tests/generic_lazy_segtree.cpp`。`LazySegtree` / `LazyAction` / `LazySegtreeFor` を素朴な計算と比較する。空の木と不正な長さ（`std::length_error`）、長さ $2^k-1,2^k,2^k+1$ での全体作用と `max_right` / `min_left`、`const` 参照からの `get` / `prod` / `all_prod`、`set`・点作用・`to_vector`・`clear` を混ぜたランダム列、`S` と `F` が既定構築も比較もできない非可換な文字列、`false` も有効な作用になる `id` なしの `bool` を確認する。
- 回帰テスト: `tests/generic_lazy_tree.cpp`。同じ作用を `LazySegtreeFor` と `HeavyLightLazyFor` に渡し、頂点・辺の両モードで、パスと部分木の積を愚直な計算と照合する。部分木の積は、配列の `LazySegtreeFor` の区間積とも比較する。
