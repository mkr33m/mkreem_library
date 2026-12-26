---
title: CompressedSegtree
documentation_of: //DataStructure/CompressedSegtree.hpp
---

座標が大きい（疎な）一次元で、一点更新と半開区間の積取得を行うセグメント木です。更新する座標は構築時に登録します。座標圧縮は内部で行うので、問題の座標をそのまま渡せます。登録した座標への `set`（代入）と `add`（`op` による合成）、区間 $[l,r)$ にある登録点の積 `prod` は、どれも最悪 $O(\log(N+1))$ 時間です。$N$ は登録した異なる座標の個数です。`op` は非可換でもかまいません。積は常に座標の昇順です。

座標で操作する API と、圧縮後の番号（ID）で操作する `*_by_id` があります。ID は登録した座標を昇順に並べた $0$ 始まりの番号で、`get_by_id` は $O(1)$ です。境界探索 `max_right` / `min_left` もあります。C++17 以降で使えます。

## 選び分け

| 状況 | 使うもの |
| --- | --- |
| 添字が $0$ から $n-1$ の配列 | [Segtree](Segtree.hpp.html) |
| 座標が大きく疎で、更新される座標を先に列挙できる（クエリを先読みできる） | `CompressedSegtree`（このページ） |
| 座標が大きく、更新される座標を先読みできない | [DynamicSegtree](DynamicSegtree.hpp.html) |
| 区間への作用と、一点の値の取得 | [DualSegtree](DualSegtree.hpp.html) |
| 二次元の疎な平面（`op` は可換） | [CompressedSegtree2D](CompressedSegtree2D.hpp.html) |

## 使用例

座標は `long long`、値は `long long` の和を使う例です。コメントは各呼び出しの戻り値です。

```cpp
#include <optional>
#include <utility>
#include <vector>

#include "DataStructure/CompressedSegtree.hpp"

long long sum(long long a, long long b) { return a + b; }
long long zero() { return 0; }
bool le5(long long s) { return s <= 5; }

int main() {
    using Tree = CompressedSegtree<long long, sum, zero>;  // 値は long long、座標は既定の long long

    // 更新し得る座標を初期値つきで登録する。100 は 2 回現れ、初期値 4 と 3 が入力順に合成されて 7
    Tree seg(std::vector<std::pair<long long, long long>>{ {100, 4}, {-5, 2}, {100, 3}, {20, 1} });
    seg.size();            // 3。登録した座標は -5, 20, 100（ID は 0, 1, 2）
    seg.all_prod();        // 10 = 2 + 1 + 7
    seg.prod(-5, 100);     // 3。半開区間なので 100 は含まれない
    seg.prod(0, 1000);     // 8。端点は未登録の座標でもよい
    seg.prod(21, 100);     // 0。登録点がなければ e()

    // 座標と ID の変換
    seg.id(20);            // 1
    seg.id(50);            // -1（contains(50) は false）
    seg.point(2);          // 100
    seg.lower_bound(50);   // 2。50 以上で最小の座標の ID
    seg.upper_bound(20);   // 2。20 より大きい最小の座標の ID
    seg.lower_bound(1000); // 3 (= size())
    seg.get(100);          // 7
    seg.get(50);           // 0。未登録の座標の取得は e()（更新はできない）

    // 登録済みの座標の更新。座標でも ID でも指定できる。値は -5, 20, 100 の順に 2, 6, 1
    seg.add(20, 5);        // 20 の値が op(1, 5) = 6
    seg.set_by_id(2, 1);   // ID 2（座標 100）の値が 1 に置き換わる
    seg.get_by_id(1);      // 6
    seg.prod_by_id(1, 3);  // 7 = 6 + 1。ID の半開区間 [1, 3)

    // 境界探索。f(s) は s <= 5 で、積が初めて 5 を超える位置を探す
    seg.max_right(-5, le5);           // 20。座標 -5 から加えていくと、20 を加えたとき 2 + 6 = 8 で偽
    seg.max_right_by_id(0, le5);      // 1。ID の版は f を満たす最大の r（[0, 1) までが真）
    seg.max_right<le5>(21);           // std::nullopt。21 以上の登録点は 100 だけで、積 1 は偽にならない
    seg.min_left(101, le5);           // 20。座標 100 から左へ加えると、20 を加えたとき 6 + 1 = 7 で偽
    seg.min_left_by_id(3, le5);       // 2。ID の版は f を満たす最小の l（[2, 3) からが真）
    seg.min_left(20, le5);            // std::nullopt。20 未満の登録点は -5 だけで、積 2 は偽にならない

    seg.clear();           // 全点の値を e() に戻す。登録した座標は残る
    seg.size();            // 3
    seg.all_prod();        // 0

    // 座標だけを登録する（値はすべて e()）。同じ座標は 1 つにまとめられる
    Tree blank(std::vector<long long>{ 5, 1, 5 });
    blank.size();          // 2
    blank.add(5, 3);
    blank.prod(0, 10);     // 3
}
```

