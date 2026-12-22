---
title: Potentialized_UnionFind
documentation_of: //DataStructure/Potentialized_UnionFind.hpp
---

## 概要

各頂点に未知の値（ポテンシャル）$p(v)$ があるとして、「$p(u)$ と $p(v)$ の差は $d$」という関係を追加しながら、同じ連結成分にある二頂点の差を求めます（重み付き Union-Find）。値は整数に限らず、群の要素なら扱えます。差は加法なら $p(u)-p(v)$、一般の群では $p(v)^{-1}p(u)$ で、これを `diff(u, v)` と呼びます。

- 関係の追加は `merge`、矛盾する関係を棄却するなら `add_constraint`、新規・成立済み・矛盾を区別するなら `try_merge` を使います。
- 差の取得は、同じ成分と分かっていれば `diff`、分からなければ `try_diff` を使います。
- 頂点は 0-indexed です。C++17 以上が必要です。

## 使用例

```cpp
#include "DataStructure/Potentialized_UnionFind.hpp"
#include <iostream>

int main() {
    WeightedUnionFind<long long> uf(5);  // 頂点 0..4 のポテンシャル p(0), ..., p(4) は未知
    uf.merge(1, 0, 4);                   // p(1) - p(0) = 4
    uf.merge(2, 1, 3);                   // p(2) - p(1) = 3

    std::cout << uf.diff(2, 0) << '\n';  // 7
    std::cout << uf.diff(0, 2) << '\n';  // -7
    if (auto d = uf.try_diff(3, 0)) {
        std::cout << *d << '\n';
    } else {
        std::cout << "unknown\n";        // 3 は 0 と別の成分
    }

    std::cout << std::boolalpha;
    std::cout << uf.consistent(2, 0, 8) << '\n';      // false: 差は 7 と決まっている
    std::cout << uf.add_constraint(2, 0, 7) << '\n';  // true: すでに成り立っている
    std::cout << uf.add_constraint(2, 0, 8) << '\n';  // false: 矛盾するので追加しない
    std::cout << uf.add_constraint(3, 2, 1) << '\n';  // true: p(3) - p(2) = 1 で結合する
    std::cout << uf.diff(3, 0) << '\n';               // 8
    std::cout << uf.merge(3, 0, 100) << '\n';         // false: 同じ成分なので何もしない
}
```

`std::cout` の行のコメントは、その行の出力です。`WeightedUnionFind<long long>` は、値の和で差を表す `Potentialized_UnionFind<PotentialAdditiveGroup<long long>>` の別名です。

## クエリの選び方

| やりたいこと | 使うもの |
| --- | --- |
| 関係を追加する。入力に矛盾はない | `merge`。結合したかを `bool` で返す |
| 関係を追加する。矛盾する入力は無視したい | `add_constraint`。`false` は矛盾したときだけで、成立済みなら `true` |
| 新規・成立済み・矛盾で処理を分けたい | `try_merge`。`PotentialMergeResult` を返す |
| 追加せずに、矛盾しないかだけ調べたい | `consistent` |
| 同じ成分と分かっている二頂点の差 | `diff` |
| 同じ成分かどうかも分からない二頂点の差 | `try_diff`。別の成分なら `std::nullopt` |
| 矛盾の有無を成分ごとに覚えておきたい | `TrackingPotentializedUnionFind` の `record_constraint`（後述） |

ほかのヘッダーとの使い分けは次のとおりです。

| やりたいこと | 使うヘッダー |
| --- | --- |
| ポテンシャルが要らない | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) |
| 更新を元に戻したい | [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html) |
| 過去の時点の連結性や差を調べたい | [PartiallyPersistentPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentPotentializedUnionFind.hpp.html) |
| 辺を足しながら二部グラフかを調べたい | [BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) |
| 成分ごとの値（大きさ、合計など）を持ちたい | [PotentializedUnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/PotentializedUnionFindWithData.hpp.html) |

## API 早見表

$N$ は頂点数、`d` は `S` の値です。

### 型と別名

すべて `Potentialized_UnionFind.hpp` に入っています。

