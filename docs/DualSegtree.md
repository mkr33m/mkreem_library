---
title: DualSegtree
documentation_of: //DataStructure/DualSegtree.hpp
---

配列の区間に作用を重ね、一点の現在値を取り出す、区間更新・一点取得のセグメント木です。[Segtree](Segtree.hpp.html)（一点更新・区間積）と更新・取得の役割が逆なので、双対と呼びます。`apply(l, r, f)` で半開区間 $[l,r)$ に作用させ、`get(i)` で現在値を調べます。作用は呼んだ順に反映されるので、アフィン変換のように順序で結果が変わる作用も扱えます。作用が可換だと分かっているときは、最後のテンプレート引数に `true` を渡すと、押し下げ（遅延伝播）を省けます。C++17 以降で使えます。

型は 2 つあります。

- `DualSegtree<S, op, e>`: 作用が値と同じ型 `S` で、二項演算 `op` で書ける場合です。加算、最小値・最大値の更新、排他的論理和、文字列連結などが当てはまります。
- `DualSegtreeAction<S, F, mapping, composition, id>`: 値の型 `S` と作用の型 `F` が別の場合です。アフィン変換 $x\leftarrow ax+b$ などが当てはまります。`DualSegtree` は、これの `F = S` の場合です。

## 選び分け

| やりたいこと | 使うもの |
| --- | --- |
| 区間への作用（加算・最小値の更新・排他的論理和など）と、一点の値の取得 | `DualSegtree<S, op, e>` |
| 作用が値とは別の型、または関数で与えるもの（アフィン変換、代入を含む作用） | `DualSegtreeAction` |
| 区間への作用と、区間の和・最小値などの集計 | [LazySegtree](LazySegtree.hpp.html)（用意された 3 つの型は、加算・代入、アフィン、反転）、または ACL の `atcoder::lazy_segtree` |
| 区間加算と、区間和 | [FenwickTree](FenwickTree.hpp.html) の `RangeAddFenwick` |
| 一点更新と、区間の積 | [Segtree](Segtree.hpp.html) |
| 座標が大きく疎な、一点更新と区間の積 | [CompressedSegtree](CompressedSegtree.hpp.html) |
| 二次元の長方形への作用と、マス 1 つの値の取得 | [DualSegtree2D](DualSegtree2D.hpp.html) |

座標が大きくても、作用させる区間を先に読めるなら、端点を座標圧縮（[Compression](../Algorithm/Compression.hpp.html)）した添字で使えます。この型に圧縮の機能はありません。

## 使用例

区間加算には `DualSegtree`、非可換なアフィン変換には `DualSegtreeAction` を使います。区間は $0$ 始まりの半開区間 $[l,r)$ です。引数が 2 つの `apply(i, f)` は、要素 $i$ だけへの作用です。

```cpp
#include <iostream>
#include <vector>

#include "DataStructure/DualSegtree.hpp"

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }

struct Affine { long long a, b; };  // x <- a x + b
long long mapping(Affine f, long long x) { return f.a * x + f.b; }
Affine composition(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }  // f(g(x))
Affine id() { return {1, 0}; }

void print(const std::vector<long long>& v) {
    for (long long x : v) std::cout << x << ' ';
    std::cout << '\n';
}

int main() {
    // 区間加算。加算は可換なので、最後のテンプレート引数を true にする
    DualSegtree<long long, add, zero, true> sum(5);  // 0 0 0 0 0
    sum.apply(1, 4, 10);  // [1,4) に +10:       0 10 10 10 0
    sum.apply_all(1);     // 全体に +1:          1 11 11 11 1
    sum.apply(2, 3);      // 要素 2 だけに +3:   1 11 14 11 1
    sum.set(0, 100);      // 要素 0 を置き換える: 100 11 14 11 1
    std::cout << sum.get(2) << ' ' << sum[3] << '\n';  // 14 11
    print(sum.materialize());                          // 100 11 14 11 1

    // 非可換なアフィン変換。最後のテンプレート引数は既定の false
    using Seg = DualSegtreeAction<long long, Affine, mapping, composition, id>;
    Seg seg(std::vector<long long>{1, 2, 3, 4});  // 1 2 3 4
    seg.apply(0, 3, {2, 0});  // [0,3) に x <- 2x:      2 4 6 4
    seg.apply(1, 4, {1, 5});  // [1,4) に x <- x + 5:   2 9 11 9
    seg.apply_all({3, 1});    // 全体に x <- 3x + 1:    7 28 34 28
    std::cout << seg.get(0) << ' ' << seg.get(2) << '\n';  // 7 34
    print(seg.materialize());                              // 7 28 34 28
}
```