## API 早見表

`CompressedSegtree<S, op, e, Coord>` の `S` は値の型、`op` は結合的な二項演算（モノイド。可換でなくてもよい）、`e` は単位元を返す関数で、[Segtree](Segtree.hpp.html) と同じ形で渡します。`Coord` は座標の型で、既定は `long long` です。整数型のほか、`<` で全順序が付く型なら使えます（`==` は不要）。

表の `x`、`l`、`r` は `Coord`、`v` は `S`、`i`、`il`、`ir` は ID（`int`）です。時間の $M$ は構築に渡す座標の個数（重複を含む）、$N$ は登録した異なる座標の個数です。`op`・`e`・`f` の呼び出しは $O(1)$ とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `CompressedSegtree()` | 座標を持たない空の木を作る。 | $O(1)$ |
| `CompressedSegtree(coords)` | `std::vector<Coord>` の座標を登録する。値はすべて `e()`。重複した座標は 1 つにまとめる。 | `bool` 以外で幅が `unsigned long long` 以下の整数、かつ $M\ge512$ なら $O(M)$、そうでなければ $O(M\log(M+1))$ |
| `CompressedSegtree(initial)` | `std::vector<std::pair<Coord, S>>` の `(座標, 初期値)` を登録する。同じ座標の初期値は入力順に `op` で合成する。座標の昇順に並んでいれば並べ替えを省く。 | 昇順なら $O(M+N)$、そうでなければ $O(M\log(M+1))$ |
| `size()` / `empty()` | 登録した異なる座標の個数 $N$、$N=0$ か。 | $O(1)$ |
| `clear()` | 全点の値を `e()` に戻す（構築時の初期値には戻らない）。登録した座標は残り、木の配列は再確保せず再利用する。 | $O(N)$ |
| `lower_bound(x)` | $x$ 以上で最小の登録座標の ID。なければ `size()`。 | $O(\log(N+1))$ |
| `upper_bound(x)` | $x$ より大きい最小の登録座標の ID。なければ `size()`。 | $O(\log(N+1))$ |
| `id(x)` | 座標 $x$ の ID。未登録なら $-1$。 | $O(\log(N+1))$ |
| `contains(x)` | 登録済みか。 | $O(\log(N+1))$ |
| `point(i)` | ID `i` の座標。 | $O(1)$ |
| `get_by_id(i)` | ID `i` の値。 | $O(1)$ |
| `get(x)` | 座標 $x$ の値。未登録なら `e()`。 | $O(\log(N+1))$ |
| `set_by_id(i, v)` / `set(x, v)` | 値を `v` に置き換える。座標は登録済みであること（登録点専用の探索を使う）。 | $O(\log(N+1))$ |
| `add_by_id(i, v)` / `add(x, v)` | 値を `op(現在値, v)` にする。座標は登録済みであること（登録点専用の探索を使う）。 | $O(\log(N+1))$ |
| `all_prod()` | 全点の積。点がなければ `e()`。 | $O(1)$ |
| `prod(l, r)` | 座標が $l\le x<r$ の点の積。該当する点がなければ `e()`。 | $O(\log(N+1))$ |
| `prod_by_id(il, ir)` | ID が $il\le i<ir$ の点の積。 | $O(\log(N+1))$ |
| `max_right(l, f)` / `max_right<f>(l)` | 座標 $l$ 以上の側へ 1 点ずつ加え、初めて `f` が偽になる点の座標。なければ `std::nullopt`。 | $O(\log(N+1))$ |
| `min_left(r, f)` / `min_left<f>(r)` | 座標 $r$ 未満の側へ 1 点ずつ加え、初めて `f` が偽になる点の座標。なければ `std::nullopt`。 | $O(\log(N+1))$ |
| `max_right_by_id(il, f)` / `max_right_by_id<f>(il)` | `f(prod_by_id(il, ir))` が真となる最大の `ir`。 | $O(\log(N+1))$ |
| `min_left_by_id(ir, f)` / `min_left_by_id<f>(ir)` | `f(prod_by_id(il, ir))` が真となる最小の `il`。 | $O(\log(N+1))$ |