| 名前 | 内容 |
| --- | --- |
| `Potentialized_UnionFind<Group>` | 本体。`Group` の条件は後述 |
| `PotentialMergeResult` | `try_merge` の戻り値。`merged`、`already_satisfied`、`contradiction` |
| `PotentialAdditiveGroup<T = long long>` | 加法群。`op` は和、`e` は $0$、`inv` は符号反転 |
| `PotentialXorGroup<T = int>` | XOR 群。`op` は `^`、`e` は $0$、`inv` は恒等 |
| `WeightedUnionFind<T = long long>` | `Potentialized_UnionFind<PotentialAdditiveGroup<T>>`。差の関係 $p(u)-p(v)=d$ を扱う |
| `XorUnionFind<T = int>` | `Potentialized_UnionFind<PotentialXorGroup<T>>`。XOR の関係 $p(u)\oplus p(v)=d$ を扱う |
| `ParityUnionFind` | `XorUnionFind<unsigned char>`。`d` が `1` なら偶奇が異なる、`0` なら同じ |
| `TrackingPotentializedUnionFind<Group>` | 矛盾を成分ごとに記録する版（後述） |

C++17 では、別名の引数を省くときも `WeightedUnionFind<>` のように `<>` が必要です。`ParityUnionFind` の値は `unsigned char` なので、出力するときは `int` に直します。

### 操作

| 操作 | 内容 |
| --- | --- |
| `Potentialized_UnionFind<Group> uf(n)` | $n\ge0$ 個の孤立頂点を作る。`n` を省くと $0$ 個。$n<0$ は `std::length_error` |
| `reset(n)` | $n$ 個の孤立頂点に作り直す。$n<0$ なら `std::length_error` を投げ、元の内容は変わらない |
| `merge(u, v, d)` | $p(u)-p(v)=d$ を追加する。異なる成分なら結合して `true`。同じ成分なら、成立済みでも矛盾していても何もせず `false`。`==` は不要 |
| `try_merge(u, v, d)` | `merged`: 異なる成分を結合した。`already_satisfied`: 同じ成分で差がすでに `d`。`contradiction`: 同じ成分で差が `d` でない（関係は追加しない）。`==` が必要 |
| `add_constraint(u, v, d)` | `try_merge` の結果が `contradiction` 以外なら `true`。矛盾する関係だけを棄却する。`==` が必要 |
| `consistent(u, v, d)` | 追加せずに調べる。別の成分、または差がすでに `d` なら `true`。`==` が必要 |
| `diff(u, v)`、`weight(u, v)` | $p(u)-p(v)$（一般の群では $p(v)^{-1}p(u)$）。同じ成分が前提 |
| `try_diff(u, v)` | `std::optional<S>`。同じ成分なら差、別の成分なら `std::nullopt` |
| `weight(u)`、`potential(u)` | 代表元を基準にした値 $p(u)-p(\operatorname{root}(u))$（一般の群では $p(\operatorname{root}(u))^{-1}p(u)$） |
| `find(u)` | `{root(u), weight(u)}` の `std::pair<int, S>` |
| `root(u)`、`leader(u)` | 代表元（根） |
| `same(u, v)` | 同じ成分か |
| `size(u)` | `u` を含む成分の頂点数 |

### 成分の列挙

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `component_count()` | 成分の数（孤立頂点を含む）。`const` | $O(1)$ |
| `roots()` | 各成分の代表元を昇順に並べた `std::vector<int>`。`const` | $O(N)$ |
| `groups()` | 成分ごとの頂点の一覧 `std::vector<std::vector<int>>`。成分は代表元の昇順、各成分の中は頂点番号の昇順 | 償却 $O(N\alpha(N))$ |
| `potentials()` | 全頂点の `weight(i)` を並べた `std::vector<S>`（添字 $i$ が頂点 $i$） | 償却 $O(N\alpha(N))$ |

## 矛盾を記録する版（TrackingPotentializedUnionFind）

`Potentialized_UnionFind` と同じ操作を持つ別の型で、次の操作が加わります。コンストラクタと `reset` は同じ形です。

| 操作 | 内容 |
| --- | --- |
| `record_constraint(u, v, d)` | `add_constraint(u, v, d)` を行い、矛盾したら `u` の成分に「矛盾あり」を記録する。処理後の成分に矛盾の記録がなければ `true`。記録済みの成分では、成立する関係でも `false` |
| `is_consistent(v)` | `v` の成分に矛盾の記録がないか |
| `all_consistent()` | どの成分にも矛盾の記録がないか。`const`、$O(1)$ |
| `inconsistent_component_count()` | 矛盾を記録した成分の数。`const`、$O(1)$ |

