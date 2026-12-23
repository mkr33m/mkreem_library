---
title: ImplicitTreap
documentation_of: //DataStructure/ImplicitTreap.hpp
---

## 概要

列に対して、途中への挿入・削除、区間の反転、区間の巡回シフト（`rotate`）、区間積、区間作用をまとめて扱う平衡二分木（Treap）です。要素は位置（添字）で指定し、位置は $0$ 始まり、区間は半開区間 $[l, r)$ です。位置を指定する個々の操作は期待 $O(\log N)$ 時間です。構築、一括挿入、`to_vector` は「操作」の表のとおり、要素数に比例する時間がかかります。

- `op` は左から右への積で、可換でなくてもかまいません。反転した後の列の積は、反転後の順序で求まります。区間の逆順の積は `prod_reverse` で求めます。
- 区間作用（`apply`）は任意で、全要素に同じ作用を一斉に適用する形に限ります。作用がなければ `F` を省略します。
- `op` が可換なら、末尾の引数 `Commutative` を `true` にすると、逆順の積の保持を省いて速く・小さくなります。

選び方の目安です。

- 長さが変わらない列の区間更新・区間積: [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) / [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html)（挿入・削除や反転がなければ、こちらのほうが簡単です）
- 列の両端への追加・削除だけで、全体の積が必要: [SWAG](https://mkr33m.github.io/mkreem_library/DataStructure/SWAG.hpp.html)（`DequeAggregation`）
- 途中への挿入・削除、区間反転、`rotate` を含む: この木

C++17 以降で使えます。

## 使用例

非可換な積（文字列の連結）で、反転・巡回シフト・挿入・削除を行います。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "DataStructure/ImplicitTreap.hpp"

std::string concat(std::string a, std::string b) { return a + b; }  // 非可換
std::string blank() { return ""; }

int main() {
    using Sequence = ImplicitTreap<std::string, concat, blank>;
    Sequence seq(std::vector<std::string>{"a", "b", "c", "d", "e"});
    seq.reverse(1, 4);  // a d c b e
    std::cout << seq.prod(1, 4) << ' ' << seq.prod_reverse(1, 4) << '\n';  // dcb bcd
    seq.rotate(0, 2, 5);  // c b e a d
    seq.push_back("x");   // c b e a d x
    seq.erase(1, 3);      // c a d x
    seq.insert(1, std::vector<std::string>{"p", "q"});  // c p q a d x
    std::cout << seq.all_prod() << ' ' << seq.get(2) << ' ' << seq.size() << '\n';  // cpqadx q 6
}
```

区間の $x\leftarrow ax+b$ と区間和（`op` は可換なので `Commutative = true`）です。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/ImplicitTreap.hpp"

struct Affine { long long a, b; };  // x → a x + b
long long add(long long x, long long y) { return x + y; }
long long zero() { return 0; }
long long mapping(Affine f, long long sum, int len) { return f.a * sum + f.b * len; }
Affine composition(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }  // f ∘ g（g の後に f）
Affine id() { return {1, 0}; }

int main() {
    using Sequence = ImplicitTreap<long long, add, zero, Affine, mapping, composition, id, true>;
    Sequence seq(std::vector<long long>{1, 2, 3, 4, 5});
    seq.apply(1, 4, {2, 1});  // 1 5 7 9 5（添字 1, 2, 3 に x → 2x + 1）
    std::cout << seq.prod(1, 4) << '\n';  // 21
    seq.reverse(0, 3);        // 7 5 1 9 5
    seq.apply(0, 2, {1, 10}); // 17 15 1 9 5
    std::cout << seq.get(0) << ' ' << seq.prod(0, 5) << '\n';  // 17 47
}
```

## テンプレート引数

```cpp
template<class S, auto op, auto e, class F = void, auto mapping = nullptr,
         auto composition = nullptr, auto id = nullptr, bool Commutative = false>
class ImplicitTreap;
```

| 引数 | 内容 |
| --- | --- |
| `S`, `op(S, S) -> S`, `e() -> S` | 要素の型、結合的な積（左の要素が先）、単位元。`e()` は空の木の `all_prod()` と、空区間の `prod` / `prod_reverse` に使う |
| `F` | 作用の型。省略（`void`）なら作用なしで、`apply` は使えない（`static_assert`） |
| `mapping(f, x, len)` または `mapping(f, x)` | 作用 `f` を、`len` 個の要素の積 `x` に適用した値。`len` を使わないなら 2 引数でよい。引数は `F`, `S` の順 |
| `composition(f, g) -> F` | 合成 $f\circ g$。`g` を先に、`f` を後に適用する作用 |
| `id() -> F` | 恒等作用。作用を溜める札の初期値に使う |
| `Commutative` | `op` が可換のとき `true`。`prod_reverse(l, r)` は `prod(l, r)` と同じになる |

作用は、遅延セグ木と同じく次を満たす必要があります。`x`, `y` は任意で、`lx`, `ly` はそれぞれの個数です。

- `mapping(f, op(x, y), lx + ly) == op(mapping(f, x, lx), mapping(f, y, ly))`
- `mapping(composition(f, g), x, len) == mapping(f, mapping(g, x, len), len)`

さらに、作用は区間の全要素に同じものを適用するもので、位置に依存しません（添字に比例して足す、のような作用は使えません）。順方向の積にも逆順の積にも同じ `f` を適用するので、`op` が非可換でも、上の条件は任意の `x`, `y` で成り立つ必要があります。これを満たせば、反転した区間にも作用は正しく伝わります。`Commutative = true` にしたのに `op` が可換でないと、`prod_reverse` と反転後の積が誤った値になります。

## 操作

$N$ は現在の要素数 `size()` です。時間は期待値で、`op`, `mapping`, `composition` と `S` のコピーを $O(1)$ として数えます。要素の挿入は節点を持つ `std::vector` の再確保が起こりうるので、期待償却の時間です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `ImplicitTreap()` | 空の列を作る。乱数の種は実行時の時計から決める | $O(1)$ |
| `ImplicitTreap(a, random_seed)` | 列 `a`（`std::vector<S>`）から作る。`random_seed` を指定すると優先度が再現できる | $O(N)$ |
| `size()`, `empty()` | 要素数、空か | $O(1)$ |
| `reserve(n)` | 同時に持つ要素数が `n` 以下の間は再確保しないように、節点の領域の容量を確保する。要素数の上限は設定しない | 容量が足りないときは $O(n)$、そうでなければ $O(1)$ |
| `clear()` | 全要素を削除する。確保済みの領域は残り、節点は再利用される | $O(1)$ |
| `insert(i, x)` | 位置 `i` に `x` を挿入する（$0\le i\le N$）。元の `i` 番目以降は後ろにずれる | 期待償却 $O(\log N)$ |
| `insert(i, a)` | 位置 `i` に `std::vector<S>` の `a` を、順序を保って挿入する | 期待償却 $O(\lvert a\rvert+\log N)$ |
| `erase(i)`, `erase(l, r)` | 位置 `i` の要素、区間 $[l, r)$ を削除する | 期待 $O(\log N)$ |
| `push_front(x)`, `push_back(x)` | 先頭・末尾への追加 | 期待償却 $O(\log N)$ |
| `pop_front()`, `pop_back()` | 先頭・末尾の削除。空の列からはできない | 期待 $O(\log N)$ |
| `get(i)`, `set(i, x)` | 位置 `i` の値を返す（コピー）、`x` に置き換える | $O(\log N)$ |
| `all_prod()` | 列全体の積。空なら `e()` | $O(1)$ |
| `prod(l, r)` | $a_l\cdot a_{l+1}\cdots a_{r-1}$。空区間は `e()` | $O(\log N)$ |
| `prod_reverse(l, r)` | 逆順の積 $a_{r-1}\cdot a_{r-2}\cdots a_l$。空区間は `e()`。`Commutative` なら `prod` と同じ | $O(\log N)$ |
| `apply(l, r, f)` | 区間 $[l, r)$ の全要素に作用 `f` を適用する。`F` が `void` なら使えない | $O(\log N)$ |
| `reverse(l, r)` | 区間 $[l, r)$ の並びを反転する | $O(\log N)$ |
| `rotate(l, m, r)` | $[l, m)$ と $[m, r)$ の順を入れ替える（$l\le m\le r$）。`std::rotate(l, m, r)` と同じ向き | $O(\log N)$ |
| `to_vector()` | 現在の列を `std::vector<S>` で返す | $O(N)$ |

`get`, `prod`, `prod_reverse`, `apply`, `reverse`, `to_vector` などは、内部で遅延を伝播するので `const` ではありません（`size`, `empty`, `all_prod` は `const` です）。

## 仕様と注意

- 添字は `assert` で検査します（`NDEBUG` を定義すると検査しません）。`erase(i)`, `get`, `set` は $0\le i<N$、`insert(i, ...)` は $0\le i\le N$、区間操作は $0\le l\le r\le N$、`pop_front`, `pop_back` は空でない列に限ります。
- 計算量は期待値です。優先度は乱数で決めるので、位置を指定する個々の操作は入力の並びによらず期待 $O(\log N)$ ですが、最悪は保証しません。構築、一括挿入、`to_vector` は表のとおりです。再帰の深さは木の高さ（期待 $O(\log N)$）です。`random_seed` を指定しない場合の乱数の種は実行ごとに変わります。
- **ノードの再利用**: 削除した要素の節点は空きとして回収し、次の挿入で再利用します。`clear()` と `erase(l, r)` の回収は遅延され、$O(1)$ です。確保した領域は縮まず、節点の数は同時に存在した要素数の最大値 $+1$ までしか増えません。挿入が多い場合は、同時に持つ最大の要素数（初期要素を含む）で `reserve` しておくと再確保を避けられます。`reserve` は容量を確保するだけで、要素数の上限にはなりません。
- 1 つの節点は `S` を、要素の値、部分木の積（順方向）、`Commutative` が偽なら逆順の積の最大 3 個持ちます。`S` が大きい型のときは、領域とコピーの時間が増えます。
- `get` は値のコピーを返します。参照やイテレータはなく、全要素を見るには `to_vector()` を使います。木のコピーは独立した別の木になります。
- 要素数が `int` の範囲を超える挿入や構築は `std::length_error` です。
- 区間の二分探索（`max_right` 等）や、値による検索はありません。

## Verify

- Library Checker「Dynamic Sequence Range Affine Range Sum」: 初期列の一括挿入、挿入・削除、反転、区間のアフィン変換と和を、`Commutative = true` で処理します（`tests/verify/sequence_features/dynamic_sequence_range_affine_range_sum.test.cpp`）。
- 回帰テスト: `tests/sequence_features.cpp`（非可換な文字列の連結と、文字ごとのアフィン変換を、`std::vector` による全探索と比較。`prod_reverse`、`rotate`、コピーの独立性、長さ $2\times10^5$ の木での反転と作用の繰り返し）。
