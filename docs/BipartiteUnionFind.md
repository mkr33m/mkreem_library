---
title: BipartiteUnionFind
documentation_of: //DataStructure/BipartiteUnionFind.hpp
---

## 概要

辺を 1 本ずつ足しながら、グラフが二部グラフか、二つの頂点が同じ色か、各頂点の色（2 彩色）を求めます。「各辺の両端に異なる 0/1 を割り当てられるか」は二部グラフの判定そのものです。辺の追加は `add_edge`、グラフ全体の判定は `is_bipartite()` です。頂点番号は 0-indexed で、辺の削除はできません。連結成分を以下では成分と呼びます。C++17 以降が必要です。

| 求めたいこと | 使うもの |
| --- | --- |
| 現在のグラフ全体が二部グラフか | `is_bipartite()` |
| 辺を足した直後に、その辺を含む成分が二部グラフか | `add_edge(u, v)` の戻り値 |
| 初めて二部グラフでなくなる辺 | 最初に `false` を返した `add_edge`。以降の戻り値は成分ごとの判定なので、全体は `is_bipartite()` で見る |
| 頂点 `v` を含む成分が二部グラフか | `is_bipartite(v)` |
| 2 彩色を 1 つ作る | 二部グラフの成分の各頂点で `color(v)` |
| 二頂点が同じ色か、異なる色か | `same_color(u, v)` |
| 2 彩色の個数 | 二部グラフなら $2^c$ 通り（$c$ は `component_count()` の値で、孤立点も 1 成分）、そうでなければ 0 通り |
| 連結か、成分の大きさ・個数、成分ごとの頂点 | `same(u, v)`、`size(v)`、`component_count()`、`groups()` |

## 使用例

```cpp
#include "DataStructure/BipartiteUnionFind.hpp"
#include <cassert>

int main() {
    BipartiteUnionFind uf(6);
    uf.add_edge(0, 1);
    uf.add_edge(1, 2);  // 0-1-2
    uf.add_edge(3, 4);
    uf.add_edge(4, 5);  // 3-4-5
    assert(uf.is_bipartite());

    assert(uf.same_color(0, 2) == true);   // 同じ色
    assert(uf.same_color(0, 1) == false);  // 異なる色
    assert(!uf.same_color(0, 3));          // 別の成分なので値なし
    assert(uf.color(uf.root(0)) == 0);     // 代表元の色は 0
    assert(*uf.color(0) != *uf.color(1));  // 0 と 1 は別の色

    assert(!uf.add_edge(3, 5));  // 3-4-5-3 は奇閉路。辺は追加され、この成分は二部グラフでなくなる
    assert(!uf.is_bipartite());  // グラフ全体
    assert(!uf.is_bipartite(3) && !uf.color(3) && !uf.same_color(3, 4));
    assert(uf.is_bipartite(0));  // 0 を含む成分は二部グラフのまま

    assert(!uf.add_edge(2, 3));  // 辺 2-3 は矛盾しないが、二部グラフでない成分と結合する
    assert(!uf.is_bipartite(0));
    assert(uf.component_count() == 1 && uf.size(0) == 6);
}
```

`add_edge(3, 5)` は三角形 3-4-5（奇閉路）を作るので `false` を返し、この成分は二部グラフでなくなります。0 を含む成分は影響を受けません。続く `add_edge(2, 3)` の辺自体は矛盾しませんが、二部グラフでない成分と結合するため、結合後の成分は二部グラフではなく、`false` を返します。`assert` がすべて成り立てば、何も出力せずに終了します。リポジトリのルートで `g++ -std=c++17 -I. example.cpp` のようにコンパイルします。

## コンストラクタと操作

```cpp
explicit BipartiteUnionFind(int n = 0);
void reset(int n);
bool add_edge(int u, int v);
bool is_bipartite() const;
bool is_bipartite(int v);
std::optional<int> color(int v);
std::optional<bool> same_color(int u, int v);
int root(int v);
bool same(int u, int v);
int size(int v);
int component_count() const;
std::vector<std::vector<int>> groups();
```

