---
title: UF_ComponentSum
documentation_of: //DataStructure/UF_ComponentSum.hpp
---

## 概要

辺を追加して連結成分を併合しながら、成分ごとの和（最小値や XOR なども可）を求めます。頂点の重みの `std::vector` を渡すだけで成分和になり、`merge` は従来どおり併合の成否を `bool` で返します。成分の値は `sum(v)`、頂点自身の値は `value(v)` で読み、`add`・`set` で頂点の値を更新します。`same`・`size`・`groups` など `UnionFind` の照会も使えます。C++17 以上が必要です。

| やりたいこと | 使うもの |
| --- | --- |
| 成分ごとの和を求める。頂点の重みも更新する | `UF_ComponentSum uf(a)`（`a` は重みの vector）、`merge`、`sum`、`add`、`set` |
| 併合する両成分の和を使う（積の総和など） | `merge_with(u, v, f)` |
| 最小値・XOR など、和以外を成分ごとに持つ | `UF_ComponentSum uf(a, combine)`。`set` も使うなら `(a, combine, remove)` |
| 成分ごとの配列・集合などを自分で併合する | 旧形式 `UF_ComponentSum uf(n, op)` |
| 連結判定・成分のサイズ・成分数だけ | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) |
| 頂点間の差も保つ | [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) |

## 使用例

`UF_ComponentSum.hpp` は `UnionFind.hpp` も読み込みます。以下の断片は互いに独立です。

重みの vector を渡すだけで成分和が使えます。`int` の配列でも和は `long long` です。

```cpp
#include "DataStructure/UF_ComponentSum.hpp"

std::vector<int> a{5, 8, 1};
UF_ComponentSum uf(a);
uf.merge(0, 1);             // true。成分 {0, 1} の和は 13
uf.merge(1, 0);             // false。すでに同じ成分
long long s = uf.sum(1);    // 13
uf.add(1, 10);              // 頂点 1 の値は 18、成分 {0, 1} の和は 23
uf.set(0, 1);               // 頂点 0 の値は 1、成分 {0, 1} の和は 19
long long x = uf.value(0);  // 1。成分ではなく頂点の値
auto all = uf.sums();       // {19, 1}。代表元 0, 2 の順
```

併合のたびに両成分の和の積を足す例です（更新を挟まなければ、同じ成分になった頂点対の値の積の総和になります）。`f` には併合前の両成分の値が渡り、`f` の後に成分の値が自動で更新されます。

```cpp
#include "DataStructure/UF_ComponentSum.hpp"

UF_ComponentSum uf{3, 4, 5, 6};  // 4 頂点、値は 3, 4, 5, 6
long long ans = 0;
auto f = [&](long long left, long long right) { ans += left * right; };
uf.merge_with(0, 1, f);   // true。ans = 3 * 4 = 12
uf.merge_with(2, 3, f);   // true。ans = 12 + 5 * 6 = 42
uf.merge_with(1, 0, f);   // false。f は呼ばれない
uf.merge_with(0, 2, f);   // true。ans = 42 + 7 * 11 = 119
long long s = uf.sum(3);  // 18
```

和以外は、結合的かつ可換な `combine` を渡します。`set` を使うには、古い値の寄与を取り除く `remove(成分の値, 頂点の古い値)` も渡します。XOR は `combine` と同じ演算でよく、min は取り除けないので `set` は使えません。

```cpp
#include <algorithm>  // std::min
#include "DataStructure/UF_ComponentSum.hpp"

auto mn = [](int x, int y) { return std::min(x, y); };
UF_ComponentSum low(std::vector<int>{8, 3, 5}, mn);
low.merge(2, 0);            // 成分 {0, 2} の最小値は 5
low.apply(0, 4);            // 頂点 0 の値は 4、成分 {0, 2} の最小値は 4
auto m = low.sums();        // {3, 4}。代表元 1, 2 の順

auto xr = [](int x, int y) { return x ^ y; };
UF_ComponentSum bits(std::vector<int>{1, 2, 3}, xr, xr);
bits.merge(1, 2);           // 成分 {1, 2} の値は 2 ^ 3 = 1
bits.set(2, 8);             // 頂点 2 の値は 8、成分 {1, 2} の値は 2 ^ 8 = 10
bits.apply(1, 4);           // 頂点 1 の値は 6、成分 {1, 2} の値は 10 ^ 4 = 14
```

旧形式 `(n, op)` では、成分ごとの外部の配列などを `op(残る根, 吸収される根)` で自分で併合します。

```cpp
#include "DataStructure/UF_ComponentSum.hpp"

std::vector<long long> total{5, 8, 1};
UF_ComponentSum uf(3, [&](int keep, int absorbed) {
    total[keep] += total[absorbed];  // 併合が成立するたび 1 回呼ばれる
});
bool changed = uf.merge(0, 1);       // true
long long s = total[uf.root(1)];     // 13
```

## 操作一覧