アフィンの例で要素 1 は、$\times2$、$+5$、$\times3+1$ の順に作用して $28$ になります。作用の順序が変わると結果も変わります（$+5$ を先にすると $43$）。この順序をそのまま保つのが既定の動作です。`{0, c}` は $x\leftarrow c$ なので、代入も表せます。例は mod を取らないので、値が大きくなる問題では `S` と `Affine` の成分に modint などを使います（Verify では `atcoder::modint998244353` を使っています）。

`DualSegtree` でよく使う作用は次のとおりです。`std::min` などは直接渡せないので、関数を定義して渡します。

| 作用 | `S` | `op(a, b)` | `e()` | `Commutative` |
| --- | --- | --- | --- | --- |
| 区間加算 | `long long` など | `a + b` | `0` | `true` |
| 最小値の更新 | `int` など | `std::min(a, b)` | `INT_MAX` | `true` |
| 最大値の更新 | `int` など | `std::max(a, b)` | `INT_MIN` | `true` |
| 排他的論理和 | `unsigned` など | `a ^ b` | `0` | `true` |
| 末尾への文字列連結 | `std::string` | `a + b` | 空文字列 | `false`（既定） |

## 作用の定義

`DualSegtree` は `op` で、`DualSegtreeAction` は `mapping`・`composition`・`id` で作用を定義します。どれも副作用のない関数で、関数ポインタとして渡します（C++17 ではラムダを直接渡せません）。対応は次のとおりです。

| | `DualSegtree<S, op, e>` | `DualSegtreeAction<S, F, mapping, composition, id>` |
| --- | --- | --- |
| 作用の型 | `S` | `F` |
| 値 `x` に作用 `f` を行った結果 | `op(x, f)` | `mapping(f, x)` |
| 古い作用 `g` のあとに新しい作用 `f` を行う合成 | `op(g, f)` | `composition(f, g)` |
| 何もしない作用 | `e()` | `id()` |

`DualSegtree` は「古い値、追加値」の順、`composition` は「新しい作用、古い作用」の順で、引数の並びが逆です。`composition(f, g)` は $f\circ g$（先に `g`、あとに `f`）で、ACL の `atcoder::lazy_segtree` の `composition` と同じ向きです。

- `DualSegtree` では、`op` が結合的で、`e()` が単位元（$\mathrm{op}(e,x)=\mathrm{op}(x,e)=x$）である必要があります。可換でなくてもかまいません。
- `DualSegtreeAction` では、$\mathrm{mapping}(\mathrm{id}(),x)=x$ と $\mathrm{mapping}(\mathrm{composition}(f,g),x)=\mathrm{mapping}(f,\mathrm{mapping}(g,x))$ が成り立ち、`composition` が結合的で `id()` が単位元である必要があります。
- 最後のテンプレート引数 `Commutative` は既定が `false` で、更新の順序を保ちます。`true` にしてよいのは、作用の順序が結果に影響しないときだけです。`DualSegtree` なら `op` が可換、`DualSegtreeAction` なら任意の作用 $f,g$ で $f\circ g=g\circ f$ が成り立つときです。非可換なのに `true` にすると、結果が正しくなりません。

## API 早見表