## 仕様

### 座標の登録と ID

- 更新できるのは構築時に登録した座標だけで、後から増やせません。
- 同じ座標は 1 つの点にまとめます。座標だけを渡す構築では重複を取り除き、初期値つきの構築では同じ座標の初期値を入力順に `op(それまでの値, 次の値)` で合成します。入力の並びとは無関係に、同じ座標の値は先に現れたものが左です。`op` が非可換でも順序は保たれます。
- ID は、異なる座標を昇順に並べた $0$ 始まりの番号で、構築後は変わりません。`id(x)` と `point(i)` で相互に変換できます。
- 未登録の座標でも、`get(x)` は `e()` を返し、`contains` は `false`、`id` は $-1$ を返します。しかし `set(x, v)` と `add(x, v)` は登録済みの座標にしか使えません。これらは公開の `id(x)`（未登録なら $-1$）を経由せず、登録点専用の探索結果が範囲内で、かつ座標が `x` と一致することを `assert` で検査します。未登録の座標では失敗します（`NDEBUG` 下では未定義動作）。
- 値が `e()` の点も登録済みで、`size()` に数えます。`clear()` は全点の値を `e()` に戻すだけで、登録した座標は残ります。木の配列は再確保せずに使い回します。初期値つきで構築した場合も、`clear()` の後の値は初期値ではなく `e()` です。
- 空の木（既定構築、または空の `vector` を渡した構築）では、`size()` は $0$、`all_prod()` と `get(x)` と `prod(l, r)` は `e()`、`id(x)` は $-1$ です。

### 区間積

`prod(l, r)` は、座標が $l\le x<r$ を満たす登録済みの点の値を、座標の昇順に `op` で合成した積です。`prod_by_id(il, ir)` は ID の半開区間 $[il,ir)$ で同じ積を返します。`prod(l, r)` は `prod_by_id(lower_bound(l), lower_bound(r))` と同じです。

端点は登録していない座標でもかまいません。該当する点がなければ（$l=r$ の場合を含む）`e()` を返します。右端は含まれないので、`Coord` の最大値の点は `prod` では選べません（`all_prod` や、`prod_by_id` で `ir = size()` とすれば含まれます）。

### 座標と ID の使い分け

- 問題の座標が手元にあるときは、座標版（`get` / `set` / `add` / `prod` / `max_right` / `min_left`）を使います。内部で最悪 $O(\log(N+1))$ の探索をして ID に直します。
- 同じ座標を何度も使う、隣の点へ進む、といったときは、先に `id` や `lower_bound` で ID を求めておき、`*_by_id` を使います。`get_by_id` は $O(1)$ です。
- 座標版の `get` だけが、未登録の座標を `e()` として受け付けます。`set` / `add` / `*_by_id` は、登録済みの座標・範囲内の ID だけです。

### 境界探索

`f` は `S` を受け取る、副作用のない関数やラムダで、`f(e())` が真、かつ範囲を広げると真から偽へ高々 1 回だけ変わる（単調な）ものにします。ID 版の探索は [Segtree](Segtree.hpp.html) の `max_right` / `min_left` そのものです。

`max_right_by_id(il, f)` は `f(prod_by_id(il, ir))` が真となる最大の `ir`（$il\le ir\le N$）を、`min_left_by_id(ir, f)` は `f(prod_by_id(il, ir))` が真となる最小の `il`（$0\le il\le ir$）を返します。どちらも「`f` を満たす最も広い範囲の境界」で、最後まで真なら `max_right_by_id` は `size()`、`min_left_by_id` は $0$ です。

座標版は返す値の意味が異なります。

- `max_right(l, f)` は、$x\ge l$ の登録点を座標の昇順に 1 点ずつ積へ加え、`f` が初めて偽になる点の座標を返します。最後まで真なら `std::nullopt` です。`max_right_by_id(lower_bound(l), f)` が `size()` のとき `nullopt`、そうでなければ `point` でその ID の座標を返す、という関係です。
- `min_left(r, f)` は、$x<r$ の登録点を座標の降順に 1 点ずつ積へ加え、`f` が初めて偽になる点の座標を返します。最後まで真なら `std::nullopt` です。`min_left_by_id(lower_bound(r), f)` が $0$ のとき `nullopt`、そうでなければ ID が 1 小さい点の座標です。

