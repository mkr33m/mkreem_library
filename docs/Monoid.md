---
title: Monoid
documentation_of: //Others/Monoid.hpp
---

## 概要

区間和、最小値、gcd、最小値とその位置、最大部分区間和、1 次関数の合成など、競技でよく使うモノイドを `monoid::` 以下に 15 種類まとめたヘッダーです。[Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) や [SWAG](https://mkr33m.github.io/mkreem_library/DataStructure/SWAG.hpp.html) のように `<S, op, e>` を受け取るクラスへ、`op` と `e` を自分で書かずに渡せます。

どの型 `M` も次の 3 つを持ちます。

- `M::S`: 値の型。
- `M::op(x, y)`: 結合的な二項演算。区間 $x$ の後ろに区間 $y$ をつなげた積です。可換とは限りません。
- `M::e()`: 単位元。`op(e(), x)` も `op(x, e())` も `x` になります。空の区間の積です。

`<S, op, e>` には `M::S, M::op, M::e` をそのまま渡します。Segtree には、この 3 つをまとめた別名 `MonoidSegtree<M>` と、型ごとの別名 `SumSegtree<T>`、`ArgminSegtree<T>` などがあります。

C++17 以降で使えます。`Segtree.hpp` はこのヘッダーを読み込むので、Segtree だけを使うなら別に include する必要はありません。

## 使用例

`Affine` を Segtree と SWAG で共用し、最小値の位置と最大部分区間和も求める例です。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/SWAG.hpp"
#include "DataStructure/Segtree.hpp"
#include "Others/Monoid.hpp"

using F = monoid::Affine<long long>;  // f(x) = a*x + b

int main() {
    // Affine::op(f, g) は「f を適用してから g を適用する」関数。
    std::vector<F> f{ {2, 1}, {3, 0}, {1, 5} };  // 2x+1, 3x, x+5
    MonoidSegtree<F> seg(f);
    std::cout << seg.prod(0, 3)(1) << '\n';  // 1 -> 3 -> 9 -> 14
    std::cout << seg.prod(1, 3)(1) << '\n';  // 1 -> 3 -> 8

    SWAG<F, F::op, F::e> window;             // 同じ F を SWAG にも渡せる
    window.push(f[0]);
    window.push(f[1]);
    std::cout << window.prod()(1) << '\n';   // 1 -> 3 -> 9
    window.pop();                            // 先頭の 2x+1 を削除
    std::cout << window.prod()(1) << '\n';   // 3x だけなので 3

    std::vector<int> a{3, -1, 4, -1, 5, -9, 2};
    ArgminSegtree<int> mn(a);                // 葉は leaf(a[i], i)
    auto m = mn.prod(1, 5);                  // [1, 5) の最小値と最左の添字
    std::cout << m.value << ' ' << m.index << '\n';

    MaxSubarraySegtree<long long> s1(a);        // 1 要素以上を選ぶ
    MaxSubarraySegtree<long long, true> s0(a);  // 空の部分区間も候補にする
    std::cout << s1.prod(0, 7).best << '\n';    // 3-1+4-1+5
    std::cout << s1.prod(5, 6).best << ' ' << s0.prod(5, 6).best << '\n';
}
```

出力は次のとおりです。

```text
14
8
9
3
-1 1
10
-9 0
```

## 早見表

`T` は要素の型です。`Segtree.hpp` の別名は、その型を Segtree に使うときの名前です。

| 型 | `S` | `op(x, y)` | `e()` | Segtree の別名 |
| --- | --- | --- | --- | --- |
| `Sum<T>` | `T` | `x + y` | `T{}`（0） | `SumSegtree<T>` |
| `Product<T>` | `T` | `x * y` | `T(1)` | `ProductSegtree<T>` |
| `Min<T>` | `T` | `std::min(x, y)` | 浮動小数点は $+\infty$、他は `std::numeric_limits<T>::max()` | `MinSegtree<T>` |
| `Max<T>` | `T` | `std::max(x, y)` | 浮動小数点は $-\infty$、他は `std::numeric_limits<T>::lowest()` | `MaxSegtree<T>` |
| `Gcd<T>` | `T` | `std::gcd(x, y)` | `0` | `GcdSegtree<T>` |
| `Lcm<T>` | `T` | 最小公倍数 | `1` | `LcmSegtree<T>` |
| `BitAnd<T>` | `T` | `x & y` | 全ビットが 1（`bool` は `true`） | `AndSegtree<T>` |
| `BitOr<T>` | `T` | ビット単位の OR | `T{}` | `OrSegtree<T>` |
| `BitXor<T>` | `T` | `x ^ y` | `T{}` | `XorSegtree<T>` |
| `MinCount<T, Count = int>` | `{value, count}` | 小さい方の `value`。等しければ `count` を足す | `{Min<T>::e(), 0}` | `MinCountSegtree<T, Count>` |
| `MaxCount<T, Count = int>` | `{value, count}` | 大きい方の `value`。等しければ `count` を足す | `{Max<T>::e(), 0}` | `MaxCountSegtree<T, Count>` |
| `Argmin<T>` | `{value, index}` | 小さい方の `value`。等しければ小さい `index` | `{Min<T>::e(), -1}` | `ArgminSegtree<T>` |
| `Argmax<T>` | `{value, index}` | 大きい方の `value`。等しければ小さい `index` | `{Max<T>::e(), -1}` | `ArgmaxSegtree<T>` |
| `MaxSubarray<T, AllowEmpty = false>` | `{sum, pref, suff, best, empty}` | 2 つの区間をつなげた最大部分区間和の情報 | 空（`empty == true`、数値はすべて 0） | `MaxSubarraySegtree<T, AllowEmpty>` |
| `Affine<T>` | `Affine<T>` 自身（`{a, b}`、$f(x)=ax+b$） | $f$ のあとに $g$ を適用する合成 $g\circ f$ | `{1, 0}`（恒等関数） | `AffineSegtree<T>` |

`op`、`e`、`leaf` はすべて `constexpr` な静的関数です。値を持つ `S`（`MinCount` から `Affine` まで）には `==` と `!=` があります。

## 葉と `make_leaves`

`Sum` から `BitXor` までの 9 種と `Affine` では、配列の要素がそのまま値 `S` です。`MinCount`、`MaxCount`、`Argmin`、`Argmax`、`MaxSubarray` は `S` が複数の値を持つので、元の値 `x` から 1 要素分の `S` を作る `leaf(x, index)` を持ちます。

| 型 | `leaf(x, index)` の値 | `index` |
| --- | --- | --- |
| `MinCount`、`MaxCount` | `{x, 1}` | 使いません（省略できます）。 |
| `Argmin`、`Argmax` | `{x, index}` | 配列の添字です。省略できず、`index >= 0` を `assert` で検査します。 |
| `MaxSubarray` | `sum` は `x`、`pref`・`suff`・`best` は `x`（`AllowEmpty` なら $\max(0,x)$）、`empty` は `false` | 使いません（省略できます）。 |

```cpp
template <class M, class T>
std::vector<typename M::S> make_leaves(const std::vector<T>& a);
```

`make_leaves<M>(a)` は、$i=0,1,\dots$ について `M::leaf(a[i], i)` を並べた配列を返します。`leaf` を持つ上の 5 種に使えます。`a` が空なら空の配列を返し、要素数が `int` の最大値を超えると `std::length_error` を送出します。時間・空間は $O(n)$ です。

## Segtree、SWAG との組み合わせ

`MonoidSegtree<M>` と、`Sum` から `BitXor` の 9 種および `Affine` の専用別名（`SumSegtree<T>`、`AffineSegtree<T>` など）は、`Segtree<M::S, M::op, M::e>` そのものです。一方、`leaf` を持つ 5 種の専用別名（`MinCountSegtree`、`MaxCountSegtree`、`ArgminSegtree`、`ArgmaxSegtree`、`MaxSubarraySegtree`）は、`MonoidSegtree<M>` を継承した `LeafSegtree` です。生の値の配列や生の値での `set` を使えるのは、この `LeafSegtree` の専用型だけです。`MonoidSegtree<monoid::Argmin<int>>` には集約値 `S` を渡す必要があります。構築の方法は型で分かれます。

| 作りたいもの | 書き方 |
| --- | --- |
| `S = T` の型（`Sum` から `BitXor`）や `S = Affine<T>` の `Affine` を値の配列から | `SumSegtree<T> seg(a);`。`a` は `std::vector<S>` です（`Affine` では `std::vector<Affine<T>>`）。 |
| `leaf` を持つ 5 種を値の配列から | `ArgminSegtree<int> seg(a);`。`a[i]` が `leaf(a[i], i)` になります。`a` の要素型が `T` と違っても、`T` に変換できればよいです（`std::vector<int>` から `MaxSubarraySegtree<long long>`）。 |
| 葉の配列を自分で作って | `ArgminSegtree<int> seg(monoid::make_leaves<monoid::Argmin<int>>(a));` |
| 葉を 1 つずつ生成して | `SumSegtree<long long> seg(n, f);`。`f(i)` は $i$ 番目の葉 `S` を返す関数です。中間の配列を作りません。 |
| 長さだけ | `ArgminSegtree<int> seg(n);`。すべての葉が `e()` です。 |

- 長さだけで作った `ArgminSegtree` では、未設定の葉の `index` が `-1` です。`set(i, x)` で値を入れると `index` が $i$ になります。
- `MinCountSegtree`、`MaxCountSegtree`、`ArgminSegtree`、`ArgmaxSegtree`、`MaxSubarraySegtree` の `set(i, x)` は、元の値 `x` を受け取って `leaf(x, i)` を書き込みます。`S` を直接渡す `set(i, s)` も使えます。
- `add(i, s)` は加算ではなく `op(get(i), s)` です。`s` は `S` で、右側に置かれます。`MaxSegtree` なら chmax、`MinSegtree` なら chmin になり、`SumSegtree` のときだけ加算です。

[SWAG](https://mkr33m.github.io/mkreem_library/DataStructure/SWAG.hpp.html)（`DequeAggregation` を含む）、[Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html)、[EulerTour_Monoid](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html)、[ImplicitTreap](https://mkr33m.github.io/mkreem_library/DataStructure/ImplicitTreap.hpp.html) など、`<S, op, e>` を受け取るクラスにも同じ `M` を渡せます。しゃくとり法の窓の積は、[TwoPointers](https://mkr33m.github.io/mkreem_library/Algorithm/TwoPointers.hpp.html) の追加・削除のコールバックで SWAG の `push` と `pop` を呼べば保てます。

## 注意

### 非可換な積と Affine の向き

`op(x, y)` は常に「$x$ の後ろに $y$」です。Segtree の `prod(l, r)` は添字の昇順に、SWAG の `prod()` は先頭から末尾の順に `op` で結んだ積を返します。

`Affine<T>` の `op(f, g)` は、$f$ を**先に**、$g$ を**後に**適用する $g\circ f$ です。`{g.a * f.a, g.a * f.b + g.b}` を返し、`op(f, g)(x) == g(f(x))` が成り立ちます。$f=2x+3$、$g=5x+1$ なら、`op(f, g)(4)` は $g(11)=56$、`op(g, f)(4)` は $f(21)=45$ です。したがって `seg.prod(l, r)(x)` は、$f_l$ から $f_{r-1}$ の順に適用した値 $f_{r-1}(\cdots f_{l+1}(f_l(x)))$ になります。`add(i, g)` は、$i$ 番目の関数のあとに $g$ を適用する関数に置き換えます。

右の関数を先に適用したいときは、引数を入れ替えた型を自分で定義します。

```cpp
struct Rev {
    using S = monoid::Affine<long long>;
    static S op(S f, S g) { return S::op(g, f); }
    static S e() { return S::e(); }
};
// MonoidSegtree<Rev> の prod(l, r) は f_l(f_{l+1}(... f_{r-1}(x)))
```

### 整数の中間値

`Sum`、`Product`、`MinCount` と `MaxCount` の `count`（型は `Count`）、`MaxSubarray` の各値、`Affine` の `a` と `b` は `T`（`count` は `Count`）の演算で計算し、オーバーフローは検査しません。符号付き整数のオーバーフローは未定義動作です。結果と途中の値が収まる型を選んでください。

- $-10^9 \le A_i \le 10^9$、$N\le 2\times 10^5$ の区間和は `long long` にします。
- 個数が $2^{31}$ に近づくなら `MinCountSegtree<int, long long>` のように `Count` を広げます。
- `std::vector<int>` を `long long` の和で畳むなら、`SumSegtree<long long> seg(a.size(), [&](int i) { return a[i]; });` で広げながら作れます。`SumSegtree<long long>` に `std::vector<int>` は直接渡せません。
- `Affine` は、剰余を取るなら modint を `T` に指定します。$2^{32}$ や $2^{64}$ での自然なオーバーフローが目的なら、符号なし整数を使います。
- `Sum` は `T{}` と加算、`Product` は `T(1)` と乗算が使え、それぞれ単位元と結合律を満たす型であれば modint でも使えます。

### Gcd と Lcm

`Gcd` と `Lcm` は非負の整数に限ります。`e()` が 0 と 1 なので、負数があると `op(x, e()) == x` を満たしません。引数は `assert` で検査しますが、`NDEBUG` を付けると検査されません。

- `Gcd`: `op(0, 0)` は 0 です。要素がすべて 0 なら積も 0 です。
- `Lcm`: 0 が 1 つでも含まれると、積は 0 です。結果が `T` に収まらないと `std::overflow_error` を送出します。これは `assert` ではないので、`NDEBUG` でも送出されます。

```cpp
using L = monoid::Lcm<long long>;
L::op(6, 4);          // 12
L::op(0, 5);          // 0
L::op(1LL << 62, 3);  // std::overflow_error
```

Segtree は内部で区間ごとの積を持つため、問い合わせない区間でも lcm が収まらなければ、構築や `set` の途中で例外になります。`set` の途中で例外が出ると、葉だけが更新された状態になり得ます。例外のあとはその木を使い続けないでください。

### 極値と単位元の同値

`Min<T>::e()` は `T` の最大値（浮動小数点は $+\infty$）、`Max<T>::e()` は最小値（`lowest()`、浮動小数点は $-\infty$）です。そのため `Min` と `Max` では、空の区間の結果と、要素がたまたま極値に等しい区間の結果を、値だけでは区別できません。例えば `MinSegtree<int>` の `prod(l, r) == INT_MAX` は、空区間か、`INT_MAX`（未設定の葉を含む）だけの区間のどちらかです。

区別が必要なら、`Argmin`、`Argmax` の `index == -1`、`MinCount`、`MaxCount` の `count == 0` で空かどうかを判定します。極値に等しい要素があっても有効な葉として扱うので、そのような区間では `index >= 0`、`count >= 1` になります。

- `Argmin`、`Argmax` は、値が等しければ小さい `index` を選びます。演算の順序や木の形に依存せず、区間の最左の最小（最大）の添字を返します。空の `index` は `-1` ですが、有効な葉の `index` が常に勝ちます。
- 浮動小数点の `Min`、`Max` と、これらを使う型に NaN を入れないでください。結合律が成り立たなくなります。$\pm\infty$ は入れられます。
- 浮動小数点の `Sum` は、結合の順序で丸め誤差が変わることがあります。`Product`、`Affine` の合成、`MaxSubarray` の和も同様で、丸めのため厳密な結合律は成り立ちません。

### 最大部分区間和の空の扱い

`MaxSubarray<T>` が選ぶ部分区間は、既定では 1 要素以上です。`MaxSubarray<T, true>` は空の部分区間も候補にします。

| | `MaxSubarray<T>`（既定） | `MaxSubarray<T, true>` |
| --- | --- | --- |
| 非空の区間の `best` | 1 要素以上の部分区間の最大和。要素がすべて負なら最大の要素（`{-9, -4}` なら $-4$）。 | 空も候補なので、常に `best >= 0`。 |
| `pref`、`suff` | 非空の接頭辞、接尾辞の最大和。 | 空の接頭辞、接尾辞も候補。 |
| 空の区間（`prod(l, l)`、`e()`） | `empty == true`。`best` は 0 ですが答えではありません。 | `empty == true`。`best == 0` は空の部分区間として有効です。 |

`S` の `empty` は「その区間に要素が 1 つもない」ことを表し、`AllowEmpty` とは別の意味です。既定で空区間も問い合わせるなら、`empty` を先に確認してください。

## 制約・計算量

`op` は結合的で、`e()` は単位元です。型ごとの前提は次のとおりです。

| 型 | `T` の前提 |
| --- | --- |
| `Sum` | `+` と `T{}` が使える型。`T{}` が加算の単位元で、加算が結合的であること。 |
| `Product` | `*` と `T(1)` が使える型。`T(1)` が乗算の単位元で、乗算が結合的であること。 |
| `Min`、`Max`、`MinCount`、`MaxCount`、`Argmin`、`Argmax` | `std::numeric_limits<T>` が特殊化されている型（整数、浮動小数点）。浮動小数点は NaN を除く。`Count` は個数を数えられる整数型。 |
| `Gcd`、`Lcm` | 非負の整数型（`bool` を除く）。 |
| `BitAnd`、`BitOr`、`BitXor` | 整数型。`BitAnd` は `bool` も可。 |
| `MaxSubarray` | 整数または浮動小数点。途中の和が `T` に収まること。 |
| `Affine` | `+` と `*` が使え、`0` と `1` を持つ半環（分配則など）をなす型。modint を指定できます。 |

- `op`、`e`、`leaf` は $O(1)$ 時間で、追加の領域を使いません。`Gcd` と `Lcm` の `op` は互除法の分だけ対数時間かかります。
- `make_leaves` は $O(n)$ 時間・$O(n)$ 空間です。
- Segtree などに渡したときの計算量は、`op` を $O(1)$ として見積もります。`S` の大きさは、`MaxSubarray` が `T` 4 個と `bool`、`MinCount`、`MaxCount`、`Argmin`、`Argmax` が値 2 個、`Affine` が `T` 2 個です。

## Verify

- `SWAG` と `Affine`: Library Checker Queue Operate All Composite（`tests/verify/sequence_features/queue_operate_all_composite.test.cpp`）
- `DequeAggregation` と `Affine`: Library Checker Deque Operate All Composite（`tests/verify/sequence_features/deque_operate_all_composite.test.cpp`）
- `DynamicSegtree` と `Affine`: Library Checker Point Set Range Composite（`tests/verify/segment_variants/point_set_range_composite.test.cpp`）
- `CompressedSegtree` と `Affine`: Library Checker Point Set Range Composite（`tests/verify/segtree_1d/point_set_range_composite.test.cpp`）
- `MinSegtree`: AOJ DSL_2_A（`tests/verify/monoid/DSL_2_A.test.cpp`）
- `MaxSegtree` の `prod` と `max_right`: AtCoder Library Practice Contest J（`tests/verify/monoid/practice2_j.test.cpp`）
- 単体テスト: `tests/monoid.cpp`（全型の結合律と単位元、境界値、乱数）、`tests/monoid_structures.cpp`（Segtree、Doubling、EulerTour_Monoid、ImplicitTreap、SWAG で `Affine` の積が一致することなど）
