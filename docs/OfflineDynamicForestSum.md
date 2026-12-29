---
title: OfflineDynamicForestSum
documentation_of: //DataStructure/OfflineDynamicForestSum.hpp
---

## 概要

頂点に値を持つ**森**に、辺の追加 `link`・削除 `cut` と、頂点への加算 `add` を繰り返しながら、途中の次の 2 つを答えます。

- 連結成分の和: `query_sum(v)`
- 隣り合う辺 `p-v` を外したときの `v` 側の和（`p` を根としたときの `v` の部分木の和）: `query_subtree_sum(p, v)`

全ての操作を先に記録しておき、`solve()` で全問い合わせの答えを、問い合わせた順にまとめて求めるオフライン処理です。頂点は $0$ 始まりで、最初は辺のない孤立点です。`#include "DataStructure/OfflineDynamicForestSum.hpp"` で使えます（C++17 以降）。

問い合わせの関数は、$0$ 始まりの問い合わせ番号を返します。`solve()` の戻り値の同じ添字に、その答えが入ります。

次の表で、使うものを選びます。

| やりたいこと | 使うもの |
| --- | --- |
| 答えを見てから次の操作を決める。経路の積、LCA、距離などが要る | [LinkCutTree](https://mkr33m.github.io/mkreem_library/DataStructure/LinkCutTree.hpp.html)（オンライン）。部分木・成分の和は `LinkCutTreeGroup` で、`edge_side_prod(p, v)` が `query_subtree_sum(p, v)` に当たる。逆元のある可換群が必要 |
| 操作を全部読んでから答えてよい。必要なのは成分の和と、隣接辺の片側の和だけ。逆元のない型でもよい | `OfflineDynamicForestSum`（このページ） |
| 操作を全部読んでから答えてよい。欲しいのは経路の積（向きあり）と頂点への代入 | [OfflineDynamicTreePath](https://mkr33m.github.io/mkreem_library/DataStructure/OfflineDynamicTreePath.hpp.html) |
| 辺が森とは限らない（閉路や多重辺がある）グラフの連結判定・成分の和 | [OfflineDynamicConnectivity](https://mkr33m.github.io/mkreem_library/Graph/OfflineDynamicConnectivity.hpp.html) |
| 辺は足すだけ | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) |

`LinkCutTree` は 1 操作ごとに答えを返すので、答えに依存して次の操作が決まる問題（強制オンライン）にも使えます。このページの型は、`solve()` を呼ぶまで答えが出ません。その代わり、`+=` だけを持つ型（逆元がない型）でも部分木の和を求められます。

## 使用例

頂点 $0, \ldots, 5$ の値を $1, 2, 4, 8, 16, 32$ にして、辺 `0-1`, `0-2`, `1-3`, `1-4`, `2-5` の木を作ります。辺の張り替えと加算をはさみながら、成分の和と部分木の和を求めます。入力は要りません。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/OfflineDynamicForestSum.hpp"

int main() {
    // 頂点 0..5 の初期値。辺はまだない
    OfflineDynamicForestSum<long long> forest(std::vector<long long>{1, 2, 4, 8, 16, 32});

    // 辺 0-1, 0-2, 1-3, 1-4, 2-5 を張って、1 本の木にする
    forest.link(0, 1);
    forest.link(0, 2);
    forest.link(1, 3);
    forest.link(1, 4);
    forest.link(2, 5);

    forest.query_sum(3);             // 答え 0: 木全体 1 + 2 + 4 + 8 + 16 + 32 = 63
    forest.query_subtree_sum(0, 1);  // 答え 1: 辺 0-1 を外した 1 側 {1, 3, 4} は 2 + 8 + 16 = 26
    forest.add(3, 100);              // 以降、頂点 3 の値は 108
    forest.query_subtree_sum(0, 1);  // 答え 2: 2 + 108 + 16 = 126
    forest.query_subtree_sum(1, 0);  // 答え 3: 辺 0-1 を外した 0 側 {0, 2, 5} は 1 + 4 + 32 = 37

    forest.cut(1, 4);                // 辺 1-4 を、辺 4-5 に張り替える
    forest.link(4, 5);
    forest.query_subtree_sum(2, 5);  // 答え 4: 辺 2-5 を外した 5 側 {4, 5} は 16 + 32 = 48

    forest.cut(0, 1);                // 辺 0-1 を外す。成分は {1, 3} と {0, 2, 4, 5}
    forest.query_sum(1);             // 答え 5: 2 + 108 = 110
    int last = forest.query_sum(4);  // 答え 6: 1 + 4 + 16 + 32 = 53

    std::vector<long long> ans = forest.solve();
    // ans == {63, 26, 126, 37, 48, 110, 53}。問い合わせた順
    std::cout << ans[last] << '\n';  // 53

    // solve() は何度でも呼べる。操作を足してから呼び直すと、先の答えは変わらず、新しい答えが後ろに増える
    forest.link(0, 1);
    forest.query_sum(0);             // 答え 7: 辺 0-1 が戻って、全体 63 + 100 = 163
    std::cout << forest.solve().back() << '\n';  // 163
}
```

出力は次の 2 行です。

```
53
163
```

## 操作早見表

$n$ は頂点数です。$M$ は、$n$ と記録した操作の回数の和です（`query_subtree_sum` は `cut`、`query_sum`、`link` の 3 回と数えます）。下表の時間は、`T` のコピーと `+=` が定数時間であるとした値です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `OfflineDynamicForestSum<T>(values)` | 頂点 `values.size()` 個、初期値は `values`、辺なし | $O(n)$ |
| `reserve(q)` | 記録用の領域を先に確保する | $O(n+q)$ |
| `link(u, v)` | 辺 `u-v` を張る | 償却 $O(1)$ |
| `cut(u, v)` | 辺 `u-v` を外す | 償却 $O(1)$ |
| `add(v, x)` | 頂点 `v` の値に `x` を加える | 償却 $O(1)$ |
| `query_sum(v)` | `v` を含む成分の和を問い合わせる。問い合わせ番号を返す | 償却 $O(1)$ |
| `query_subtree_sum(p, v)` | 辺 `p-v` を外したときの `v` 側の和を問い合わせる。問い合わせ番号を返す | 償却 $O(1)$ |
| `solve()` | 全問い合わせの答えを、問い合わせ番号の順に並べて返す（`const`） | $O(M \log^2 (M+2))$ |

頂点数だけを渡すコンストラクタはありません。値を全て $0$ から始めるなら、`std::vector<long long>(n)` のように、$0$ で埋めた `std::vector` を渡します。

## 仕様

```cpp
template<class T>
class OfflineDynamicForestSum {
public:
    explicit OfflineDynamicForestSum(std::vector<T> values);
    void reserve(int q);

    void link(int u, int v);
    void cut(int u, int v);
    void add(int v, const T& x);

    int query_sum(int v);
    int query_subtree_sum(int p, int v);

    std::vector<T> solve() const;
};
```

### 時刻の考え方

操作は、それより**後に**記録した問い合わせにだけ影響します。二つの問い合わせの間に記録した操作は、全て済んだ状態が次の問い合わせに反映されます。

- 最後の問い合わせより後の操作は、どの答えにも影響しません。
- 問い合わせをはさまずに `link` してから `cut` した辺は、何にも影響しません。
- `reserve(q)` は、辺の操作 $n+2q$ 件、`add` と問い合わせ各 $q$ 件の領域を先に確保するだけです。超えて記録しても、領域は自動で広がります。

### 辺

- 辺は向きのない頂点の組 `{u, v}` です。`cut(v, u)` で、`link(u, v)` した辺を外せます。同じ辺を何度でも `link` と `cut` できます。
- 呼び出し側が、どの問い合わせの時点でも辺が**森**になるように操作を記録します。具体的には次を守ります。
    - `link(u, v)` は、`u` と `v` が別の木にあるときだけ呼ぶ。閉路も多重辺も作れない。
    - `cut(u, v)` は、その辺が存在するときだけ呼ぶ。
    - `u != v`、頂点番号は $0 \le u, v < n$。
- 辺の張り替えは、`cut` してから `link` する順に書くと、途中も森になります。

### 加算

`add(v, x)` は、以降の問い合わせで頂点 `v` の値が `x` だけ大きくなるようにします。加算は累積し、代入はありません。値を置き換えたいときは、呼び出し側が今の値を覚えておき、差を足します。

### 問い合わせ

| 関数 | 答え |
| --- | --- |
| `query_sum(v)` | その時点で `v` を含む連結成分の全頂点の値の和（初期値と、それまでの `add` の合計） |
| `query_subtree_sum(p, v)` | 辺 `p-v` を外したときの、`v` を含む側の連結成分の和。`p` を根とした `v` の部分木の和に等しい |

- `query_subtree_sum(p, v)` は、辺 `p-v` が存在するときだけ呼びます。内部では `cut(p, v)`、`query_sum(v)`、`link(p, v)` の順に記録するので、問い合わせの後も辺は元のまま残ります。
- `p` と `v` の順に注意してください。答えは `v` 側の和で、`p` 側ではありません。`p` 側の和が欲しいときは `query_subtree_sum(v, p)` です。
- 問い合わせ番号は $0$ から数えた記録順で、`query_subtree_sum` も 1 件と数えます。`solve()` の戻り値の同じ添字に答えが入ります。

### `solve`

- `const` で、何度でも呼べます。呼ぶたびに最初から計算し直し、記録済みの全問い合わせの答えを返します。1 回ごとに同じだけ時間がかかります。問い合わせが 1 つもなければ、空の `std::vector` を返します。
- 途中で呼んだ後に操作を足しても、先の問い合わせの答えは変わりません。ただし `T` が浮動小数点数のときは、足し算の順序が変わるので、丸め誤差が変わることがあります。

## 計算量と注意点

- $M$ は、頂点数 $n$ と、記録した操作の回数（`link`、`cut`、`add`、問い合わせ。`query_subtree_sum` は 3 回）の和です。`solve()` の時間は、保守的に見積もって $O(M \log^2 (M+2))$ です。Union-Find は番号順の連結と経路圧縮だけ（ランクやサイズは使わない）なので、操作 1 回あたり償却 $O(\log (M+2))$ を見込んだ上界です。空間と作業領域は $O(M)$ です。
- `T` に求める条件は次のとおりです。
    - コピーでき、デフォルト構築でき、`+=` が使える。
    - `+=` は結合的で可換。減算、単位元、比較は使わない。
    - コピーと `+=` は定数時間と仮定する。
- 桁あふれの検出も補正もありません。符号付き整数の桁あふれは未定義動作です。内部の値は、初期値と `add` の値の一部を足した和です。引き算はしないので、全ての初期値と `add` の値の**絶対値の総和**が `T` に収まれば安全です。答えが収まっているだけでは足りません。正の値の和を先に作ってから負の値で打ち消す場合、途中の和は答えより大きくなりえます。`ModInt` のように mod を取る型を `T` にすれば、桁あふれは起きません（[ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html)）。
- 頂点数と、記録する操作の件数（辺の操作、`add`、問い合わせの各件数）は、`int` に収まる範囲で使います。検査はしません。
- 頂点番号の範囲と `u != v` は `assert` で検査します（`NDEBUG` では検査しません）。辺が存在するか、閉路を作らないかは、呼び出し側が保証します。違反した入力は、`solve()` の `assert` に掛かることもありますが、それを当てにしないでください。

## アルゴリズム

問い合わせ番号を時刻とみなして、時間軸を分割します。

1. 同じ辺の `link` と `cut` を突き合わせ、辺ごとに「存在する問い合わせ番号の区間」を求める。`add` は、その時刻以降の問い合わせに効く。
2. 問い合わせ番号の区間 $[l, r)$ を、中点 $m$ で $[l, m)$ と $[m, r)$ に分けて再帰する。区間に入るとき、その区間の全域で存在する辺を縮約した森を持つ。縮約した頂点は、まとめた頂点の値の和を持つ。
3. 左の子 $[l, m)$ では、$[l, m)$ の全域で存在するが、$[l, r)$ では途中で消える辺を縮約する。右の子 $[m, r)$ では、$m$ までに加わり、$r$ まで残る辺を縮約し、$(l, m]$ の `add` を反映する。縮約は、番号の小さい頂点を根にする Union-Find で行う。親の番号が必ず小さいので、番号順に 1 回走査するだけで、頂点の振り直しと和の集計ができる。
4. 子に渡す前の未参照成分の除去は、葉以外で、縮約後の成分数が参照数の上界を超えるときだけ行う。参照数の上界は、子に残る区間の問い合わせ・加算・辺の端点の参照回数から数えた値（実装では $\text{prefix}(r)-\text{prefix}(l+1)+1$）。超えたときは、参照される成分だけを残して振り直す。超えなければ、除去せずそのまま渡す。
5. 長さ 1 の区間（葉）では、問い合わせの頂点の値がそのまま答えになる。

区間 $[l, r)$ の分割で子に残る重みは、次の和です。

- $[l, r)$ の内部の境界 $l < t < r$ の件数 $(r-l-1)$
- その内部の境界での辺の出入り（`link` と `cut`）の件数の 2 倍
- その内部の境界での `add` の件数

分割位置は、左右どちらの子に残る重みも、親の重みの 3/4 以下になるように選びます。中点で満たせないときは、二分探索で位置をずらします。特定の時刻に大量の操作が集中しても、再帰の深さは $O(\log M)$ です。各深さで扱う量は合計 $O(M)$ なので、全体は上の計算量になります。

オンライン版の `LinkCutTreeGroup` は、部分木の和に逆元を使います。このページの型は、辺を一度外して問い合わせ、戻す形（`query_subtree_sum`）で、逆元なしに同じ値を求めます。

## Verify

- Library Checker [Dynamic Tree Vertex Add Subtree Sum](https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_subtree_sum): `tests/verify/offline_dynamic_tree/dynamic_tree_vertex_add_subtree_sum.test.cpp`。初期の辺を `link`、辺の張り替えを `cut` と `link`、加算を `add` で記録します。入力 `2 u v` は `query_subtree_sum(v, u)`（`u` 側の和）で記録し、最後に `solve()` の答えを順に出力します。
- 単体テスト: `tests/offline_dynamic_tree.cpp`。頂点数 $1, 2, 7, 73, 512$ のランダムな木と、長い鎖を含む頂点数 $8192, 9216$ の木で、辺の張り替え、`add`、`query_sum`、両向きの `query_subtree_sum` を、`LinkCutTreeGroup` の `component_prod` と `subtree_prod` に比べます。問い合わせのない `solve()` が空になること、途中と最後の `solve()` の再実行も確認します。ほかに、孤立点が多い状態から長い鎖を張り、向きを逆にして全て `cut` する列で、負の加算を含む答えを確認します。