つまり座標版は両方向とも「追加すると初めて偽になる点そのもの」を返し、ID 版は `f` を満たす範囲の境界（`min_left_by_id` は、真である範囲の左端の ID）を返します。`min_left` が返す点は範囲に含まれません。条件を満たす範囲が空でないとき、範囲の左端の点は、その次に大きい登録座標です。出発点の点から偽になる場合は範囲が空で、返る点は出発点そのものです。`max_right` / `min_left` の探索の出発点は、`l` 以上で座標が最小の登録点、`r` 未満で座標が最大の登録点です（登録した入力順ではなく座標順）。`l` や `r` が未登録でもかまいません。

`f` は関数名やラムダを引数に渡すほか、`max_right<f>(l)` のように関数をテンプレート引数に渡すこともできます。

## 制約・注意

- `op` は結合的であればよく、可換でなくてもかまいません。`add` は `op(現在値, v)` で、`v` が右側です。`S` の値が溢れないようにするのは呼び出し側の責任です。
- 独自型の `Coord` は `<` だけで比較できればよく、`==` は使いません。`!(x < y) && !(y < x)` が成り立つ座標を同じ座標とみなします。`bool` 以外で幅が `unsigned long long` 以下の整数型で $M\ge512$ のときに限り、座標だけの構築で重複を `std::unique`（`==`）で取り除きますが、組み込みの整数なので `<` と結果は変わりません。それ以外は `compression_detail::normalize` で、重複除去は `<` だけで判定します。整数型の座標は、`LLONG_MIN` や `ULLONG_MAX` のような両端の値を含めて扱えます。
- 構築に渡す `std::vector` の要素型は、`Coord` または `std::pair<Coord, S>` に一致させます。`Coord` が既定の `long long` のとき、`std::pair<int, long long>` の `vector` は渡せないので、`Coord` に `int` を指定します。
- 次の前提は `assert` で検査します。`NDEBUG` 下では検査されず、違反すると未定義動作です。ID が範囲内であること（`point`、`get_by_id`、`set_by_id`、`add_by_id`）、`prod` の $l\le r$（`!(r < l)`）、`prod_by_id` の $0\le il\le ir\le N$、境界探索の ID の範囲と `f(e())` が真であること。登録していない座標への `set` / `add` も同様です。
- 登録できる異なる座標の個数 $N$ は $2^{30}$ 以下です（`int` で扱います）。初期値つきの構築では、重複を含む個数 $M$ も `INT_MAX` 以下でなければなりません。超えると `std::length_error` を送出します。

## 計算量

記号は API 早見表のとおりです。各操作の時間は表に記したとおりです。

- 座標だけの構築の時間は、座標の型と個数で決まります。`std::vector<Coord>` を渡す構築は値渡しなので、`std::move` で渡すとコピーしません。
  - `Coord` が `bool` 以外で幅が `unsigned long long` 以下の整数型、かつ $M\ge512$ のとき、まず座標列が非減少か非増加かを調べます。非増加なら反転するだけ、非減少なら並べ替えを省きます。どちらでもなければ、最小値との差（符号なしで取るので、符号付きの両端を含んでも正確）の上位から 8 ビットずつ、最大 256 区画に配列内で分け、区画が 512 件未満になったら `std::sort` で比較ソートします。512 件以上の区画は次の 8 ビットでさらに分けます。その後 `std::unique` で重複を除きます。
  - 各段の分割は $O(M)$ で、段数は最大 $\lceil w/8\rceil\le8$ です。$w$ は最大値と最小値の差のビット幅で、64 bit 整数でも 8 段までです。小区画の比較ソートは 1 区画 $512$ 件未満なので、全体で $O(M)$ になります（幅が固定のときの値で、定数は幅に比例します）。木の構築と座標の探索表の構築は $O(N)$ なので、構築全体も $O(M)$ です。
  - $M<512$ の整数、独自型、`bool`、幅が `unsigned long long` を超える型は、[Compression](../Algorithm/Compression.hpp.html) と同じ比較ソート（整列済みなら省略）と重複除去で、$O(M\log(M+1))$ 時間です。木の構築が $O(N)$ です。この場合の重複除去は `<` だけで判定します。