$n$ は長さ、$a_i$ は要素 $i$ の現在値です。作用 `f` を要素に行うとは、`DualSegtree` では $a_i\leftarrow\mathrm{op}(a_i,f)$、`DualSegtreeAction` では $a_i\leftarrow\mathrm{mapping}(f,a_i)$ とすることです。`DualSegtree` では `f` の型が `S` です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `DualSegtreeAction()`、`DualSegtree()` | 長さ $0$ の空の列 | $O(1)$ |
| `DualSegtreeAction(n)` | 長さ $n$、全要素が `S{}` | $O(1+n)$ |
| `DualSegtree(n)` | 長さ $n$、全要素が `e()` | $O(1+n)$ |
| `(n, value)` | 長さ $n$、全要素が `value`（どちらの型も同じ） | $O(1+n)$ |
| `(values)` | `std::vector<S>` の `values` を初期値にする | $O(1+n)$ |
| `size()`、`empty()` | 長さ、長さが $0$ か | $O(1)$ |
| `apply_all(f)` | 全要素に `f` を行う | $O(1)$ |
| `apply(i, f)` | 要素 $i$ だけに `f` を行う | `Commutative = true` のときだけ $O(1)$。既定の `false` では、作用が可換でも $O(\log(n+2))$ |
| `apply(l, r, f)` | 半開区間 $[l,r)$ の全要素に `f` を行う | $O(\log(n+2))$ |
| `get(i)`、`operator[](i)`、`operator()(i)` | $a_i$ を返す。木は変わらない | $O(\log(n+2))$ |
| `set(i, x)` | $a_i\leftarrow x$。ほかの要素は変わらない | $O(\log(n+2))$ |
| `materialize()` | 全要素を `std::vector<S>` で返す。木は変わらない | $O(1+n)$ |
| `clear()` | 全要素を `S{}`（`DualSegtree` は `e()`）に戻す。長さは変わらない | $O(1+n)$ |
| `clear(value)` | 全要素を `value` に戻す。長さは変わらない | $O(1+n)$ |

## 初期値と `clear()`

構築時の初期値は、呼び出しごとに次のとおりです。

| 構築 | 初期値 |
| --- | --- |
| `DualSegtreeAction(n)` | すべて `S{}`（数値型なら $0$、`std::string` なら空文字列） |
| `DualSegtree(n)` | すべて `e()` |
| `(n, value)` | すべて `value` |
| `(values)` | `values` の各要素 |

`(n)` だけは、`DualSegtree` と `DualSegtreeAction` で初期値が異なります。最小値の更新のように `e()` が $0$ でない作用では、`DualSegtree(n)` の初期値は `INT_MAX` のような `e()` になります。`DualSegtreeAction` で初期値を `S{}` 以外にしたいときや、`S` に既定コンストラクタがないときは、`(n, value)` か `(values)` で与えます。

`clear()` は、構築時に与えた初期値には戻しません。`DualSegtreeAction` は `S{}`、`DualSegtree` は `e()` にそろえ、それまでの作用の記録も消します。別の値にそろえたいときは `clear(value)` を使います。`(values)` で与えた配列に戻したいなら、木を作り直します。

## 制約・計算量

