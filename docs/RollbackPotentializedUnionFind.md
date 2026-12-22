---
title: RollbackPotentializedUnionFind
documentation_of: //DataStructure/RollbackPotentializedUnionFind.hpp
---

## 概要

各頂点にポテンシャル $p(v)$ があり、「$u$ と $v$ の差は $d$」という関係を足していくと、つながった二頂点の差を求められる重み付き Union-Find です。この版は更新を巻き戻せます。差は `diff(u, v)`、関係の追加は `merge`・`try_merge`・`add_constraint`、巻き戻しは `undo()` と `rollback(t)` で行います。オフラインで DFS しながら辺を足しては戻る問題に向きます。

頂点は 0-indexed です。$p(v)$ の値そのものは求めず、差だけを扱います。`diff(u, v)` は $p(v)^{-1}p(u)$（加法群なら $p(u)-p(v)$）で、`merge(u, v, d)` は `diff(u, v) = d`、つまり $p(u)=p(v)\cdot d$ という関係を足します。更新は結果によらず 1 手と数え、履歴に残すのは成分を結合した更新だけです。

経路圧縮をしないので、照会は最悪 $O(\log (n+1))$ 時間、更新は履歴への追加を含めて償却 $O(\log (n+1))$ 時間です。巻き戻しが要らなければ、償却 $O(\alpha(n))$ の [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) を使ってください。他のヘッダーとの使い分けは「関連ヘッダー」にまとめています。

## 使用例

関係を足し、矛盾する関係と成り立っている関係を試してから、巻き戻して別の関係を足す例です。

```cpp
#include "DataStructure/RollbackPotentializedUnionFind.hpp"
#include <iostream>

int main() {
    // p(u) - p(v) = d の形の関係を扱う（PotentialAdditiveGroup<> は long long の加法群）
    RollbackPotentializedUnionFind<PotentialAdditiveGroup<>> uf(4);

    uf.merge(1, 0, 4);                 // p(1) - p(0) = 4（時刻 1）
    const auto t = uf.snapshot();      // 時刻 1 を控える
    uf.merge(2, 1, 3);                 // p(2) - p(1) = 3（時刻 2）
    std::cout << uf.diff(2, 0) << '\n';                  // 7

    // 結合にならない更新も 1 手と数える
    std::cout << uf.add_constraint(2, 0, 100) << '\n';   // 0（差 7 と矛盾するので棄却。時刻 3）
    auto r = uf.try_merge(2, 0, 7);                      // すでに成り立っている（時刻 4）
    std::cout << (r == PotentialMergeResult::already_satisfied) << '\n';  // 1
    std::cout << uf.snapshot() << '\n';                  // 4

    uf.undo();                         // 時刻 3。直前の try_merge を取り消す
    uf.rollback(t);                    // 時刻 1。merge(2, 1, 3) まで取り消す
    std::cout << uf.component_count() << '\n';           // 3（頂点 0 と 1 が同じ成分）
    std::cout << uf.try_diff(2, 0).has_value() << '\n';  // 0（未連結）

    uf.merge(2, 0, 10);                // 取り消した枝とは別の関係を足す
    std::cout << uf.diff(2, 1) << '\n';                  // 6
}
```

リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。出力は上のコメントのとおり、7、0、1、4、3、0、6 の 7 行になります。

## クエリの選び方

| やりたいこと | 使うもの |
| --- | --- |
| 関係を足す。すでにつながっている二頂点なら無視してよい | `merge(u, v, d)`。結合したときだけ `true` |
| 足した結果を 3 通りに区別する | `try_merge(u, v, d)`。`PotentialMergeResult` を返す |
| 矛盾する関係だけを棄却する | `add_constraint(u, v, d)`。矛盾なら `false`、それ以外は `true` |
| 足さずに、矛盾しないかだけ調べる | `consistent(u, v, d)`。未連結なら常に `true` |
| つながっているか | `same(u, v)` |
| つながっているか分からない二頂点の差 | `try_diff(u, v)`。未連結なら `std::nullopt` |
| つながっていると分かっている二頂点の差 | `diff(u, v)` |
| 更新を 1 手戻す | `undo()` |
| 時刻 `t` の状態に戻す | `snapshot()` で `t` を控え、あとで `rollback(t)` |

`try_merge` が返す `PotentialMergeResult` は次の 3 値です。`RollbackPotentializedUnionFind<Group>::MergeResult` はこの型の別名です。

- `merged`: 異なる成分を結合した。
- `already_satisfied`: すでに同じ成分で、差も `d` に等しい。構造は変わらない。
- `contradiction`: すでに同じ成分で、差が `d` と異なる。構造は変わらない。

## テンプレート引数

`RollbackPotentializedUnionFind<Group>` の `Group` は、次を持つ群です。