通常の `add_constraint` も矛盾する関係を追加しませんが、戻り値で知らせるだけで何も記録しません。矛盾が一つでもあれば失敗とする問題や、矛盾した成分だけ答えが変わる問題では `record_constraint` を使います。記録は成分の結合で引き継がれ、`reset` で消えます。`merge`、`try_merge`、`add_constraint` は記録しません。

```cpp
#include "DataStructure/Potentialized_UnionFind.hpp"
#include <iostream>

int main() {
    TrackingPotentializedUnionFind<PotentialAdditiveGroup<>> uf(4);
    std::cout << std::boolalpha;
    std::cout << uf.record_constraint(1, 0, 5) << '\n';      // true: p(1) - p(0) = 5 を追加する
    std::cout << uf.record_constraint(1, 0, 6) << '\n';      // false: 矛盾するので {0, 1} に記録する
    std::cout << uf.record_constraint(1, 0, 5) << '\n';      // false: 成立する関係でも、記録済みの成分は false
    std::cout << uf.diff(1, 0) << '\n';                      // 5: 棄却した 6 は反映されない
    std::cout << uf.is_consistent(0) << '\n';                // false
    std::cout << uf.is_consistent(2) << '\n';                // true
    std::cout << uf.record_constraint(2, 1, 1) << '\n';      // false: {2} が矛盾した成分に結合した
    std::cout << uf.inconsistent_component_count() << '\n';  // 1
}
```

矛盾を記録した成分でも `diff`、`try_diff`、`weight`、`potentials` は呼べますが、返すのは結合に使った辺からなる森だけで決まる値です。棄却した関係は反映されないので、成分内のすべての関係を満たす値ではありません（上の例の `diff(1, 0)` は、棄却した $6$ ではなく $5$ のままです）。値を使う前に `is_consistent` を確かめてください。

[BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) は、XOR 群で「辺の両端の色は異なる」という関係を `record_constraint` で追加して、二部グラフを判定します。

## 制約・計算量・注意点

### 群と重みの規約

頂点は $0$ から $N-1$ の整数（0-indexed）で、範囲外は検査しません。`Group` は次の 4 つを持つ型で、`S` が `op` を演算とする群になる必要があります。可換でなくてかまいません。

| 要素 | 内容 |
| --- | --- |
| `using S = ...;` | 群の要素の型 |
| `static S op(a, b)` | 積 $ab$。結合的で、非可換なら順序が意味を持つ |
| `static S e()` | 単位元 |
| `static S inv(a)` | 逆元 |

- `diff(u, v)` は $p(v)^{-1}p(u)$ で、`merge(u, v, d)` は `diff(u, v)` を `d` にする関係を追加します。加法なら $p(u)-p(v)=d$ です。非可換な群では、$v$ を経由するとき $\mathrm{diff}(u,w)=\mathrm{diff}(v,w)\,\mathrm{diff}(u,v)$ の順に掛けます。
- 各頂点は、代表元を基準にした重み $p(\operatorname{root}(u))^{-1}p(u)$ を持ちます。`weight(u)` の戻り値と、`find(u)` の第 2 要素がこの重みで、代表元自身は `e()` です。代表元は結合で変わることがあるので、結合をまたいで比べる値には `diff` を使います。
- 結合では、要素数の少ない成分の代表元を、多い成分の代表元の子にします。同数なら `u` 側が子になり、`v` 側の代表元が残ります。
- `S` の `==` が必要なのは `consistent`、`try_merge`、`add_constraint` と、`TrackingPotentializedUnionFind` の `record_constraint` だけで、既存の差と `d` を比べます。`merge`、`diff`、`weight`、`try_diff` などは `==` もデフォルト構築も使いません。
- `u == v` の関係も同じ成分として扱います。`merge(u, u, d)` は常に `false` で、`try_merge(u, u, d)` は `d` が `e()` なら `already_satisfied`、そうでなければ `contradiction` です。

### 整数の表現範囲

