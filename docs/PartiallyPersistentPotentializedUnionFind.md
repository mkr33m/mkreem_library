---
title: PartiallyPersistentPotentializedUnionFind
documentation_of: //DataStructure/PartiallyPersistentPotentializedUnionFind.hpp
---

## 概要

制約 $p(u)-p(v)=d$ を 1 つずつ加えながら、過去の任意の時点について、連結かどうか、二頂点の差 $p(u)-p(v)$、成分のサイズ、成分数を求められるポテンシャル付き Union-Find です（部分永続）。過去の状態は読み取り専用で、更新できるのは最新の状態だけです。

更新の通し番号が時刻になります。時刻 $t$ は「$t$ 回目の更新の直後」で、時刻 $0$ は全頂点が互いにつながっていない初期状態です。時刻を指定できる照会は、末尾に時刻 `t` を付けるとその時点を、付けないと最新の状態を調べます。`first_connected(u, v)` は時刻を取らず、二頂点が何回目の更新で初めてつながったかを返します。

| 求めたいこと | 使うもの |
| --- | --- |
| 最新の状態だけでよい（矛盾を成分に記録する `TrackingPotentializedUnionFind` も同じヘッダーにある） | [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html)。経路圧縮があり、償却 $O(\alpha(n))$ |
| 更新を続けながら、過去の時刻の状態を照会する | このヘッダー |
| 更新を取り消し、その時点から別の更新を試す | [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html) |
| 辺を加えながら二部グラフかを判定し、色を求める | [BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) |
| 成分ごとの値（和・個数・最小値など）を集約する | [PotentializedUnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/PotentializedUnionFindWithData.hpp.html) |

## 使用例

```cpp
#include "DataStructure/PartiallyPersistentPotentializedUnionFind.hpp"
#include <cstddef>
#include <iostream>

int main() {
    // 加算群のポテンシャル。頂点は 0..3 で、時刻 0 では全頂点がつながっていない
    PartiallyPersistentPotentializedUnionFind<PotentialAdditiveGroup<>> uf(4);

    uf.merge(1, 0, 4);                       // 時刻 1: p(1) - p(0) = 4 で結合する
    bool dup = uf.add_constraint(0, 1, -4);  // 時刻 2: すでに成り立つので true。状態は変わらない
    bool bad = uf.add_constraint(0, 1, 4);   // 時刻 3: 矛盾なので false。状態は変わらない
    uf.merge(2, 1, 3);                       // 時刻 4: p(2) - p(1) = 3 で結合する
    std::cout << dup << ' ' << bad << ' ' << uf.time() << '\n';

    // 過去の状態は、時刻 t を渡して照会する
    for (std::size_t t = 0; t <= uf.time(); ++t) {
        std::cout << "t=" << t << " size(0)=" << uf.size(0, t)
                  << " components=" << uf.component_count(t) << " diff(2,0)=";
        if (auto d = uf.try_diff(2, 0, t)) std::cout << *d;
        else std::cout << "none";
        std::cout << '\n';
    }

    // 頂点 2 と 0 が初めてつながった時刻と、そのときの差
    if (auto t = uf.first_connected(2, 0)) std::cout << *t << ' ' << uf.diff(2, 0, *t) << '\n';
}
```

結果です。

```text
1 0 4
t=0 size(0)=1 components=4 diff(2,0)=none
t=1 size(0)=2 components=3 diff(2,0)=none
t=2 size(0)=2 components=3 diff(2,0)=none
t=3 size(0)=2 components=3 diff(2,0)=none
t=4 size(0)=3 components=2 diff(2,0)=7
4 7
```

1 行目は、時刻 2 と 3 の `add_constraint` の戻り値と、最後の `time()` です。時刻 2 と 3 は結合しない更新ですが、時刻は進みます。状態は変わらないので、時刻 1 から 3 までの `size` と `components` は同じです。頂点 2 は時刻 4 でつながるため、`try_diff(2, 0, t)` は時刻 3 まで `nullopt`、時刻 4 で $p(2)-p(0)=7$ を返します。

## 規約

