---
title: Segtree
documentation_of: //DataStructure/Segtree.hpp
---

## 概要

一点ずつ値が変わる配列で、区間和や区間合成などのモノイドの積を求めます。`set` は値を置き換え、`add` は現在値に演算を適用し、`prod(l, r)` は半開区間 $[l,r)$ の積を返します。`max_right` / `min_left` は、述語が成り立つ限界の位置を二分探索します。演算は非可換でもかまいません。C++17 以降で使えます。

最小・和・gcd などの定番の演算は、[Monoid](https://mkr33m.github.io/mkreem_library/Others/Monoid.hpp.html) の `monoid::` 型を使った別名（`MinSegtree<T>`、`SumSegtree<T>`、`ArgminSegtree<T>` など）で、`op` と `e` を書かずに使えます。`DataStructure/Segtree.hpp` だけを include すれば、`monoid::` 型も使えます。

## 使い分け

`Segtree` は「一点の更新」と「区間の積」の組です。更新とクエリの種類で、次の表から選びます。

| 更新 | クエリ | 使うもの |
| --- | --- | --- |
| なし | 区間和 | [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html)。$O(1)$ |
| なし | 区間の最小・最大・gcd・AND・OR（冪等な演算） | [SparseTable](https://mkr33m.github.io/mkreem_library/DataStructure/SparseTable.hpp.html)。$O(1)$ |
| なし | 区間の最小値と、その最左の添字 | [StaticRMQ](https://mkr33m.github.io/mkreem_library/DataStructure/StaticRMQ.hpp.html) |
| なし | 区間の値の個数、順位、$k$ 番目 | [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html) |
| 一点の加算・代入 | 区間和、累積和の二分探索（非負列） | [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) |
| 区間への加算 | 区間和 | [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) の `RangeAddFenwick` |
| 区間への作用 | 一点の値 | [DualSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/DualSegtree.hpp.html) |
| 区間加算・代入、アフィン変換、$0/1$ の反転と代入 | 区間の和・最小・最大、1 の個数・転倒数・最長連続など | [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) |
| 区間の chmin / chmax と加算 | 区間の和・最小・最大 | [SegmentTreeBeats](https://mkr33m.github.io/mkreem_library/DataStructure/SegmentTreeBeats.hpp.html) |
| 一点の更新（過去の版を残す） | 版ごとの区間積。個数の和で、版 $b-a$ の各座標が非負なら第 $k$ 座標（接頭辞ごとの度数の版を作れば区間第 $k$ 小） | [PersistentSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentSegtree.hpp.html) |
| 一点の更新（座標が巨大で、先読みできない） | 区間積 | [DynamicSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicSegtree.hpp.html) |
| 一点の更新（座標が巨大で、更新する座標を先に列挙できる） | 区間積 | [CompressedSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/CompressedSegtree.hpp.html) |
| 途中への挿入・削除 | 区間積、区間作用 | [ImplicitTreap](https://mkr33m.github.io/mkreem_library/DataStructure/ImplicitTreap.hpp.html) |
| 二次元の一点更新（演算は可換） | 長方形の積 | [Segtree2D](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree2D.hpp.html) |

`LazySegtree` は用途ごとの型を選びます。`RangeAddSetSum` は加算・代入と和・最小・最大、`RangeAffineSum` はアフィン変換と和、`RangeFlip` は反転・代入と 1 の個数・転倒数・最長連続です。

更新が一点でクエリが和だけなら、定数が小さい FenwickTree で足ります。最大値や関数合成のように、逆元のない演算や非可換な演算には `Segtree` を使います。更新がなければ、冪等な演算は SparseTable、和は PrefixSum が速くて簡単です。

## 使用例

```cpp
#include <string>
#include <vector>
#include "DataStructure/Segtree.hpp"

int sum(int a, int b) { return a + b; }
int zero() { return 0; }
bool le7(int s) { return s <= 7; }

std::string cat(const std::string& a, const std::string& b) { return a + b; }
std::string nil() { return {}; }

int main() {
    // 可換な例: 区間和
    Segtree<int, sum, zero> seg(std::vector<int>{2, 1, 3, 4});
    int part = seg.prod(1, 3);                // 4
    seg.set(1, 5);                            // {2, 5, 3, 4}
    seg.add(2, 1);                            // {2, 5, 4, 4}
    int r = seg.max_right<le7>(0);            // 2。[0,2) の和は 7、[0,3) では 11
    int l = seg.min_left<le7>(4);             // 3。[3,4) の和は 4、[2,4) では 8
    seg.clear();                              // 長さ 4 のまま全要素が 0

    // 非可換な例: 文字列の連結（添字の昇順に畳み込む）
    Segtree<std::string, cat, nil> t(std::vector<std::string>{"a", "b", "c"});
    std::string s = t.prod(0, 3);             // "abc"
    t.add(1, "x");                            // 添字 1 が "bx" になる
    s = t.all_prod();                         // "abxc"
}
```

`op` に `const S&` を受け取る関数を指定することもできます。述語を直接渡す `max_right(L, f)` / `min_left(R, f)` ではラムダも使えます。

```cpp
int r2 = seg.max_right(0, [](int s) { return s <= 7; });
```

### 定番の型を使う例

`op` と `e` を書かずに、[Monoid](https://mkr33m.github.io/mkreem_library/Others/Monoid.hpp.html) の定義を使う例です。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/Segtree.hpp"

int main() {
    const std::vector<int> a{5, 2, 7, 2, 9};

    MinSegtree<int> mn(a);
    std::cout << mn.prod(1, 4) << '\n';            // 2。{2, 7, 2} の最小値

    MaxSegtree<int> mx(a);
    std::cout << mx.max_right(0, [](int y) { return y < 7; }) << '\n';  // 2。a[2] = 7 で初めて偽

    // (n, init): i 番目の葉を init(i) で作る
    SumSegtree<long long> sq(5, [](int i) { return 1LL * i * i; });     // {0, 1, 4, 9, 16}
    std::cout << sq.prod(1, 4) << '\n';            // 14

    // 長さだけ: 全葉が単位元 0。add は「現在値との和」
    SumSegtree<long long> cnt(5);
    cnt.add(2, 10);
    cnt.add(2, 5);
    std::cout << cnt.all_prod() << '\n';           // 15

    // 値と最小添字。生の値の配列から作り、set も生の値で行う
    ArgminSegtree<int> am(a);
    auto m = am.all_prod();
    std::cout << m.value << ' ' << m.index << '\n'; // 2 1
    am.set(0, 2);                                   // {2, 2, 7, 2, 9}
    m = am.all_prod();
    std::cout << m.value << ' ' << m.index << '\n'; // 2 0。同値は最小の添字

    // 非可換: f(x) = 2x + 3 のあとに g(x) = 5x + 1 を適用する
    using F = monoid::Affine<long long>;
    AffineSegtree<long long> af(std::vector<F>{F{2, 3}, F{5, 1}});
    std::cout << af.prod(0, 2)(4) << '\n';         // 56。g(f(4)) = 5 * 11 + 1
}
```

出力は次のとおりです。

```text
2
2
14
15
2 1
2 0
56
```

## 操作早見表

$N$ は配列の長さです。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `Segtree()` | 長さ $0$ の空の列を作ります。 | $O(1)$ |
| `Segtree(n)` | 長さ `n`、全要素が `e()` の列を作ります。 | $O(N+1)$ |
| `Segtree(vec)` | `vec` の内容で作ります。 | $O(N+1)$ |
| `Segtree(n, init)` | `init(0)`, `init(1)`, … で $i$ 番目の葉を作ります。 | $O(N+1)$ |
| `size()` / `empty()` | 長さ、長さが $0$ かどうかを返します。 | $O(1)$ |
| `clear()` | 長さを保ったまま、全要素を `e()` に再設定します。 | $O(1+N)$ |
| `get(i)` | 添字 `i` の値を返します。 | $O(1)$ |
| `set(i, s)` | 添字 `i` の値を `s` に置き換えます。 | $O(\log(N+2))$ |
| `add(i, s)` | 添字 `i` の値を `op(get(i), s)` に更新します。 | $O(\log(N+2))$ |
| `prod(l, r)` | $[l,r)$ の積を返します。空区間では `e()` です。 | $O(\log(N+2))$ |
| `all_prod()` | `prod(0, N)` を返します。 | $O(1)$ |
| `max_right<f>(L)` / `max_right(L, f)` | `f(prod(L, r))` が真となる最大の `r` を返します。 | $O(\log(N+2))$ |
| `min_left<f>(R)` / `min_left(R, f)` | `f(prod(l, R))` が真となる最小の `l` を返します。 | $O(\log(N+2))$ |

## 仕様

```cpp
template <typename S, auto op, auto e>
struct Segtree;
```

`op` は結合的な二項演算、`e()` は両側単位元を返す関数です。値を添字の昇順に畳み込むため、交換法則は不要です。

- `op` と `e` は非型テンプレート引数です。関数ポインタ（`S op(S, S)` に限らず `S op(const S&, const S&)` なども可）のほか、定数式として渡せる関数オブジェクトも指定できます。どの形が使えるかは、使用する C++ 規格の非型テンプレート引数の制約に従います。クラス型の関数オブジェクトやラムダを直接渡すには C++20 が必要で、C++17 では関数ポインタを使ってください。
- `op` と `e` は副作用のない純粋な関数とします。
- `op` や述語に、オーバーロードされた関数を名前だけで渡すと、`auto` テンプレート引数からは型を決められません。`static_cast<int (*)(int, int)>(f)` のように関数ポインタへ明示的にキャストして区別してください。

## コンストラクタ

```cpp
Segtree();
Segtree(int siz);
Segtree(const std::vector<S>& vec);
template <class Init> Segtree(std::size_t n, Init init);
```

- `Segtree()` は空の列を作ります。このとき `size() == 0`、`empty()` は真で、`prod(0, 0)` と `all_prod()` は `e()` を返します。
- `Segtree(siz)` は長さ `siz` の単位元列を作ります。すべての葉が `e()` です。
- `Segtree(vec)` は `vec` の内容で初期化します。`op` を $\max(0,N-1)$ 回だけ呼びます。
- `Segtree(n, init)` は、$i$ 番目の葉を `init(i)` で作ります。`init` は `int` を受け取って `S` を返す呼び出し可能なものです。`i = 0, 1, …, n-1` の順に 1 回ずつ呼ばれ、`n = 0` では呼ばれません。`S` の中間配列を作らないので、大きな値を持つ型で便利です。

長さ $N$ は `int` の非負値です（`Segtree(n, init)` の `n` は `std::size_t` で、負数を渡すと巨大な値になり上限超過として扱われます）。通常の 32bit `int` では最大 $2^{30}$ ですが、実際にはそれより先に `vector` の容量やメモリ制限に達します。範囲外の長さ（負数や上限超過）は `std::length_error` を送出します。時間は $O(N+1)$、全体の空間は $O(N+1)$ です。$N$ 以上の最小の $2$ 冪を $P$（$N=0$ では $P=1$）とすると、内部配列の要素数は $P+N$ を偶数に切り上げた値です。葉の不要なパディングは確保しません。

## 操作

```cpp
int size() const;
bool empty() const;
S get(int i) const;
void clear();
void set(int i, S s);
void add(int i, S s);
S prod(int l, int r) const;
S all_prod() const;
template <class F> int max_right(int L, F f) const;
template <auto f> int max_right(int L) const;
template <class F> int min_left(int R, F f) const;
template <auto f> int min_left(int R) const;
```

読み取り操作はすべて `const` です。添字は $0\le i<N$、区間は $0\le l\le r\le N$、$0\le L,R\le N$ で、区間は半開 $[l,r)$ です。範囲外は `assert` で検査します。

- `clear()` は長さ `size()` を変えず、全要素を `e()` に再設定します。内部配列は再確保せず、そのまま使い回します。時間は $O(1+N)$ です。
- `add(i, s)` は `op(get(i), s)` の順で適用します。`s` は右側です。非可換な演算では順序に注意してください。
- `prod` は非可換な演算に対応し、必要なノードだけを左から右の順に `op` で結びます。実際に使うノードが $k$ 個なら `op` は $k-1$ 回です。空区間と全区間は `op` を呼びません。
- 区間の片端が $0$ または $N$ の `prod(0, r)` と `prod(l, N)` は、片側のビットだけを走査します。`prod(l, N)` は末尾の単位元（パディング部分）を含んでもよいので、通常の区間分解より少ないノードで済むことがあります。例えば $N=13$ の `prod(8, 13)` は、実データを含む $1$ ノードだけで `op` を $0$ 回しか呼びません。
- `all_prod()` は $O(1)$ で、`op` を呼びません。

### 境界探索

- `max_right` は、`f(prod(L, r))` が真となる最大の `r`（$L\le r\le N$）を返します。`L == N` なら `N` を返します。
- `min_left` は、`f(prod(l, R))` が真となる最小の `l`（$0\le l\le R$）を返します。`R == 0` なら `0` を返します。
- 述語 `f` は `f(e())` が真で、純粋（副作用なし）であり、区間を広げると真から偽へ高々一度だけ変化する（単調な）ものとします。`f(e())` は `assert` で検査します。
- 時間は $O(\log(N+2))$、補助的に保持する値は $O(1)$ 個です。値 `S` 自体のサイズは別に数えます。

演算、値のコピー、述語の評価は $O(1)$ として計算量を見積もっています。

`set` / `add` は葉から根へ値を再計算します。`S` が整数型のときは、$2$ 段ごとに値が変わっていないかを調べ、変わっていなければその上の計算を省略します。最悪計算量は変わりません。

## 定番の型

```cpp
template <class M> using MonoidSegtree = Segtree<typename M::S, M::op, M::e>;
```

`MonoidSegtree<M>` は、`M::S`、静的関数 `M::op`、`M::e` を持つ任意の型 `M` で使えます。次の別名は、[Monoid](https://mkr33m.github.io/mkreem_library/Others/Monoid.hpp.html) の `monoid::` 型に対応します。同じ `M` を `SWAG<M::S, M::op, M::e>`（[SWAG](https://mkr33m.github.io/mkreem_library/DataStructure/SWAG.hpp.html)）などにも渡せるので、定義を一か所にまとめられます。

### 値そのものを葉にする型

要素の型 `S` は `T` です（`AffineSegtree` だけは `monoid::Affine<T>`）。`vector<S>` で構築し、`set(i, x)` で置き換えます。長さだけで作ると、全葉が次の単位元です。

| 別名 | 積 | 単位元 `e()` |
| --- | --- | --- |
| `MinSegtree<T>` | 最小 | `T` の最大値（浮動小数点では $+\infty$） |
| `MaxSegtree<T>` | 最大 | `T` の最小値（浮動小数点では $-\infty$） |
| `SumSegtree<T>` | 和 | $0$ |
| `ProductSegtree<T>` | 積 | $1$ |
| `GcdSegtree<T>` | 最大公約数 | $0$ |
| `LcmSegtree<T>` | 最小公倍数 | $1$ |
| `AndSegtree<T>` | ビット積 | 全ビットが $1$（`bool` なら `true`） |
| `OrSegtree<T>` | ビット和 | $0$ |
| `XorSegtree<T>` | 排他的論理和 | $0$ |
| `AffineSegtree<T>` | 関数合成（左から適用） | 恒等写像（$a=1$、$b=0$） |

`AffineSegtree<T>` の要素は $f(x)=ax+b$ を表す `monoid::Affine<T>{a, b}` で、`vector<monoid::Affine<T>>` から作ります。`op(f, g)` は $g\circ f$ です。`prod(l, r)` は添字 $l$ の関数から順に適用する合成で、`prod(l, r)(x)` で値を計算します。

### 値から集約値を作る型

葉に持つ集約値 `S` は構造体ですが、構築と `set` には生の値 `T` を渡します。長さだけで作ると、全葉が単位元です。

| 別名 | `S` のメンバ | 単位元 `e()` | 区間 $[l,r)$ の積 |
| --- | --- | --- | --- |
| `MinCountSegtree<T, Count = int>` | `value`, `count` | `value` は `MinSegtree<T>` と同じ単位元、`count` は $0$ | 最小値とその個数 |
| `MaxCountSegtree<T, Count = int>` | `value`, `count` | `value` は `MaxSegtree<T>` と同じ単位元、`count` は $0$ | 最大値とその個数 |
| `ArgminSegtree<T>` | `value`, `index` | `value` は `MinSegtree<T>` と同じ単位元、`index` は $-1$ | 最小値と、その最小の添字 |
| `ArgmaxSegtree<T>` | `value`, `index` | `value` は `MaxSegtree<T>` と同じ単位元、`index` は $-1$ | 最大値と、その最小の添字 |
| `MaxSubarraySegtree<T, AllowEmpty = false>` | `sum`, `pref`, `suff`, `best`, `empty` | `empty` が真 | 最大部分区間和（`best`） |

- 構築には `vector<T>` を渡します。`set(i, x)` は `x` から添字 `i` の葉を作って置き換えます。`Argmin` / `Argmax` の `index` は、木全体での添字 `i` です。
- すでに集約値の列がある場合は、`monoid::make_leaves<M>(a)` で作った `vector<M::S>` を渡す構築もできます（`Segtree(vec)` と同じ扱いです）。
- `add(i, s)` の `s` は、生の値ではなく集約値 `S` です。たとえば `ArgminSegtree` では `add(i, monoid::Argmin<T>::leaf(x, i))` が「最小値を更新する」操作になります。
- 同じ値が複数あるとき、`ArgminSegtree` / `ArgmaxSegtree` は演算順によらず最小の添字を返します。区間が空なら `index` は `-1` です。
- `MinCountSegtree` / `MaxCountSegtree` の空区間は `count = 0` です。`count` が溢れない型を `Count` に指定してください。
- `MaxSubarraySegtree` は、既定では空でない部分区間だけを候補にします。`AllowEmpty = true` なら空の部分区間も候補になり、`best` は $0$ 以上です。空区間の積は `empty` が真で、`best` は $0$ です。空かどうかは `empty` で判定してください。

### 使い方の注意

- 浮動小数点の `Min` / `Max` は NaN を扱えません。整数では `MinSegtree<int>` の単位元が `INT_MAX` なので、`INT_MAX` の要素と空区間は積の値だけでは区別できません。区別が必要なら `ArgminSegtree` を使います。
- `GcdSegtree` / `LcmSegtree` の要素は非負整数に限ります。負数は `Gcd` / `Lcm` の `op` が呼ばれたときにだけ `assert` で検査します（`NDEBUG` では検査しません）。単一の葉だけを扱う操作では `op` を呼ばないことがあり、その場合は負数が検出されません。
- `LcmSegtree` は、積が `T` に収まらないと `std::overflow_error` を送出します。木の根は全要素の最小公倍数なので、構築や `set` のときに全体の最小公倍数が収まっていなければなりません。全体に `0` が含まれていても、子の区間の最小公倍数が溢れる場合があるため、`0` の有無によらず、更新で計算される途中の値（各節点の区間の最小公倍数）がすべて `T` に収まっている必要があります。
- `LcmSegtree` の `set` / `add` で `std::overflow_error` が送出された場合、木は更新前の状態に戻り、区間積と葉の値は整合したまま使い続けられます。
- `SumSegtree<int>` などの整数では、任意の区間の積（全体の和を含みます）が `T` に収まる型を選んでください。内部のノードはクエリされなくても計算されます。

## 応用: 直前・直後の 1 を探す

要素が `0` / `1` で、`op` がビット和（OR）のとき、述語 `x == 0` に対する境界探索は「次に `1` がある位置」「前に `1` がある位置」の探索になります（[Predecessor Problem](https://judge.yosupo.jp/problem/predecessor_problem)）。

```cpp
int unite(int x, int y) { return x | y; }
int zero() { return 0; }
bool vacant(int x) { return x == 0; }

// Segtree<int, unite, zero> seg(a);  a[i] は 0 または 1
int nxt = seg.max_right<vacant>(k);       // k 以上で最小の 1 の位置。なければ N
int prv = seg.min_left<vacant>(k + 1) - 1; // k 以下で最大の 1 の位置。なければ -1
```

例えば `a = {0, 1, 0, 0, 1}` のとき、$k=2$ では `nxt` が $4$、`prv` が $1$ です。

## 注意

- 整数の加算などでのオーバーフローは、呼び出し側の責任です。値の範囲に合わせて `S` を選んでください。
- 定番の型の単位元や、非負・溢れの制約は、[Monoid](https://mkr33m.github.io/mkreem_library/Others/Monoid.hpp.html) の定義に従います。

## Verify

- 区間和: Library Checker Point Add Range Sum（`tests/verify/segtree/point_add_range_sum.test.cpp`）
- 区間合成: Library Checker Point Set Range Composite（`tests/verify/segtree/point_set_range_composite.test.cpp`）
- 境界探索: Library Checker Predecessor Problem（`tests/verify/segtree/predecessor_problem.test.cpp`）
- 最大値の `MaxSegtree` と `max_right`: AtCoder Library Practice Contest J Segment Tree（`tests/verify/monoid/practice2_j.test.cpp`）
- 最小値の `MinSegtree`（長さだけで構築）: AOJ DSL_2_A Range Minimum Query（`tests/verify/monoid/DSL_2_A.test.cpp`）