| 名前 | 内容 |
| --- | --- |
| `Group::S` | 要素の型。コピーできること |
| `Group::e()` | 単位元 |
| `Group::op(a, b)` | 積 $ab$。結合的であればよく、可換でなくても構いません |
| `Group::inv(a)` | $a$ の逆元 |

`Potentialized_UnionFind.hpp` に、加法群の `PotentialAdditiveGroup<T>`（`T` の既定は `long long`）と XOR の `PotentialXorGroup<T>`（既定は `int`）があり、このヘッダーが読み込みます。`WeightedUnionFind` のような別名はこの版にはないので、`RollbackPotentializedUnionFind<PotentialAdditiveGroup<>>` のように書きます。非可換な群の定義例は、`tests/potentialized_history.cpp` の `Permutation` にあります。

## API 早見表

$n$ を頂点数、群の演算を $O(1)$ とします。`reset` の $m$ は更新前の頂点数です。時間は最悪計算量ですが、`merge`・`try_merge`・`add_constraint` は履歴への追加を含むので償却計算量です。照会はすべて `const` です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `RollbackPotentializedUnionFind<Group> uf(n)` | $n\ge0$ 個の単独頂点で作る。`n` の既定は $0$。時刻は $0$ | $O(n+1)$ |
| `reset(n)` | $n$ 個の単独頂点に作り直す。履歴も時刻も消える。`n` が負なら `std::length_error` | $O(m+n+1)$ |
| `root(v)`、`leader(v)` | `v` の成分の代表元 | $O(\log (n+1))$ |
| `find(v)` | `std::pair<int, S>`。代表元 `r` と、`r` からの重み $p(r)^{-1}p(v)$ | $O(\log (n+1))$ |
| `weight(v)`、`potential(v)` | `find(v).second` | $O(\log (n+1))$ |
| `same(u, v)` | 同じ成分か | $O(\log (n+1))$ |
| `size(v)` | `v` の成分の頂点数 | $O(\log (n+1))$ |
| `component_count()` | 成分の数 | $O(1)$ |
| `diff(u, v)`、`weight(u, v)` | $p(v)^{-1}p(u)$。同じ成分が前提 | $O(\log (n+1))$ |
| `try_diff(u, v)` | `std::optional<S>`。未連結なら `std::nullopt` | $O(\log (n+1))$ |
| `consistent(u, v, d)` | `diff(u, v) = d` を足して矛盾しないか。未連結なら `true` | $O(\log (n+1))$ |
| `merge(u, v, d)` | `bool`。結合したときだけ `true`。同じ成分なら `d` を見ずに `false` | 償却 $O(\log (n+1))$ |
| `try_merge(u, v, d)` | `PotentialMergeResult` | 償却 $O(\log (n+1))$ |
| `add_constraint(u, v, d)` | `bool`。矛盾のときだけ `false` | 償却 $O(\log (n+1))$ |
| `snapshot()` | `std::size_t`。現在の時刻（更新の回数） | $O(1)$ |
| `undo()` | `bool`。更新 1 手分を戻す。時刻が $0$ なら何もせず `false` | $O(1)$ |
| `rollback(t)` | 時刻 `t` の状態に戻す。`t <= snapshot()` が前提 | $O(1+k)$。$k$ は取り消す結合の数（$0$ を含む） |

## 時刻と巻き戻し

- `snapshot()` は現在の時刻、つまり更新の回数を返します。構築直後と `reset` 直後は $0$ です。
- `merge`・`try_merge`・`add_constraint` は、結果にかかわらず呼ぶたびに時刻が 1 進みます。すでにつながっている二頂点への辺（重複辺）や、矛盾して棄却された関係も 1 手です。`diff`・`consistent` などの照会は時刻を進めません。
- 履歴に積むのは、成分を結合した更新だけです。結合しなかった更新を巻き戻しても、時刻が戻るだけで構造は変わりません。
- `undo()` は更新 1 手分を戻して `true` を返します。時刻が $0$ なら何もせず `false` です。更新を 1 回呼ぶたびに、結果によらず `undo()` を 1 回呼べば元に戻ります。
- `rollback(t)` は時刻 `t` の状態に戻します。`t` は `snapshot()` 以下でなければならず、等しければ何もしません。
- `snapshot()` の値は更新の回数にすぎず、状態の控えではありません。時刻 $t$ を控えたあとで $t$ より前へ巻き戻して更新し直すと、同じ値が別の状態を指します。そのような古い値で `rollback` してはいけません。

DFS では、辺を足す前に `auto t = uf.snapshot();` で時刻を控え、子の処理が終わったら `uf.rollback(t);` を呼びます。更新が 1 回なら `uf.undo();` でも同じです。

## 制約・計算量・注意点

### 制約