- 頂点は 0-indexed で、$0\le v<n$ です。
- テンプレート引数 `Group` は、要素の型 `Group::S` と、静的関数 `e()`（単位元）、`op(a, b)`（結合的な演算。群の積 $ab$）、`inv(a)`（逆元）を持ちます。可換でなくても使えます。加法群 `PotentialAdditiveGroup<T>`（`T` の既定は `long long`）と XOR 群 `PotentialXorGroup<T>`（既定は `int`）は、このヘッダーが読み込む [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) にあります。`atcoder::modint998244353` なども `PotentialAdditiveGroup` に渡せます。
- 頂点 $v$ のポテンシャルを $p(v)$ とします。`merge(u, v, d)` などが加える制約は $p(v)^{-1}p(u)=d$、つまり $p(u)=p(v)\,d$ です（`d` は右から掛けます）。加法群では $p(u)-p(v)=d$ です。
- `diff(u, v)` は $p(v)^{-1}p(u)$ を返します。加法群では $p(u)-p(v)$ です。
- 根からの重み（`find(v).second`、`weight(v)`、`potential(v)`）は $p(\operatorname{root}(v))^{-1}p(v)$ です。加法群では $p(v)-p(\operatorname{root}(v))$ です。根は結合で変わるため、時刻をまたいで比べる値には `diff` を使います。
- `S` の `==` を使うのは `try_merge`、`add_constraint`、`consistent` だけで、同じ成分の二頂点について $p(v)^{-1}p(u)$ と `d` を比べます。`merge`、`diff`、`try_diff` などは使いません。

## 時刻の扱い

- 更新は `merge`、`try_merge`、`add_constraint` です。結果にかかわらず、1 回呼ぶごとに `time()` が 1 増えます。すでに成り立つ制約でも、矛盾して棄却される制約でも、`merge` が `false` を返す場合でも同じです。
- 状態が変わるのは結合に成功した（`merged` になった）更新だけで、内部に記録されるのもその更新だけです。重複や矛盾の更新は時刻が進むだけで、直前の時刻と同じ状態になります。
- 過去の時刻から枝分かれして更新することはできません。取り消して別の更新を試すなら [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html) を使います。
- 一度つながった二頂点の差は、以後の更新で変わりません。`try_diff(u, v, t)` は、つながる前の時刻なら `nullopt`、つながった後の時刻なら最新の `diff(u, v)` と同じ値です。
- `reset(n)` は履歴をすべて捨て、時刻を $0$ に戻します。

## クエリの選び方

更新は 3 種類あり、結果の表し方が違います。矛盾した制約は、どの更新でも状態に反映されず、時刻だけが進みます。`consistent` は更新ではなく照会なので、`time()` を進めません。

| 状況 | `merge` | `try_merge` | `add_constraint` | `consistent` |
| --- | --- | --- | --- | --- |
| 別の成分どうし。結合する | `true` | `merged` | `true` | `true` |
| 同じ成分で、差がすでに `d` | `false` | `already_satisfied` | `true` | `true` |
| 同じ成分で、差が `d` と異なる | `false` | `contradiction` | `false` | `false` |

- `merge` は結合したかどうかだけを返します。同じ成分なら、`d` が矛盾していても調べずに `false` です。
- `try_merge` は、結合・すでに成立・矛盾を `PotentialMergeResult` の 3 値で区別します。
- `add_constraint` は、矛盾のときだけ `false` を返します。

照会は次のように選びます。

| 知りたいこと | 使うもの |
| --- | --- |
| 時刻 $t$ に連結か | `same(u, v, t)` |
| 時刻 $t$ の差。連結かどうか分からない | `try_diff(u, v, t)`（未連結なら `std::nullopt`） |
| 時刻 $t$ の差。連結と分かっている | `diff(u, v, t)` |
| 初めてつながった時刻 | `first_connected(u, v)`（最新でも未連結なら `std::nullopt`） |
| 時刻 $t$ の成分のサイズ、成分数 | `size(v, t)`、`component_count(t)` |
| 時刻 $t$ の根と、根からの重み | `find(v, t)` |
| 時刻 $t$ の状態に制約 `d` を加えても矛盾しないか | `consistent(u, v, d, t)` |

クエリが「$i$ 回目の更新までの状態」で与えられるなら、更新を進める途中で `time()` を控えておき、あとから `t` として渡します。Verify の `partial.test.cpp` がこの形です。