- 添字は $0\le i<n$、区間は $0\le l\le r\le n$ です。空区間（`l == r`）は何もしませんが、この範囲には収める必要があります。違反は `assert` で検出しますが、`NDEBUG` を定義すると検査されず、動作は保証されません。
- 長さ $n$ は `int` の非負値です。負の値や、`std::vector` の長さが `INT_MAX` を超える場合は `std::length_error` です。
- メモリは、一般の作用では `S` が $n$ 個と `F` が $n$ 個です。`Commutative = false` のときは、さらに節点ごとの 1 バイトの印が $n$ 個あります。
- `Commutative = true` で `S = F`、かつ `mapping` と `composition` が同じ関数のとき（`DualSegtree` の `Commutative = true` を含む）は、`S` が $2n$ 個の 1 本の配列だけを持ちます。`F` の配列も印もありません。
- `op`、`e`、`mapping`、`composition`、`id` の呼び出しは 1 回 $O(1)$ として数えています。
- `apply_all` は根に作用を重ねるだけで $O(1)$ です。`apply(0, n, f)` も $O(1)$ です。
- `apply(l, r, f)` は、区間を $O(\log n)$ 個の節点に分けて、それぞれに作用を重ねます。`Commutative = false`（既定）のときは、作用が実際に可換でも、その前に端点の祖先の作用を押し下げるので、`composition` や `mapping` をさらに $O(\log n)$ 回呼びます。`true` のときは押し下げません。
- `apply(i, f)` は、`Commutative = true` のときだけ要素に直接作用させるので $O(1)$ です。`false`（既定）のときは、作用が可換でも先に祖先の作用を押し下げるので $O(\log(n+2))$ です。
- `get` は、葉から根までの祖先の作用を順に `mapping` するので $O(\log n)$ です。`set` は、根から葉までの経路上の作用を取り除いてから葉を置き換えるので、可換でも $O(\log n)$ です。
- `materialize()` は $O(n)$ です。一般の作用では、結果の `std::vector<S>` のほかに、再帰の深さ $O(\log n)$ 個の `F` を使います。上の単一配列になる場合は、反復処理で結果の配列を作業領域に再利用するので、結果を除いた追加の領域は $O(1)$ です。全要素を `get` で順に調べると $O(n\log(n+2))$ なので、全要素が必要なら `materialize()` を使います。

## 注意点

- `DualSegtree` の `apply(l, r, v)` は、区間の各要素を $\mathrm{op}(\text{現在値},v)$ にします。`v` が右側なので、`op` が非可換なら順序が結果に響きます。`std::string` の連結なら、`v` は現在値の末尾に付きます。作用は呼んだ順に反映されます。
- `set(i, x)` は現在値を `x` で上書きするだけで、ほかの要素は変わりません。それまでの作用は `x` に行われず、以後の作用だけが `x` に行われます。`apply` で値を大きくできない最小値の更新でも、`set` なら元の値によらず `x` にできます。
- 引数が 2 つの `apply(i, f)` は 1 要素への作用、3 つの `apply(l, r, f)` は区間への作用です。区間の右端 `r` は含みません。
- 空の木（`DualSegtree()`、`DualSegtree(0)`、空の `std::vector`）では、`size()`、`empty()`、`apply_all`、`apply(0, 0, f)`、`clear()`、`materialize()`（空の `std::vector`）を呼べます。要素がないので、`get`、`set`、`apply(i, f)` を呼べる添字はありません。
- `materialize()` が返す配列は、呼んだ時点の写しです。以後の更新は反映されず、呼ぶたびに全要素を計算します。更新と交互に全要素が必要になる使い方には向きません。
- オーバーフローは呼び出し側の責任です。値の大きさと作用の回数に合わせて `S` を選びます。
- `detail/SegtreeNodes.hpp` は、区間を木の節点に分ける処理を `DualSegtree2D` と共有する内部専用のヘッダーです。直接 include せず、`DualSegtree.hpp` だけを include します。

## 仕組み

葉を $[n,2n)$ に並べた木で、要素 $i$ は節点 $n+i$、節点 $p$ の子は $2p$ と $2p+1$、根は節点 $1$ です。$n$ は $2$ の冪でなくてもかまいません。葉は値を持ち、内部の節点は「この下の全要素に行う作用のうち、まだ葉に反映していないもの」を 1 つ持ちます。

