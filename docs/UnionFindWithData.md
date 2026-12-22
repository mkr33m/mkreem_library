---
title: UnionFindWithData
documentation_of: //DataStructure/UnionFindWithData.hpp
---

## 概要

連結成分ごとに値を 1 つ持つ [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) です。値は可換モノイド（和・最小値・最大値・XOR・gcd など）の要素で、併合すると両成分の値を `op` で合成します。`component_data(v)` で `v` の成分の値をいつでも読め、成分全体への合成は `apply`、上書きは `set_component_data` です。持つのは成分の値だけで、頂点ごとの値は持ちません。頂点は 0-indexed、C++17 以上が必要です。

`same`・`size`・`component_count`・`groups` など `UnionFind` の照会は、同じ名前・同じ意味で使えます。目的ごとの使い分けは次の通りです。

| 目的 | 使うもの |
| --- | --- |
| 成分ごとの和・最小値などを、併合に合わせて保つ。成分全体へ値を合成する、成分の値を上書きする | `UnionFindWithData<Monoid>`（このページ） |
| 頂点の値を 1 つだけ書き換える（和・XOR など、古い値を取り除ける演算）、頂点の値を読む、頂点を後から追加する | [UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) |
| 成分ごとの集合・配列などを、自分で併合する | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) の `merge_info` |
| つながっているか、成分のサイズ・個数だけ | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) |
| 成分ごとの辺数、閉路階数、木かどうか | [GraphUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/GraphUnionFind.hpp.html) |
| 頂点間の差（ポテンシャル）と、成分の値の両方 | [PotentializedUnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/PotentializedUnionFindWithData.hpp.html) |

## 使用例

`UnionFindWithData.hpp` は `UnionFind.hpp` も読み込みます。以下の 2 つは互いに独立です。`Monoid` は、値の型 `S` と、`static` 関数の `op`、`e()` を持つ構造体です。

1 つ目は、成分の値を和にして、頂点ごとの初期値を渡す例です。

```cpp
#include <vector>
#include "DataStructure/UnionFindWithData.hpp"

// 成分の値は和。op は結合的かつ可換で、e() が単位元
struct Sum {
    using S = long long;
    static S op(S a, S b) { return a + b; }
    static S e() { return 0; }
};

int main() {
    UnionFindWithData<Sum> uf(std::vector<long long>{5, 8, 1, 7});  // 頂点 0..3 の値

    uf.merge(0, 1);                 // 0。同サイズなので u 側の根 0 が残る
    uf.component_data(1);           // 13 = 5 + 8。成分内のどの頂点で尋ねてもよい
    uf.unite(1, 0);                 // false。すでに同じ成分で、値は変わらない
    uf.merge_info(2, 3);            // {2, 3}。成分 {2, 3} の値は 8
    uf.apply(3, 10);                // 成分 {2, 3} の値が 18。頂点 3 ではなく成分に合成する
    uf.set_component_data(0, 100);  // 成分 {0, 1} の値を 100 に置き換える
    uf.merge_info(3, 1);            // {2, 0}。同サイズなので u 側（頂点 3）の根 2 が残る
    uf.component_data(0);           // 118 = 18 + 100
    uf.size(0);                     // 4
}
```

2 つ目は、成分の値を最大値にして、孤立頂点 $n$ 個から始める例です。値はすべて `e()` で始まります。最大値のように逆演算のない演算でも使えます。

```cpp
#include <algorithm>
#include <iostream>
#include "DataStructure/UnionFindWithData.hpp"

// 成分の値は最大値。値は 0 以上とし、e() は十分小さい -1
struct Max {
    using S = int;
    static S op(S a, S b) { return std::max(a, b); }
    static S e() { return -1; }
};

int main() {
    UnionFindWithData<Max> uf(4);  // 頂点 0..3、成分の値はすべて e() = -1
    uf.apply(0, 7);                // 成分 {0} の値は max(-1, 7) = 7
    uf.apply(1, 3);                // 成分 {1} の値は 3
    uf.apply(2, 5);                // 成分 {2} の値は 5
    uf.merge(1, 0);                // 1。成分 {0, 1} の値は max(3, 7) = 7

    for (int r : uf.roots())       // 根は昇順に 1, 2, 3
        std::cout << r << ' ' << uf.component_data(r) << '\n';
    // 1 7
    // 2 5
    // 3 -1
}
```

## 早見表

$N$ は頂点数、$\alpha$ は逆アッカーマン関数、$n$ は構築・`reset` 後の頂点数、$m$ は `reset` 前の頂点数です。時間は `op` と `T` のコピーを $O(1)$ としたときの値です。

`Monoid` に必要なものです。