## 操作早見表

角括弧の `t` は省略でき、省略すると最新の状態（`t = time()`）を調べます。`S` と `MergeResult`（`PotentialMergeResult` の別名）はメンバ型です。

| 操作 | 戻り値 | 内容 |
| --- | --- | --- |
| `PartiallyPersistentPotentializedUnionFind<Group> uf(n)` | なし | 頂点 $0,\dots,n-1$ が互いにつながっていない時刻 $0$ の状態を作る。`n` の既定値は $0$。`n < 0` は `std::length_error` |
| `reset(n)` | `void` | 履歴を捨てて同じ状態に作り直す。`n < 0` は `std::length_error` |
| `time()` | `std::size_t` | これまでの更新回数 |
| `merge(u, v, d)` | `bool` | 制約 $p(v)^{-1}p(u)=d$ を最新の状態に加える。結合したときだけ `true` |
| `try_merge(u, v, d)` | `PotentialMergeResult` | 同じ更新。`merged`、`already_satisfied`、`contradiction` のいずれか |
| `add_constraint(u, v, d)` | `bool` | 同じ更新。矛盾のときだけ `false` |
| `root(v[, t])`、`leader(v[, t])` | `int` | 根（代表元） |
| `find(v[, t])` | `std::pair<int, S>` | `{根, 根からの重み}` |
| `same(u, v[, t])` | `bool` | 同じ成分か |
| `size(v[, t])` | `int` | `v` を含む成分の頂点数 |
| `component_count([t])` | `int` | 成分数（孤立した頂点も数える） |
| `weight_at(v, t)`、`weight(v)`、`potential(v[, t])` | `S` | 根からの重み |
| `diff(u, v[, t])` | `S` | $p(v)^{-1}p(u)$。連結が前提 |
| `weight(u, v)` | `S` | `diff(u, v)` と同じ。最新の状態のみ |
| `try_diff(u, v[, t])` | `std::optional<S>` | `diff` と同じ値。未連結なら `std::nullopt` |
| `consistent(u, v, d[, t])` | `bool` | 未連結、または差が `d` なら `true`。更新ではない |
| `first_connected(u, v)` | `std::optional<std::size_t>` | `same(u, v, t)` が真になる最小の `t`。最新でも未連結なら `std::nullopt`。`u == v` なら $0$ |

## 制約・計算量

- 頂点は $0\le v<n$ で、範囲外は検査しません。
- 照会する時刻 `t` は、$0$ 以上 `time()` 以下です。範囲外は `assert` で検出し、`NDEBUG` では検査しません。
- `diff(u, v[, t])` は、その時刻に二頂点が連結であることが前提です。連結でないと `assert` が失敗し、`NDEBUG` では意味のない値を返します。連結かどうか分からないときは `try_diff` か `same` を使います。

$n$ を頂点数、$m$ を `reset` 前の頂点数、群の演算を $O(1)$ とします。

| 操作 | 時間 |
| --- | --- |
| 構築 | $O(n+1)$ |
| `reset(n)` | $O(m+n+1)$（旧要素の破棄を含む上界） |
| `merge`、`try_merge`、`add_constraint` | 償却 $O(\log(n+1))$ |
| `root`、`find`、`same`、`size`、`weight_at`、`diff`、`try_diff`、`consistent`、`first_connected`、`component_count(t)` | $O(\log(n+1))$ |
| `time()`、`component_count()` | $O(1)$ |

空間は $O(n)$ で、更新回数には依存しません。記録されるのは結合に成功した更新だけで、高々 $n-1$ 個だからです。根ごとのサイズ履歴も、結合 1 回につき 1 件と、2 回以上成長した根ごとの初回の 1 件だけなので、全体で $O(n)$ です。ただし `std::vector` の容量は縮小で解放されるとは限らないため、`reset` で頂点数を減らしても、保持される領域は過去に作った最大の頂点数に依存することがあります。

経路圧縮をしないため、照会は 1 回ごとに $O(\log(n+1))$ かかります。履歴が要らないなら、償却 $O(\alpha(n))$ の [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) を使います。

## 注意点