$N$ は頂点数で、頂点番号は $[0,N)$ です。時間は `combine`・`remove`・コールバックを $O(1)$ とした値です。

### 構築

| 書き方 | 頂点数と値 | `T` |
| --- | --- | --- |
| `UF_ComponentSum uf(n)` | $n$ 頂点、値は $0$ | `long long` |
| `UF_ComponentSum uf(n, x)` | $n$ 頂点、値は `x` | `x` の型 ※ |
| `UF_ComponentSum uf(a)`、`UF_ComponentSum uf{5, 8, 1}` | 要素数と同じ頂点数、値は要素。空でもよい | 要素の型 ※ |
| `UF_ComponentSum uf(n, op)` | 旧形式。値は持たず、`op` をコピーして保持する | |

※ 通常の和で `int` など 64 bit 未満の整数型を推論したときは、`long long` に拡張します。`UF_ComponentSum<int>` と明示するか、独自の `combine` を渡すと拡張しません。

旧形式以外は、末尾に `combine`、`remove` を渡せます。どちらも省くと、`combine` は `std::plus<T>`、`remove` は `std::minus<T>` です。

- 独自の集約は `uf(a, combine)` または `uf(n, x, combine)` で、さらに末尾へ `remove` を渡せます（`uf(a, combine, remove)`、`uf(n, x, combine, remove)`）。`a`、`n`、`x` は上の表と同じです。
- `uf(n, combine)` のように頂点数と関数だけを渡すと、`combine` ではなく旧形式の `op`（併合のたびに根を受け取るコールバック）になります。頂点数、値、`combine` をすべて指定するには `uf(n, x, combine)` と書きます。
- `combine` の型が `std::plus<T>` なら、明示しても `remove` に `std::minus<T>` が自動で選ばれます。それ以外の `combine`（ラムダや `std::plus<>` を含む）で `set` を使うには、`remove` の指定が必要です。

### 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `merge(u, v)`、`unite(u, v)` | 併合する。成立したら `true`、すでに同じ成分なら `false`。成分の値は自動で集約する | 償却 $O(\alpha(N))$ |
| `merge_info(u, v)` | 併合して `{残る根, 吸収された根}`（`std::pair<int, int>`）を返す。すでに同じ成分なら第 2 要素は $-1$ | 同上 |
| `merge_with(u, v, f)` | 併合が成立したときだけ `f(残る側の値, 吸収側の値)` を呼び、成立したかを `bool` で返す。値は併合前の成分の値で、`f` の後に自動で集約する | 同上 |
| `sum(v)`、`get(v)`、`uf[v]` | `v` の成分の値（`T`） | 同上 |
| `value(v)` | 頂点 `v` 自身の値（`T`） | $O(1)$ |
| `add(v, x)`、`apply(v, x)` | `v` の値と `v` の成分の値に `x` を合成する（通常和なら加算）。`v` は代表元でなくてよい | 償却 $O(\alpha(N))$ |
| `set(v, x)` | `v` の値を `x` に置き換え、成分の値も更新する。`v` は代表元でなくてよい。独自の `combine` では `remove` も必要 | 同上 |
| `sums()` | 成分の値を代表元の昇順に並べた `std::vector<T>` | $O(N+1)$ |
| `add_vertex(x = T{})` | 値 `x` の頂点を末尾に追加し、その番号（追加前の頂点数）を返す | 償却 $O(1)$ |
| `reset()` | 辺をすべて取り除き、全頂点を単独の成分に戻す。頂点の値は現在のまま | $O(N+1)$ |

### `UnionFind` から使える操作

意味は [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) と同じです。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `root(v)`、`leader(v)`、`same(u, v)`、`size(v)` | 代表元、同じ成分か、成分の頂点数 | 償却 $O(\alpha(N))$ |
| `is_root(v)`、`vertex_count()`、`component_count()` | 代表元か、頂点数、成分数 | $O(1)$ |
| `connected()` | 成分が 1 個以下か。頂点が 0 個でも `true` | $O(1)$ |
| `roots()`、`groups()`、`component_ids()` | 代表元の一覧、成分ごとの頂点の一覧、各頂点の成分の番号 | $O(N+1)$ |

`roots()`、`sums()`、`groups()` は同じ順（代表元の昇順）に成分を並べます。$k$ 番目の成分の代表元は `roots()[k]`、値は `sums()[k]`、頂点は `groups()[k]`（頂点番号の昇順）で、`component_ids()[v]` は `v` が属する成分の $k$ です。代表元は併合時に大きい方の成分の根（同サイズなら `u` 側）が残って決まるので、成分内の最小の頂点とは限りません。

## 計算量

