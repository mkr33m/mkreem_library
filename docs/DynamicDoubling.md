---
title: Dynamic Doubling
documentation_of: //Algorithm/DynamicDoubling.hpp
---

## 概要

各頂点が「次の頂点」を 1 つ持つグラフ（次の頂点が $-1$ なら終端）で、辺や頂点の値を**書き換えながら**、$v$ から $k$ 回動いた先と、通った頂点の値のモノイド積を求めます。$k$ に構築時の上限指定は要りません。非負で `uint64_t` に収まる整数（最大 $2^{64}-1$）を渡せます。任意精度の整数や無制限の回数には対応しません。積は非可換でも構いません。

- 行き先の付け替え、移動先、積、「積が条件を満たす最大の回数」の探索: `DynamicDoubling<S, op, e>`
- 値を持たず、移動先・閉路・到達・合流だけが必要: `DynamicDoubling<>`

`DynamicDoubling` は [DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html) の派生クラスです（別名ではありません）。新しいメンバは足さず、操作と計算量は同じで、実装の本体は DynamicFunctionalGraph にあります。到達・合流・閉路の仕組みはそちらのページを、このページでは積と探索を中心に説明します。`to`、`jump`、`prod`、`max_right` などの名前と意味は [Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html) に合わせてあります。

| 状況 | 使うもの |
| --- | --- |
| 辺や値を更新しながら、移動・積・探索・閉路を調べる | `DynamicDoubling`（または同じ機能の `DynamicFunctionalGraph`） |
| 更新しない。終端がある、または $k$ に上限がある | [Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html) |
| 更新しない。終端がなく $k$ が $2^{64}$ 近い、閉路の情報が欲しい | [FunctionalGraphMonoid](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphMonoid.hpp.html)、[FunctionalGraphGroup](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphGroup.hpp.html)、[FunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraph.hpp.html) |

更新がなければ静的版を使ってください。静的版は問い合わせの計算量が最悪時間で決まります。配列の一点更新と区間積だけなら `Segtree` で足ります。

## 使用例

頂点の値を足し算で集計します。実行結果をコメントに示します。

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/DynamicDoubling.hpp"

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }

int main() {
    // 0 -> 1 -> 2 -> 3 -> 1 -> ...（1, 2, 3 が閉路）、4 -> 2、5 -> 終端
    std::vector<int> p{1, 2, 3, 1, 2, -1};
    std::vector<long long> a{1, 10, 100, 1000, 10000, 100000};
    DynamicDoubling<long long, add, zero> g(p, a);

    auto [v, sum] = g.jump(0, 6);
    std::cout << v << ' ' << sum << '\n';                 // 3 1221
    std::cout << g.prod(0, 2, 6) << '\n';                 // 1210（訪問順 [2,6) の頂点 2,3,1,2）
    auto [w, big] = g.jump(0, 1'000'000'000'000);
    std::cout << w << ' ' << big << '\n';                 // 1 369999999999631

    // 合計が 1500 以下のまま進める最大の回数
    auto fits = [](long long s) { return s <= 1500; };
    auto [steps, dest, acc] = g.max_right_jump(0, fits, 1'000'000'000'000);
    std::cout << steps << ' ' << dest << ' ' << acc << '\n';   // 6 3 1221
    std::cout << *g.first_false(0, fits, 1'000'000'000'000) << '\n';   // 7
    // 合計が 1000 以上になる最小の回数
    std::cout << *g.min_steps(0, [](long long s) { return s >= 1000; }, 100) << '\n';   // 4

    g.set_value(2, 5);                  // 頂点 2 の値を 100 から 5 へ
    g.set_next(3, -1);                  // 3 -> 終端。閉路が消える
    auto [end, total] = g.jump(0, 100);
    std::cout << end << ' ' << total << '\n';             // -1 1016（頂点 0,1,2,3 の値の和）
    std::cout << g.cycle_size(0) << ' ' << g.orbit_size(0) << '\n';   // 0 4
    for (int x : g.get_orbit(4)) std::cout << x << ' ';
    std::cout << '\n';                                    // 4 2 3
}
```

非可換な積です。一次関数 $x\mapsto ax+b$ を並べ、先に通る頂点の関数を先に適用します。

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/DynamicDoubling.hpp"

struct Affine { long long a, b; };
Affine compose(Affine l, Affine r) { return {r.a * l.a, r.a * l.b + r.b}; }   // l の後に r
Affine identity() { return {1, 0}; }

int main() {
    auto at = [](Affine h, long long x) { return h.a * x + h.b; };
    // 0 -> 1 -> 2 -> 3 -> 終端。関数は 2x+1, 3x, x+5, 2x
    DynamicDoubling<Affine, compose, identity> db({1, 2, 3, -1}, { {2, 1}, {3, 0}, {1, 5}, {2, 0} });
    std::cout << at(db.prod(0, 3), 1) << '\n';       // 14（頂点 0,1,2 を順に適用: 1 -> 3 -> 9 -> 14）
    db.set_value(1, {1, 1});                         // 頂点 1 を x+1 に変更
    std::cout << at(db.prod(0, 3), 1) << '\n';       // 9
    std::cout << at(db.prod(0, 1, 4), 1) << '\n';    // 14（訪問順 [1,4) の頂点 1,2,3）
    std::cout << at(db.prod(0, 100), 1) << '\n';     // 18（終端の後は単位元。頂点 0..3 の全部）
}
```

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
struct DynamicDoubling;   // DynamicFunctionalGraph<S, op, e> を継承。コンストラクタも引き継ぐ