- 初期値つきの構築は、`initial` が座標の非減少順（同じ値が連続してもよい）に並んでいると $O(M+N)$ 時間です。並べ替えをせず、隣り合う同じ座標の値を入力順に合成するだけで、座標と ID の一時配列も作りません。昇順でなければ従来どおり $O(M\log(M+1))$ です。どちらの場合も、同じ座標の値は入力順に合成されます。
- 空間は、構築後は $O(N)$ です。座標だけの構築と、昇順でない初期値つきの構築は、構築中は一時領域を含めて $O(M+N)$ です。
- 座標から ID を求める探索では、`unsigned long long` 以下の幅の標準整数型の座標に限り、座標の範囲を等間隔の区画に分けた表で探索範囲を絞ってから探します。座標が偏っていても、最悪 $O(\log(N+1))$ 時間で、空間は $O(N)$ のままです。
  - 両端の少数の外れ値で区画が粗くなる場合は、外れ値だけを別に二分探索します。
  - 登録した座標が連続した整数のときは表を作らず、最小値との差から直接 ID を求めるので $O(1)$ です。
  - 区画に 64 点以上が集まっているときは、その区画の値域だけを区切る局所表を追加し、さらに探索範囲を絞ります。局所表でも座標が連続していれば、区画の先頭との差から直接 ID を求めます。
  - 整数の区画の候補が 4 点以下で、かつ先頭 ID `i` から配列末尾まで 4 点分読める（$i+4\le N$）場合だけ、二分探索をせず候補の点をまとめて比較します。末尾に余裕がなければ通常の探索を使います。`set` / `add` は登録済みの座標だけを対象とするため、一括比較で 4 点目の比較を省きます。
  - 上記以外の範囲は二分探索です。整数以外の型は二分探索だけです。
- 同じ座標を繰り返し使うなら、ID を先に求めて `*_by_id` を使うと、座標から ID への探索を省けます。

## 仕組み

登録した座標を昇順に並べて重複を除き、その ID を添字とする通常の [Segtree](Segtree.hpp.html) を持ちます。座標だけの構築では、幅が `unsigned long long` 以下の整数（`bool` を除く）で $M\ge512$ のときに限り、上で述べた配列内の分割ソートを使います。それ以外の座標の正規化と、初期値つきで昇順でない構築の順位付けには [Compression](../Algorithm/Compression.hpp.html) の処理を使います。座標版の操作は、座標を（整数なら区画の表で絞ってから）ID に直して、そのまま `Segtree` に渡します。ID が昇順なので、非可換な `op` でも積の順序は座標の順になります。

## Verify

- [Library Checker: Point Set Range Composite](https://judge.yosupo.jp/problem/point_set_range_composite)（`tests/verify/segtree_1d/point_set_range_composite.test.cpp`）: 非可換な一次関数の合成を、離れた座標 $10^9+7$ 刻みの点に置いて、`set` と `prod` で答えます。`Coord` は `long long` です。
- `tests/perf_CompressedSegtree.cpp`: 引数なしの実行は、座標だけの構築を、$M=511,512,513,65537$ の `unsigned long long`・`int`・`signed char`（`unsigned long long` は最大値と $0$ を含む）、昇順・降順に整列した列、すべて同じ値の列で、`std::sort` と `std::unique` の結果と比べます。また $M=0$ から $32768$ までの `long long`（`LLONG_MIN` と `LLONG_MAX` を含む）で、2 種類の構築と `set` / `add` / `get` / `prod` を `std::map` による愚直な実装と照合します。`--bench [n]` は構築と各操作の時間、`--build [n]` は構築だけの時間を、一様乱数・広い値域・密・昇順・降順の座標で表示します（$1\le n\le10^6$、既定は $2\times10^5$）。
- `tests/segtree_1d.cpp`: 和について、2 種類の構築、座標と ID による `get` / `set` / `add`、`clear`（木の再利用を含む）、`prod`、`prod_by_id`、`lower_bound` / `upper_bound` / `id`、`max_right` / `min_left` とその ID 版を、愚直な実装と乱択比較します。座標には `LLONG_MIN` と `LLONG_MAX`、`unsigned long long` の最大値を含みます。また、`==` を持たない座標型と、文字列の連結（非可換）で、同じ座標の入力順の合成と積の順序を検査します。同じ上位ビットを持つ 63・64・65 点などの密集区画と両端の外れ値、座標順に整列した初期値の構築も、愚直な実装と比べて検査します。