| 要素 | 内容 |
| --- | --- |
| `using S = ...;` | 成分の値の型。以下では `T`（`UnionFindWithData<Monoid>::T`）と書く |
| `static S op(S a, S b)` | 結合的かつ可換な演算 |
| `static S e()` | `op` の単位元。最小値なら十分大きい値、最大値なら十分小さい値、和・XOR・gcd なら $0$ |

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `UnionFindWithData<Monoid> uf(n)` | 孤立頂点 $n$ 個。成分の値はすべて `Monoid::e()`。`n` を省くと $0$ 個。$n<0$ は `std::length_error` | $O(n+1)$ |
| `UnionFindWithData<Monoid> uf(values)` | `std::vector<T> values` の要素数が頂点数で、頂点 $i$ の値は `values[i]` | $O(n+1)$ |
| `reset(n)`、`reset(values)` | 上と同じ状態に作り直す。頂点数も変わる | $O(m+n+1)$ |
| `merge(u, v)` | 併合し、併合後の根（`int`）を返す。すでに同じ成分ならその根を返し、値は変えない | 償却 $O(\alpha(N))$ |
| `unite(u, v)` | 併合したら `true`、すでに同じ成分なら `false` | 同上 |
| `merge_info(u, v)` | `{残る根, 吸収された根}`（`std::pair<int, int>`）。すでに同じ成分なら `{根, -1}` | 同上 |
| `component_data(v)` | `v` の成分の値（`T` のコピー） | 同上 |
| `apply(v, x)` | `v` の成分の値を `op(現在の値, x)` にする | 同上 |
| `set_component_data(v, x)` | `v` の成分の値を `x` に置き換える | 同上 |

`root`、`leader`、`is_root`、`same`、`size`、`vertex_count`、`component_count`、`connected`、`roots`、`groups`、`component_ids` は、[UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) と同じです。

## 計算量と注意点

併合と照会は `UnionFind` と同じ償却 $O(\alpha(N))$ で、成立した併合と `apply` に `op` が 1 回加わるだけです。空間は、頂点あたり `int` と `T` を 1 個ずつ持つ $O(N+1)$ です。

- `op` は結合的かつ可換にし、`e()` はその単位元にします。併合では、残る根の値を `op(残る側の値, 吸収される側の値)` にします。残る根はサイズの大きい成分の根で、同サイズなら `merge(u, v)` の `u` 側の根です。行列積や文字列の連結のような可換でない演算は、結果が併合の順序で変わります。
- `apply(v, x)` と `set_component_data(v, x)` が変えるのは、頂点 `v` ではなく、`v` を含む成分全体の値です。頂点ごとの値は持たないので、1 頂点だけの値を書き換える（古い値の寄与を取り除く）ことも、頂点の値を読むこともできません。必要なら [UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) を使います。和なら「頂点の値に $d$ を足す」、最小値なら「頂点の値を `x` との最小値にする」は、そのまま `apply(v, d)`、`apply(v, x)` で表せます。
- `merge` が返すのは根で、併合の成否ではありません。根が $0$ のとき `if (uf.merge(u, v))` は併合しても偽になるので、成否は `unite` で受けます。[UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) の `merge` は `bool` を返すので、乗り換えるときに注意してください。
- `values` は `std::vector<T>` ちょうどの型で渡します。`std::vector<int>` は `S` が `long long` の `UnionFindWithData` に渡せず、コンパイルエラーなので、`std::vector<long long>` に変換します。値渡しなので、後で使わない配列は `std::move` で渡せます。
- 桁あふれは検査しません。`op` の結果が `S` に収まるようにします。`op` は例外を投げない前提です（併合を済ませてから呼ぶので、投げると成分の値だけが更新されません）。
- `op` や `T` のコピーが重い型（`std::set`・`std::vector` など）では、併合のたびにその分の時間がかかります。小さい方を大きい方へ移す併合は、[UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) の `merge_info` で自分で書きます。
- 頂点番号は $0\le v<N$ で、範囲外は `assert` で検査するだけです。`NDEBUG` を定義すると未定義動作です。頂点数が負の構築や `reset(n)`、`int` に収まらない要素数の `values` は `std::length_error` を投げます。`reset` が状態を変えないのは、負の `n` や `int` に収まらない要素数を検出して投げたときだけです。`Monoid::e()`、`T` のコピー、領域確保などが投げた例外は対象外で、状態は保証しません。頂点が $0$ 個のとき、`connected()` は `true`、`roots()`・`groups()`・`component_ids()` は空です。
- 頂点数は構築と `reset` でしか決まらず、`add_vertex()` や引数なしの `reset()` はありません。`reset(n)`、`reset(values)` は、辺と成分の値をすべて作り直します。
- `const` 参照から呼べるのは `vertex_count`・`component_count`・`connected`・`is_root`・`roots` だけです。`component_data` も経路圧縮で内部を書き換えます。

## Verify

- [AtCoder ABC277 D](https://atcoder.jp/contests/abc277/tasks/abc277_d)（[`tests/verify/unionfind_history/abc277_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/unionfind_history/abc277_d.test.cpp.html)）: 公開サンプルによる Verify で、提出が AC になることを確認したものではありません。整数を昇順に並べ、差が 1 以下の隣り合う要素を併合します（`a.front() == 0` かつ `a.back() == m - 1` のときは両端も併合）。成分の値を `Sum` にして、`roots()` の各根で `component_data` を読み、全体の和から成分の和の最大値を引いた値を出力します。
- 回帰テスト `tests/unionfind_components.cpp`: 和では、ランダムな `merge`・`unite`・`merge_info`・`apply`・`set_component_data` を繰り返し、各操作の後に全頂点の根と成分の値を、成分番号と値の配列を直接更新する愚直な計算と照合します。併合の戻り値（同サイズなら `u` 側の根が残ること）も、同じ計算と照合します。最小値は固定例で、頂点 $0$ 個の場合、`reset(n)` の初期値 `e()`、`reset(-1)` が `std::length_error` を投げて状態を変えないことを確認します。