| 操作 | 仕様 |
| --- | --- |
| `BipartiteUnionFind(n)`、`reset(n)` | 頂点 $0,\dots,n-1$ を、辺も「二部グラフでない」という記録もない状態にします。$n<0$ は `std::length_error` です。引数なしの構築は $n=0$ です。 |
| `add_edge(u, v)` | 無向辺 `u`-`v` を追加し、追加後にその辺を含む成分が二部グラフなら `true`、そうでなければ `false` を返します。辺は常に追加され、`false` でも取り消されません。 |
| `is_bipartite()` | すべての成分が二部グラフなら `true` です。頂点が 0 個でも `true` です。 |
| `is_bipartite(v)` | `v` を含む成分が二部グラフなら `true` です。 |
| `color(v)` | `v` を含む成分が二部グラフなら、代表元を 0 としたときの `v` の色（0 か 1）を返します。そうでなければ `std::nullopt` です。 |
| `same_color(u, v)` | 同じ成分にあって二部グラフなら、同じ色で `true`、異なる色で `false` を返します。別の成分、または二部グラフでない成分なら `std::nullopt` です。 |
| `root(v)`、`same(u, v)`、`size(v)` | `v` の代表元、同じ成分か、`v` を含む成分の頂点数です。 |
| `component_count()` | 成分の個数です。孤立点も 1 成分と数えます。 |
| `groups()` | 成分ごとの頂点番号の列です。成分は代表元の昇順、各成分の中は頂点番号の昇順に並びます。 |

## 制約・計算量・注意点

- 頂点は $[0,n)$ の整数です。範囲外は検査せず、未定義動作になります。辺の本数に上限はありません。
- `add_edge` の戻り値は、その辺を含む成分だけの判定です。ほかの成分に奇閉路があっても `true` を返すので、グラフ全体は `is_bipartite()` で調べます。成分が結合したかは返さないため、必要なら足す前に `same(u, v)` を調べます。
- `false` を返した辺も追加済みなので、`root`、`same`、`size`、`component_count()`、`groups()` は二部グラフかどうかと無関係に、すべての辺を反映します。
- 二部グラフでなくなった成分は、辺を足しても戻りません。その成分への `add_edge` は常に `false` で、ほかの成分と結合すると結合後の成分も二部グラフではなくなります。記録を消せるのは `reset` だけです。
- 自己ループ `add_edge(v, v)` は奇閉路なので `false` を返します。同じ辺を重ねて足しても、二部グラフかどうかは変わりません。
- `color` の 0 と 1 は代表元を基準にした値です。結合では頂点数の多い成分の代表元が残り（同じ大きさなら `add_edge(u, v)` の `v` 側）、もう一方の成分の色は必要に応じて反転します。値を保存せず、使う時点で `color` を呼んでください。同じ成分の二頂点が同色か異色かは、その成分が二部グラフである限り変わりません。
- `color` と `same_color` は `std::optional` を返します。`if (uf.same_color(u, v))` は値があるかの判定で、同色かどうかではありません。値は `*uf.same_color(u, v)` で取り出します。値がないときの `*` は未定義動作なので、先に値の有無を確認します。
- `const` なのは `is_bipartite()` と `component_count()` だけです。ほかは経路圧縮で内部を書き換えます。

$\alpha$ を逆アッカーマン関数、$n$ を頂点数（`reset(n)` では新しい頂点数）、$m$ を `reset` 前の頂点数として、時間は次の通りです。併合は大きい成分に小さい成分をつなぐ Union by size、探索は経路圧縮です。

| 操作 | 時間 |
| --- | --- |
| 構築 | $O(n+1)$ |
| `reset(n)` | $O(m+n+1)$（旧要素の破棄を含む上界） |
| `add_edge`、`is_bipartite(v)`、`color`、`same_color`、`root`、`same`、`size` | 償却 $O(\alpha(n))$ |
| `is_bipartite()`、`component_count()` | $O(1)$ |
| `groups()` | $O(1+n\alpha(n))$ |