- 頂点番号は $[0,n)$ に属する必要があります。範囲外は検査せず、未定義動作です。
- `diff(u, v)`・`weight(u, v)` は同じ成分が前提で、`assert` で検査します（`NDEBUG` では無効で、意味のない値を返します）。つながっているか分からないときは `try_diff` を使います。
- `rollback(t)` の `t <= snapshot()` も `assert` で検査します。
- `Group::op` は結合的、`Group::e()` は単位元、`Group::inv` は逆元とします。可換でなくても構いません。
- `try_merge`・`add_constraint`・`consistent` は `S` の `==` を使います。`merge` は使いません。浮動小数点数の `==` は厳密な比較なので、矛盾の判定には整数や mod の群を使ってください。
- 整数型の `PotentialAdditiveGroup<T>` は、途中の和を符号なしで計算するので、符号付きオーバーフローの未定義動作は起きません。最終的な差が `T` の範囲を超えると、`T` が $w$ ビットの標準の整数型なら結果は $2^w$ を法とした値になります（符号付き型では GCC/Clang の通常の環境での動作で、範囲外の値の符号付き型への変換は C++17 では処理系定義です）。

### 注意点

- `merge` は、すでに同じ成分なら `d` を調べずに `false` を返します。矛盾を見つけたいときは `try_merge` か `add_constraint` を使います。
- `u == v` も同じ成分として扱います。`try_merge(v, v, d)` は、`d` が単位元なら `already_satisfied`、そうでなければ `contradiction` です。
- `merge(u, v, d)` と `merge(v, u, d)` は、一般には別の関係です。`d` が自身の逆元なら同じ関係で、XOR 群では常にそうです。`merge(u, v, d)` と同じ関係は `merge(v, u, Group::inv(d))` です。
- 結合は、小さい成分の根を大きい成分の根の子にします。同じ大きさなら `u` 側の根が `v` 側の根の子です。
- `weight(v)`（`potential(v)`、`find(v).second`）は代表元を基準にした値で、結合や巻き戻しで代表元が変わると値も変わります。頂点間の差は `diff` で求めてください。
- 矛盾を成分に記録して、あとから問い合わせる機能はありません。`add_constraint` が `false` を返した時点で処理してください。

### 計算量と仕組み

サイズで併合し、経路圧縮はしません。木の高さは $O(\log (n+1))$ なので、照会は上の表のとおり最悪 $O(\log (n+1))$ 時間です。更新はこれに履歴の `push_back`（償却 $O(1)$）が加わるので、償却 $O(\log (n+1))$ 時間です。根でない頂点は親との差 $p(\mathrm{parent})^{-1}p(v)$ を持ち、`find` は根までの差を、根に近い辺ほど左に置いて掛け合わせます。

結合のたびに、子になった根・結合前のサイズ・時刻を履歴に積みます。`rollback(t)` は時刻が `t` より新しい履歴を新しい順に取り出し、親とサイズを元に戻します。根になった頂点が持つ差は参照されないので、復元は不要です。履歴は結合 1 回につき 1 件で、同時に高々 $n$ 件なので、使用中の空間は $O(n)$ です。結合にならなかった更新は履歴を使いません。

構築は $O(n+1)$ 時間です。`reset(n)` は、更新前の頂点数を $m$ として、旧要素の破棄を含む上界が $O(m+n+1)$ 時間です。`std::vector` の容量は縮小しても解放されるとは限らないので、`reset` で頂点数を減らしても、保持するメモリは過去最大の頂点数に依存することがあります。

## 関連ヘッダー

| ヘッダー | 使う場面 |
| --- | --- |
| [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) | 巻き戻しが要らないとき。経路圧縮で速く、`groups` などの列挙、`WeightedUnionFind` などの別名、矛盾を成分に記録する `TrackingPotentializedUnionFind` がある |
| [PartiallyPersistentPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentPotentializedUnionFind.hpp.html) | 更新は最新版だけでよく、過去の時刻 `t` の状態を `diff(u, v, t)` などで照会したいとき。巻き戻しや枝分かれはできない。時刻の数え方はこの版と同じ |
| [BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) | 辺を足しながら二部グラフか判定したいとき。巻き戻しはできない |
| [PotentializedUnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/PotentializedUnionFindWithData.hpp.html) | 成分ごとの値を集約したいとき。巻き戻しはできない |

## Verify

- [Library Checker Persistent Unionfind](https://judge.yosupo.jp/problem/persistent_unionfind)（`tests/verify/potentialized_unionfind/rollback.test.cpp`）: 各クエリが指す親の版を頂点とする木を DFS します。版に入るときに `merge(u, v, u - v)` で辺を足し、子孫を処理したあとに `undo()` を 1 回呼びます。すでにつながっている辺でも更新は 1 手なので、`undo()` の回数は変わりません。連結判定は、$p(v)=v$ として `try_diff(u, v) == u - v` で行い、復元した差も確かめています。

`tests/potentialized_history.cpp` は、置換群（非可換）で更新・`undo`・`rollback` を乱数で繰り返し、制約グラフを BFS して求めた差と照合するテストです。