- 時刻 $t$ の根からの重みは、`weight_at(v, t)` か `potential(v, t)` で求めます。`weight(v, t)` もコンパイルできますが、`weight(a, b)`（`diff(a, b)` と同じ。最新の状態のみ）の呼び出しになり、`t` は頂点番号として扱われます。`t` が頂点の範囲外であるか、二頂点が最新の状態で連結でなければ前提違反です。そうでなければ、エラーにならず、時刻と関係のない差が返ります。
- 時刻 $t$ の成分の一覧（通常版の `groups`、`roots`、`potentials`）に当たる関数はありません。各頂点に `find(v, t)` を呼び、根ごとにまとめます。
- 照会はすべて `const` で、通常版のように経路圧縮で構造を書き換えることはありません。
- 整数型の `PotentialAdditiveGroup<T>` は通常版と共通で、符号付き整数も内部では符号なしの演算をします。途中の値が範囲を超えても、最終的な差が `T` に収まれば正しい値です。

## 仕組み

- 経路圧縮は過去の親を書き換えて履歴を壊すので行わず、サイズによる併合だけで木の深さを $O(\log n)$ に抑えます。
- 頂点が別の頂点の子になるのは高々 1 回で、そのときの親と辺の重みは書き換わりません。そこで各頂点に、子になった時刻を 1 つだけ持たせます。
- 時刻を指定しない照会は最新の状態を見るので、親配列の符号だけで根かどうかを判定し、結合時刻は読みません（根は負のサイズ、子は親の番号を持ちます）。
- 時刻 $t$ を指定する照会は、結合時刻が $t$ 以下の親辺だけをたどります。根へ向かうほど結合時刻は大きくなるので、これは最新の根までの経路の先頭部分です。
- 辺の重みは $p(\text{親})^{-1}p(\text{子})$ です。根からの重みは、根に近い辺から順に左から掛けた積 $p(\operatorname{root})^{-1}p(v)$ で、非可換群でも `diff(u, v)` は $p(v)^{-1}p(u)$ になります。
- 成分数は、結合に成功した時刻の昇順の列から、$t$ 以下の個数を二分探索で求めて $n$ から引きます。
- 成分のサイズは、時刻 $t$ の根を求めてから、その根の成長履歴を引きます。履歴は次のように持ち、成長のたびに全頂点分をコピーすることはありません。
  - 一度も成長していない根のサイズは 1 です。
  - 初めて成長した根は、必ず単独頂点どうしの結合でサイズ 2 になります。専用の履歴は作らず、その結合が何番目に成功したかだけを覚え、成功した結合の時刻の列から時刻を復元します。
  - 2 回目に成長するとき、その根の履歴（結合時刻, 結合後のサイズ）を作り、以後は成長のたびに追記します。時刻 $t$ 以下で最後の記録を二分探索で引きます。
- `first_connected(u, v)` は、二頂点から根へ向かう辺を、結合時刻の小さいほうから順にたどって合流させます。最後に使った辺の時刻が答えです。二つとも根に着いても一致しなければ `nullopt` です。

## Verify

- [Library Checker Unionfind with Potential](https://judge.yosupo.jp/problem/unionfind_with_potential): `tests/verify/potentialized_unionfind/partial.test.cpp`。`PotentialAdditiveGroup<atcoder::modint998244353>` を使い、更新は `add_constraint` で最新の状態に加えます。差を聞くクエリは、その時点の `time()` を控えておき、すべての更新のあとに `try_diff(u, v, t)` で答えます。
- `tests/perf_PartiallyPersistentPotentializedUnionFind.cpp`: 引数なしで、重複・矛盾する更新を含む小さな入力について、全時刻の `find`、`size`、`component_count` と最新の状態の照会を素朴な計算と突き合わせます。`--check` と `--bench` は、頂点数 $2^{17}$ の `random`、`balanced`、`star` で同じ入力を使い、構築、最新の状態の照会、時刻指定の照会に分けてチェックサムと時間を出力します（`--bench` だけが時間を出力します）。
- `tests/potentialized_history.cpp`: 非可換群（4 要素の置換）で、3 種類の更新、全時刻の照会、`first_connected` を、制約グラフの幅優先探索による素朴な計算と突き合わせています。