- `apply(l, r, f)` は、$[l,r)$ を $O(\log n)$ 個の節点に分け、各節点の作用に `f` を新しい側として合成します。葉なら値に直接作用させます。
- `get(i)` は、葉の値に、葉から根へ向かって祖先の作用を順に行います。`Commutative = false`（既定）では、葉に近い祖先ほど古い作用なので、更新した順に反映されます。`true` では順序を保たず、祖先の作用をすべて行うだけです。
- `Commutative = false`（既定）のときは、作用が可換でも順序を保ちます。節点に新しい作用を置く前に、祖先に溜まった古い作用を子へ押し下げます。押し下げは、節点の作用を 2 つの子に合成し、自分を `id()` に戻す操作で、どの要素の値も変わりません。これで、祖先ほど新しいという並びが保たれます。作用が溜まっていない節点は、印を見て飛ばします。`apply(i, f)` も先に押し下げるので $O(\log(n+2))$ です。
- `Commutative = true` のときだけ、作用の順序が結果に影響しないとみなして `apply` では押し下げません。`apply(i, f)` は葉に直接作用させて $O(1)$ で、`get` は祖先の作用をすべて行います。印も持ちません。
- `set(i, x)` は、根から葉までの作用を押し下げてから、葉の値を `x` にします。押し下げたあとは祖先に溜まった作用がないので、`x` は以前の作用の影響を受けません。可換でもこの押し下げは行います。`x` で上書きされる葉には作用を行わず、兄弟の側にだけ反映します。
- `materialize()` は、根から深さ優先でたどり、祖先の作用を新しい側から合成して、各葉の値に行います。木は書き換えません。

### 可換で `S = F` のとき

`Commutative = true`、`S = F`、`mapping` と `composition` が同じ関数（`DualSegtree` の `Commutative = true` もこれです）の場合は、葉と内部節点を区別せず、長さ $2n$ の 1 本の配列 `tree_` に持ちます。節点 $p\ (<n)$ は「下の全要素に行う作用」、節点 $n+i$ は要素 $i$ の値で、どちらも同じ演算で更新します。`apply` は一般の場合と同様に節点へ重ねるだけです。

- `get(i)` は、葉の値に祖先の作用を順に行います。
- `set(i, x)` は、根から葉までの経路上の作用を手元で順に合成しながら、経路外の兄弟の節点へだけ重ね、経路上の節点は単位元に戻します。最後に葉を `x` にします。`x` で上書きされる葉へは作用を行いません。
- `materialize()` は、結果の配列を作業領域として使います。まず内部節点について根からの累積作用を求めて結果の配列に置き、続いて左の葉から順に、親の累積作用を葉の値に行って上書きします。葉 $i$ の親は節点 $\lfloor(n+i)/2\rfloor\ge i$ なので、まだ使う累積作用を壊しません。再帰を使わず、結果の配列のほかに必要な領域は $O(1)$ です。

それ以外（非可換な場合や、`S` と `F` が別の型の場合など）は、上の一般の仕組みで、`materialize()` は再帰で $O(\log n)$ のスタックを使います。

## テスト

- `tests/segtree_1d.cpp`: `std::string` の連結で、$n=1,\ldots,12$ のすべての区間について、`apply_all`・`apply`・`set`・`clear` の順序を愚直な配列と比べます（空の木も確認します）。符号なし 64 ビット整数のアフィン変換（乗数 $0$ の代入を含む）と、可換な加算を、長さ $0$ から $257$ までで、区間作用・一点作用・`set`・`clear(value)`・`materialize()` を愚直な配列と比べます。負の長さの `std::length_error` も確認します。可換な作用では、単一配列になる最小値の更新・ビット反転（`DualSegtree`、`DualSegtreeAction` の `S = F` で `mapping` と `composition` が同じ関数の場合）と、`S` と `F` が別の型で一般の仕組みになる平行移動を、区間作用・`set`・`clear`・`materialize()` で愚直な配列と比べます。`set` は、上書きする葉の兄弟が内部節点になる奇数長も含めて確認します。さらに、葉の深さが変わる境界をまたぐ長さ（$100003$、$131071$、$131073$）で区間を重ねます。
- Verify: Library Checker の Range Affine Point Get（`tests/verify/segtree_1d/range_affine_point_get.test.cpp`）。値の型 `S` を `atcoder::modint998244353`、作用をアフィン変換にした `DualSegtreeAction` で、区間へのアフィン変換と一点の取得を行います。
- Verify: AtCoder ABC 340 E「Mancala 2」（`tests/verify/segtree_1d/abc340_e.test.cpp`）。`DualSegtree<long long, add, zero, true>` で、`get` で取り出した個数を `set` で $0$ にし、`apply_all` と最大 2 つの区間への `apply` で円環状に配り、最後に `materialize()` で全要素を出力します。