DynamicDoubling();                                                      // 頂点数 0
explicit DynamicDoubling(const std::vector<int>& P);                    // S = void
DynamicDoubling(const std::vector<int>& P, const std::vector<S>& V);    // S != void
void build(const std::vector<int>& P);
void build(const std::vector<int>& P, const std::vector<S>& V);
```

- $P_i$ は $-1$（終端）または $0\le P_i<N$ です。外れると `std::invalid_argument` で、`V.size() != N` も同じです。自己ループや閉路は自由に作れます。空グラフも可。
- `op` は結合的で、`e()` が単位元です。交換法則は不要です。`S` はコピーと代入ができれば十分で、既定構築できなくても構いません。`op` と `e` は関数を非型テンプレート引数で渡します（C++20 なら capture のない constexpr ラムダも可）。
- `DynamicDoubling db(P);` は `DynamicDoubling<>` と推論されます。値付きは `DynamicDoubling<S, op, e>` と書いてください。`S = void` で値を渡す、値付きで値を省くのはコンパイルエラーです。
- 初期化と `build` は $O(N)$ 時間・空間です。`build` は内容をすべて作り直します。

## 操作

$N$ は頂点数です。頂点番号の範囲は「引数と例外」を見てください。

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `next_vertex(v)` | 1 回移動した先 | $O(1)$ |
| `set_next(v,u)` | $v$ の行き先を $u$（$-1$ なら終端）に変える | 償却 $O(\log(N+1))$ |
| `set_value(v,x)` | $v$ の値を $x$ に変える（値付きのみ） | 償却 $O(\log(N+1))$ |
| `to(v,k)` | $k$ 回移動した先 | 償却 $O(\log(N+1))$ |
| `jump(v,k)` | 値なしは `to` と同じ。値付きは `pair(移動先, 積)` | 値付きは償却 $O(\log(N+1))$ ＋ 周回分（下記） |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 | 同上 |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 | `to(v,l)` ＋ `prod(·,r-l)` の時間 |
| `max_right(v,pred,limit)` | `pred(prod(v,k))` が真である最大の $k\le$ limit | 償却 $O(\log(N+1))$ ＋ 周回分（$k$ は limit） |
| `max_right_jump(v,pred,limit)` | `tuple(k, 移動先, 積)` | 同上 |
| `first_false(v,pred,limit)` | 初めて偽になる $k$。なければ `nullopt` | 同上 |
| `min_steps(v,pred,limit)` | `pred` が初めて真になる $k$。なければ `nullopt` | 同上 |
| `get_path(v,k)` | 始点と終点を含む頂点列。終端は含めない | 出力長に比例 |

「周回分」は、閉路に入った後の周回を冪で処理する $O(\log(1+k/c))$ 回の `op` です（$c$ は閉路の長さ）。値付きの木の操作にかかる償却 $O(\log(N+1))$ 回の `op` とは別に加わります。終端に着く木では周回分は要りません。

閉路や到達などのグラフの問い合わせです。値の有無によらず使えます。いずれも引数は実頂点（$-1$ は不可）です。仕組みは [DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html) のページにあります。

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `same_component(u,v)` | 同じ連結成分か。$-1$ に着くだけの別々の木は別成分 | 償却 $O(\log(N+1))$ |
| `dist(u,v)` | $u$ から動いて初めて $v$ に着く回数。着かなければ $-1$ | 同上 |
| `reachable(u,v)` | `dist(u,v) != -1` | 同上 |
| `cycle_size(v)` | $v$ から着く閉路の長さ。着かなければ 0 | 同上 |
| `cycle_entry(v)` | 閉路への入口の頂点。着かなければ $-1$ | 同上 |
| `is_on_cycle(v)` | $v$ が閉路上か | 同上 |
| `dist_to_cycle(v)` | 入口までの回数。閉路に着かなければ $-1$ | 同上 |
| `orbit_size(v)` | $v$ から動いて通る、異なる頂点の数 | 同上 |
| `first_meeting(u,v)` | $u$ と $v$ から同時に 1 回ずつ動き、初めて同じ頂点に着く回数（出発点が同じなら 0）。着かなければ $-1$ | 同上 |
| `get_orbit(v)` | $v$ から通る異なる頂点を、通る順に並べた列 | 償却 $O(\log(N+1))$ ＋ 出力長 |

### 引数と例外

- 更新の `v`（`set_next`, `set_value`）と、グラフの問い合わせの頂点は実頂点 $0\le v<N$ です。`set_next` の行き先 $u$ と、移動・積・探索・`get_path`・`next_vertex` の始点は $-1$ も使えます。範囲外は `std::out_of_range` で、そのとき内容は変わりません。
- 回数は `uint64_t` に収まる非負の整数を渡します。符号付きで負の値は `std::invalid_argument` です。
- `prod(v,l,r)` は $l>r$ で `std::invalid_argument` です。`pred(e())` が偽の `max_right` 系も `std::invalid_argument` です（`min_steps` を除く）。
- `get_path(v,k)` は時刻 $0$ から $k$ までの頂点を並べます。長さは最大 $k+1$ で、閉路の上で大きな $k$ を渡すと出力が巨大になります。閉路を 1 周だけ知りたいときは `get_orbit` を使います。

### 積と終端

- 積は訪問順に `op(左, 右)` で結合します。0 個の積は `e()` です。`prod(v,l,r)` は時刻 $l,\dots,r-1$ の頂点の積です。
- $-1$ に着いたら動きません。移動先は $-1$ のままで、積は存在した頂点だけです（終端以降は単位元を掛けたのと同じ）。$v=-1$ から始めると、$k$ によらず移動先は $-1$、積は `e()` です。
- 列挙の `get_path`、`get_orbit` に $-1$ は含まれません。`first_meeting` は実頂点で合流しなければ $-1$ を返します。同じ $-1$ に着くだけの 2 頂点は合流したとはみなしません。

### 探索

$f(k)=\mathrm{pred}(\mathrm{prod}(v,k))$ とします。

- `max_right` は $f(k)$ が真の最大の $k\le\mathrm{limit}$ です。`max_right_jump` は同じ $k$ に、$k$ 回移動した先と $\mathrm{prod}(v,k)$ を添えて返します。
- `first_false` は `max_right` $+1$ で、`limit` まで真のままなら `std::nullopt` です。$2^{64}-1$ 回目が答えの場合と区別できます。
- `min_steps` は偽から真へ変わる述語用で、$f(k)$ が真になる最小の $k$ です。`pred(e())` が真なら 0 です。`limit` までに真にならなければ `std::nullopt` です。
- `max_right` 系の述語は、`pred(e())` が真で、$k$ を増やすと真から偽へ高々 1 回だけ変わるものにします。`min_steps` の述語は偽から真へ高々 1 回だけ変わるもの（最初から真なら 0 回）です。単調でないと、どの位置が返るかは保証しません。述語は副作用のない関数にしてください。
- `limit` は $0$ から $2^{64}-1$ まで使えます。述語に渡す積は、どれも `limit` 個以下の頂点の積です。答えの上限が分かっていれば `limit` を絞ると、積が大きくなりすぎるのを防げます。
- 途中で $-1$ に着くと、それ以降は積が変わりません。そのまま真なら `max_right` は `limit`、移動先は $-1$ を返します。

## 仕組み

閉路ごとに 1 本の辺を外して根付きの森にし、それを根付きの Link-Cut Tree（スプレー木）で持ちます。経路はすべて根向きなので、根を入れ替える操作は要りません。外した辺は各頂点の `next` として別に覚えます。木の節点は、自分の部分の経路の積を訪問順に保持します。

`set_next(v,u)` は $v$ の辺を切り、閉路が壊れて外してあった辺が必要になればそれを張り、$v\to u$ が新しい閉路を作らなければ張ります。閉路を作る辺は外したままです。頂点番号が範囲内なら、どの更新も正しいグラフになり、失敗しません。

`jump(v,k)` は、$v$ から根までの頂点数を $n$ として次のように分けます。

1. $k<n$: 根までの経路の $k$ 番目を選びます。積は経路の先頭 $k$ 個です。
2. $k\ge n$ で、根の外した辺の先が $-1$: 終端です。経路全体の積を返し、移動先は $-1$ です。
3. それ以外: 経路全体を使い切り、外した辺で閉路の始点 $b$ に移ります。$b$ から根までの経路がちょうど閉路 1 周なので、その積 $P$ はそのまま得られます。閉路の長さを $c$ とすると、残りの $t=k-n$ 回は $\lfloor t/c\rfloor$ 周と余りです。周回は $P$ の二分累乗、余りは $b$ から始まる先頭 $t \bmod c$ 個の積です。

周回の積は同じ $P$ の冪なので、非可換でも順序は保たれます。周回部分の `op` は $O(\log(1+k/c))$ 回で、値付きの木の操作にかかる償却 $O(\log(N+1))$ 回とは別です。`to` は積を使わず、残りの $t=k-n$ を $c$ で割った余り $t \bmod c$ だけ進みます（値付きでは木の組み替えで `op` が呼ばれます）。

探索は積を 1 頂点ずつ増やすのではなく、部分木の積と周回の冪をまとめて試して、述語が最初に偽になる位置を探します。(1) 根までの経路は、木を上から降りて探します。(2) 閉路の周回は、$P$ の $2^i$ 乗を上位のビットから順に試す二分探索です。(3) 最後の周の端数は、(1) と同じく木を降ります。述語と `op` の呼び出し回数も、上の計算量に収まります。

## 計算量と注意

- 初期化と `build` は、時間・空間とも $O(N)$ です。1 頂点あたり整数 6 個を持ち、値付きではさらに $S$ 2 個（値と経路の積）を持ちます。`op` の呼び出しは $O(N)$ 回です。
- 「償却」は、操作を続けた全体で平均した上限です。1 回の最悪時間ではありません。
- **`const` の問い合わせでも内部の木を組み替えます。** 表している辺や値は変わりませんが、同じオブジェクトを複数スレッドから同時に呼ぶとデータ競合になります。外部で排他制御してください。
- **演算と述語から、同じオブジェクトを呼ばないでください。** 木を組み替える呼び出しは `std::logic_error` で検出しますが、すべては検出できません。検出された後も、オブジェクトはそのまま使えます。
- `op`、コピー、代入は定数時間で、例外を投げないものにしてください。値付きでは、`to` やグラフの問い合わせ、`set_next` でも木の組み替えで `op` が呼ばれます。途中で例外が出ると内部の木が壊れます。
- 非可換な `op` は順序が重要です。`e()` は左右どちらから掛けても変わらない単位元にします。
- **値の型のオーバーフローに注意してください。** `jump(v,k)` の積は $k$ 頂点分、巨大な $k$ では巨大な値になります。`long long` の和は、値次第で符号付きオーバーフロー（未定義動作）が起こります（必ず起こるわけではありません）。内部でも、経路や閉路 1 周の最大 $N$ 頂点分の積を持つため、値の型は $N$ 頂点分の積を表せる必要があります。`unsigned` 型の加算は $2^w$ を法とする剰余です。剰余でよい問題か、mod 付きの型にだけ使ってください。
- `Doubling` にある `to_all`、`jump_all`、`prod_all`、`reserve`、`levels`、`max_k`、公開メンバ `next` と `db` はありません。構築時に上限を指定する必要はなく、回数は最大 $2^{64}-1$ です。
- `FunctionalGraphMonoid` と `FunctionalGraphGroup` は、負の回数を黙って大きな値に変換しますが、こちらは `std::invalid_argument` にします。

## 検証

`tests/dynamic_doubling.cpp` は、$N\le4$ のすべての部分関数と 1 辺の付け替えを素朴な歩行と比較します。非可換な型、述語探索、$-1$ 終端、$2^{64}-1$ 回なども含みます。Library Checker の Point Set Range Composite（`tests/verify/doubling/point_set_range_composite.test.cpp`）は、鎖 $0\to1\to\dots\to N-1\to-1$ に `set_value` と `prod(x, y-x)` を使います。グラフ側の検証は DynamicFunctionalGraph のページにあります。
