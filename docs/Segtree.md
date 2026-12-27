---
title: Segtree
documentation_of: //DataStructure/Segtree.hpp
---

## 概要

一点ずつ値が変わる配列で、区間和や区間合成などのモノイドの積を求めます。`set` は値を置き換え、`add` は現在値に演算を適用し、`prod(l, r)` は半開区間 $[l,r)$ の積を返します。`max_right` / `min_left` は、述語が成り立つ限界の位置を二分探索します。演算は非可換でもかまいません。C++17 以降で使えます。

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

## 操作早見表

$N$ は配列の長さです。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `Segtree()` | 長さ $0$ の空の列を作ります。 | $O(1)$ |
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
```

- `Segtree()` は空の列を作ります。このとき `size() == 0`、`empty()` は真で、`prod(0, 0)` と `all_prod()` は `e()` を返します。
- `Segtree(siz)` は長さ `siz` の単位元列を作ります。
- `Segtree(vec)` は `vec` の内容で初期化します。`op` を $\max(0,N-1)$ 回だけ呼びます。

長さ $N$ は `int` の非負値です。通常の 32bit `int` では最大 $2^{30}$ ですが、実際にはそれより先に `vector` の容量やメモリ制限に達します。範囲外の長さ（負数や上限超過）は `std::length_error` を送出します。時間は $O(N+1)$、全体の空間は $O(N+1)$ です。$N$ 以上の最小の $2$ 冪を $P$（$N=0$ では $P=1$）とすると、内部配列の要素数は $P+N$ を偶数に切り上げた値です。葉の不要なパディングは確保しません。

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

## Verify

- 区間和: Library Checker Point Add Range Sum（`tests/verify/segtree/point_add_range_sum.test.cpp`）
- 区間合成: Library Checker Point Set Range Composite（`tests/verify/segtree/point_set_range_composite.test.cpp`）
- 境界探索: Library Checker Predecessor Problem（`tests/verify/segtree/predecessor_problem.test.cpp`）