`PotentialAdditiveGroup<T>` は、`T` が `int` や `long long` などの標準の符号付き整数型でも内部で符号なしの演算を使うので、途中の値が `T` の範囲を超えても未定義動作になりません。`diff` の真の値が `T` に収まれば正しく求まります。収まらないときは、`T` のビット数を $w$ として、演算結果が $2^w$ を法とした値になります。これは GCC/Clang の通常の環境での動作で、C++17 では、範囲外の値を符号付き型へ変換した結果は処理系定義です。このとき `diff` は真の値と食い違い、差が $2^w$ の倍数だけ食い違う矛盾は `try_merge`、`add_constraint`、`consistent` に見逃されます。

`XorUnionFind<T>` は `T` の全ビットを使えます。`atcoder::modint` などの型も `WeightedUnionFind<atcoder::modint998244353>` のように使えます。`double` などの浮動小数点数は、`==` が厳密な比較なので、丸め誤差で成立する関係が矛盾と判定されることがあります。

### 高速化

- 結合では要素数の少ない成分を多い成分につなぐため、木の高さは $O(\log N)$ です。
- `root` は経路圧縮で、通った頂点を代表元に直接つなぎ、重みも代表元基準に直します。圧縮済みの頂点に対する `root`、`same`、`weight(u)` は群演算を呼ばず、`diff` も `inv` と `op` を 1 回ずつ呼ぶだけです。
- 同じ成分への `merge` は、`root` を 2 回呼んで `false` を返すだけで、`d` を使いません。

### 計算量・注意点

- 群演算を $O(1)$ とすると、`root`、`same`、`size`、`weight`、`diff`、`try_diff`、`find`、`merge`、`try_merge`、`add_constraint`、`consistent` は償却 $O(\alpha(N))$ 時間で、経路圧縮の再帰に最大 $O(\log(N+1))$ の追加空間を使います。
- 新しい頂点数を $n$、`reset` 前の頂点数を $m$ とし、`S` のコピーと破棄を $O(1)$ とすると、構築は $O(n+1)$ 時間・空間です。`reset(n)` は旧要素の破棄を含めて、時間の上界が $O(m+n+1)$ です。
- `reset` で頂点数を減らしても `std::vector` の容量は解放されるとは限らないので、保持する領域は過去最大の頂点数に依存することがあります。
- `diff` と `weight(u, v)` に別の成分の頂点を渡すと `assert` で停止します。`NDEBUG` を定義すると検査されず、意味のない値を返すので、連結が分からないときは `try_diff` を使います。
- 照会も経路圧縮で内部を書き換えるため、`const` なオブジェクトからは呼べません。`const` で呼べるのは `component_count` や `roots` など、内部を変えない操作だけです。

## Verify

Verify で使っている問題です。

- [AOJ DSL_1_B](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DSL_1_B)（[`tests/verify/potentialized_unionfind/DSL_1_B.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/potentialized_unionfind/DSL_1_B.test.cpp.html)）: `WeightedUnionFind<long long>` の `merge` と `try_diff` を使います。AOJ は $w(y)-w(x)$ を指定するので、クエリ `0 x y z` は `merge(y, x, z)`、`1 x y` は `try_diff(y, x)` と、入力とは引数の順が逆になります。
- [Library Checker Unionfind with Potential](https://judge.yosupo.jp/problem/unionfind_with_potential)（[`tests/verify/potentialized_unionfind/unionfind_with_potential.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/potentialized_unionfind/unionfind_with_potential.test.cpp.html)）: `WeightedUnionFind<atcoder::modint998244353>` の `add_constraint` と `try_diff` を使います。
- [Library Checker Unionfind with Potential (Non-Commutative Group)](https://judge.yosupo.jp/problem/unionfind_with_potential_non_commutative_group)（[`tests/verify/potentialized_unionfind/unionfind_with_potential_non_commutative_group.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/potentialized_unionfind/unionfind_with_potential_non_commutative_group.test.cpp.html)）: mod 998244353 の 2×2 行列の積を `op` とする非可換な群で、`add_constraint` と `try_diff` を使います。

回帰テスト `tests/potentialized_unionfind.cpp` は、加法群と非可換な置換群の結果を、グラフ探索で求めた差と比べます。矛盾の記録は `tests/potentialized_components.cpp` で確かめます。