現在の頂点数に対する空間は $O(n+1)$ です。ただし `std::vector` の容量は縮小しても解放されるとは限らないので、`reset` で頂点数を減らしても、保持する領域は過去最大の頂点数に依存することがあります。経路圧縮の再帰は深さが $O(\log(n+1))$ で、`groups()` は出力を含めて追加で $O(n+1)$ の空間を使います。

## 仕組み

辺 $(u,v)$ を「$u$ と $v$ の色が異なる」という制約として、[Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) の `TrackingPotentializedUnionFind<PotentialXorGroup<unsigned char>>` に `record_constraint(u, v, 1)` で渡しています。重みは代表元から見た色で、群は XOR（`S` は `unsigned char`、`op` は `^`、`e()` は 0、`inv` は恒等）です。`diff(u, v)` $=p(v)^{-1}p(u)=p(u)\oplus p(v)$ が 1 なら異色、0 なら同色です。

- 異なる成分をつなぐ辺は必ず満たせます。子になる成分の代表元に、辺を満たす重み（0 か 1）を付けて結合します。重みが 1 のとき、その成分の色はすべて反転します。
- 同じ成分の辺は、両端がすでに異なる色なら何も起きません。同じ色なら奇閉路ができたので、成分に「二部グラフでない」と記録します。
- 記録は結合後の成分に引き継がれます。通常の `add_constraint` は矛盾した制約を捨てるだけで何も記録しませんが、`record_constraint` は矛盾を成分に記録します。記録のある成分は 2 彩色できず色が決まらないので、`color` と `same_color` は `std::nullopt` を返します。
- 結合の向き（どちらの成分を子にするか）を逆にすると付ける重みは逆元になりますが、XOR は各元が自身の逆元（`inv` は恒等）なので、どちらの向きでも同じ重みになります。可換というだけでは同じになりません（加算なら符号が反転します）。等値比較は `unsigned char` の `==` で行います。任意の群での重みや `merge`・`try_merge` の違いは Potentialized_UnionFind のページを参照してください。

## 関連ヘッダー

| 用途 | 使うもの |
| --- | --- |
| 「同じ」「異なる」が混ざった偶奇の制約、差や XOR などの重み、二部グラフでない成分の個数 | [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html)。`TrackingPotentializedUnionFind<PotentialXorGroup<unsigned char>>` なら、`record_constraint(u, v, d)` の `d` が 0 で同じ、1 で異なる制約になり、`inconsistent_component_count()` で矛盾した成分の数が分かる |
| 成分ごとの合計・最小値などを持たせる | [PotentializedUnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/PotentializedUnionFindWithData.hpp.html)。二部グラフの記録は持たない |
| 辺の追加を取り消す（辺に有効な期間があるオフライン問題など） | [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html)。二部グラフの記録は持たないので、`try_merge` が `contradiction` を返した回数などを自分で数える |
| 過去の時刻の状態や、二頂点が初めてつながった時刻を調べる | [PartiallyPersistentPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentPotentializedUnionFind.hpp.html) |
| 色が不要で連結性だけ | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) |

## Verify

ソース内に記載された問題です。[AtCoder ABC327 D](https://atcoder.jp/contests/abc327/tasks/abc327_d)

二つの数列の $i$ 番目どうしを結ぶ辺からなるグラフが二部グラフかを判定します。入力の頂点番号は 1 始まりなので 1 を引いて `add_edge` を呼び、最後に `is_bipartite()` の結果を `Yes` / `No` で出力します（`tests/verify/potentialized_unionfind/abc327_d.test.cpp`）。AtCoder の公開サンプルで検証しています。提出が AC になることを確認したものではありません。

`tests/potentialized_components.cpp` では、自己ループと多重辺を含むランダムなグラフの結果を、BFS による 2 彩色と照合しています。