`UnionFind` 部分はサイズ併合と反復的な完全経路圧縮（経路上の全頂点を根に直接つなぐ）で、併合と照会の償却時間は $O(\alpha(N))$ です。`groups()` と `component_ids()` は、併合を挟まず全頂点を一度ずつ圧縮するので $O(N+1)$ です。構築は、`T` の演算・コピーなど（旧形式では `op` のコピー）を $O(1)$ とすると、値を持つ形式も旧形式も $O(N+1)$ です。空間は $O(N+1)$ で、値を持つ形式は `UnionFind` の `int` 配列に加えて、`T` の配列を 2 本（頂点の値と成分の値）持ちます。

## 注意点

- `UF_ComponentSum uf(5)` は 5 頂点（値は 0）、`UF_ComponentSum uf{5}` は値 5 の 1 頂点です。`uf{n, x}` は値 `n`、`x` の 2 頂点なので、$n$ 頂点・値 `x` は丸括弧の `uf(n, x)` と書きます。
- `UnionFind::merge` は代表元の `int` を返しますが、`UF_ComponentSum` の `merge` は成否の `bool` です。`int r = uf.merge(u, v);` は通りますが、`r` は 0 か 1 になります。残った代表元は `merge_info(u, v).first`、または併合後の `root(u)` で得ます。
- 桁あふれは検査しません。`merge`・`add` の結果が `T` に収まるようにします。既定の `long long` で足りないときは、`T` に別の型を指定します。`std::vector<ModInt998244353>`（[ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html)）を渡すと mod 付きの成分和になります。符号付き整数の通常和なら、`set` は更新前後の成分の値が収まれば途中で桁あふれしません。
- 頂点数は `int` の範囲です。`n` が負、要素数が `INT_MAX` 超、頂点数が `INT_MAX` のときの `add_vertex` は `std::length_error` を投げます。頂点番号が範囲外なら `assert` に当たり、`NDEBUG` では未定義動作です。
- `combine` は結合的かつ可換にします。`apply`・`add` は頂点の値と成分の値のそれぞれに `x` を 1 回だけ合成します。`set(v, x)` は `combine(remove(成分の値, 頂点の古い値), x)` を成分の値にします。通常和は `std::minus` が自動で入り、XOR は `remove` にも同じ演算を渡します。min・max・gcd など取り除けない演算では `set` を使えず、コンパイルエラー（`set requires remove(total, old_value)`）になります。
- `UF_ComponentSum uf(n)` と `add_vertex()` の値は `T{}` です。min のように `T{}` が単位元でない演算では、値を明示します。
- `merge_with` の `f` は、併合が成立したときだけ呼ばれます。残る側は大きい方の成分（同サイズなら `u` 側）で、`u`、`v` の順とは限らないので、対称な処理に使います。引数は値か `const T&` で受けます。`f` の中で同じ `uf` を操作しないでください。`f` の後に内部の値を読み直して集約するので、結果が壊れたり、`add_vertex` で参照が無効になったりします。
- `combine`・`remove`・`f` は例外を投げない前提です。併合を済ませてから呼ぶので、投げると併合だけが反映され、成分の値が更新されないことがあります。
- `reset()` は辺だけを取り除きます。`add`・`set` で更新した現在の頂点の値は保たれ、構築時の値には戻りません。頂点数は変わらず、`reset(n)` はありません。

### 旧形式 `(n, op)` との違い

| 項目 | 値を持つ形式 | 旧形式 `uf(n, op)` |
| --- | --- | --- |
| 集約 | `combine` で自動 | `op` の中で外部の配列などを自分で併合 |
| コールバック | `merge_with` だけが `f(残る側の値, 吸収側の値)` を受け取り、併合前の値で呼ぶ | `op(残る根, 吸収される根)`。頂点番号を受け取り、併合が成立するたび、併合後の状態で呼ばれる |
| 戻り値 | `merge`・`unite`・`merge_with` は成否の `bool`。`f` の戻り値は無視される | `merge`・`unite` は成否の `bool`。`op` の戻り値は無視される |
| `UnionFind` との関係 | 非公開継承で、照会だけを公開する。`UnionFind&` へは変換できない | 公開継承。`UnionFind&` 経由で併合すると `op` は呼ばれない |
| 頂点の追加・リセット | `add_vertex(x)`、`reset()`（頂点の値は保つ） | 基底の `add_vertex()`・`reset()`・`reset(n)`。外部の配列は自分で更新する |

## Verify

- [Library Checker Range Parallel UnionFind](https://judge.yosupo.jp/problem/range_parallel_unionfind): `tests/verify/unionfind/range_parallel_unionfind.test.cpp`。modint の成分和と `merge_with` で、併合のたびに両成分の和の積を累積します。
- [Library Checker Unionfind](https://judge.yosupo.jp/problem/unionfind): `tests/verify/unionfind/unionfind.test.cpp`。基底の `UnionFind` だけを使います。
- `tests/unionfind.cpp`: 頂点ごとに成分番号を持つ愚直な実装と照合する回帰テストです。併合の順序、旧形式のコールバック、`merge_with`、`add`・`set`・`reset`、型の拡張、空の場合や長い経路を確認します。
