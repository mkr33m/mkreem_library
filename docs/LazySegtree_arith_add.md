---
title: LazySegtree_arith_add
documentation_of: //DataStructure/LazySegtree_arith_add.hpp
---

## 概要

既存の値を保ち、区間に等差数列を**足して**区間和を求めます。`apply(l, r, {a, b})` は左端に $b$、次に $a+b$ を足します。最大値・最小値も必要な上書き更新には `LazySegtree_arith` を使います。

## 使用例

```cpp
#include "DataStructure/LazySegtree_arith_add.hpp"

arith_add::LazySegtree_arith<long long> seg(std::vector<long long>{1, 1, 1, 1});
seg.apply(1, 4, {2, 5});  // {1, 6, 8, 10}
auto sum = seg.prod(1, 4).sum;  // 24
seg.apply_idx(1, 4, {0, -1});  // {1, 5, 7, 9}

arith_add::LazySegtree_arith<long long> zero(4);  // {0, 0, 0, 0}
zero.apply_idx(1, 3, {3, 1});  // 添字 1, 2 に 3i+1 を足す: {0, 4, 7, 0}
auto value = zero.get(2).sum;  // 7
```

## 型と作用

型と関数は名前空間 `arith_add` に属します。基底は [LazySegtree](LazySegtree.hpp.html)（`DataStructure/LazySegtree.hpp`）で、ヘッダーを include すれば足ります。

```cpp
struct S { ll sum; int l, r; };
struct F { ll a, b; };

S op(S L, S R);
S e();
S mapping(F f, S s);
F composition(F f, F g);
F id();

using lazy = LazySegtree<S, op, e, F, mapping, composition, id>;
```

`S` は連続区間 $[l,r)$ とその集計です。`op` は隣接区間を結合し、和を加算します。`e()` は番兵 `{0LL, INF, -INF}` です。

`mapping` は非空区間 $[l,r)$ 上の各添字 $i$ に $a i+b$ を加えた集計を返します。ここで $i$ は木全体での絶対添字です。添字和 $(l+r-1)(r-l)/2$ を `ll` で求め、`sum + a * 添字和 + b * (r-l)` を `__int128` で計算して `ll` に戻します。`{a, b} = {0, 0}` の作用と空区間 ($l\ge r$) は集計をそのまま返します。`composition(f, g)` は係数を成分ごとに足し、`id()` は `{0, 0}` です。各操作は $O(1)$ 時間です。

## コンストラクタ

```cpp
template <typename T>
struct LazySegtree_arith : lazy {
    using lazy::lazy;
    LazySegtree_arith(int N);
    LazySegtree_arith(const std::vector<T>& v);

    void apply(int l, int r, F f);
    void apply_idx(int l, int r, F f);
};
```

`N` を渡すとゼロ列、`v` を渡すとその値で初期化します。どちらも葉を直接構築して `LazySegtree` の基底に渡すため、完成した木を複製しません。単一の `S` を全葉に複製する初期化 `LazySegtree_arith(int, const S&)` は葉ごとに端点が違うので使えません（`delete` 済み）。`v` の要素は代入形式の初期化で `ll` に暗黙変換できる型 `T` とします。基底から継承した `std::vector<S>` 版を使う場合は、各葉の端点を $[i,i+1)$ とします。空の木も構築できます。構築時間と空間は $O(N+1)$ です。独自コンストラクタ（`N` または `v` を渡す版）は `assert` で $N<\texttt{INF}$ を検査します。基底から継承した `std::vector<S>` 版ではこの検査をしないため、呼び出し側で守ってください。

## 区間更新

- `apply` は各 $i\in[l,r)$ に $a(i-l)+b$ を加算します。$0\le l\le r\le N$ とし、空区間は変更しません。
- `apply_idx` は各 $i\in[l,r)$ に $ai+b$ を加えます。$0\le l\le r\le N$ で、空区間も有効です。

いずれも $O(\log(N+1))$ 時間です。端点を番兵と区別できるよう $0\le N<\texttt{INF}$ とします（$\texttt{INF}=1000390039$）。これは基底の `LazySegtree` の上限 $N\le2^{30}$ より厳しい条件です。区間和、作用の合成後の係数、`apply` の内部で求める $b-al$ は `ll` に収めます。`mapping` の添字和 $(l+r-1)(r-l)/2$ は、$l+r-1$ と $r-l$ の偶奇が異なるため分子が常に偶数で、$N<\texttt{INF}$ なら分子が $2^{61}$ 未満となり `ll` で正確に求まります。係数との積 $a\cdot$(添字和)、$b(r-l)$ と `sum` への加算は `__int128` で行うので、各項が `ll` を超えても、互いに打ち消し合って最終値が `ll` に収まれば正しい結果になります。`apply` の $b-al$ も `__int128` で求めて `ll` に戻します。`composition` の係数の加算は `ll` のままなので、合成後の係数が収まるようにしてください。`mapping` は空区間の集計をそのまま返します。

`apply` は内部で係数 $b$ を $b-al$ に直して絶対添字の作用にします。そのため `apply` と `apply_idx` は同じ区間に混在して使えます。`apply` で空区間 ($l=r$) を指定したときは何も変更しません。

## LazySegtree から継承する操作

```cpp
void set(int p, const S& x);
S get(int p) const;
S prod(int l, int r) const;
S all_prod() const;
template <auto pred> int max_right(int l);
template <class Pred> int max_right(int l, Pred pred);
template <auto pred> int min_left(int r);
template <class Pred> int min_left(int r, Pred pred);
```

`set` は点の値を置き換え、`get` は点の値を返します。$0\le p<N$ で、`set` の `x` には端点 `p, p+1` と一貫した集計値を指定します。`prod` は $0\le l\le r\le N$ の区間の集計を返し、空区間なら `e()` を返します。`all_prod` は列全体の集計を返します。

`max_right` は固定した左端から条件 `pred` を満たす最大の右端、`min_left` は固定した右端から条件を満たす最小の左端を返します。端点は $[0,N]$ に属し、`pred(e())` は真で、対象区間を伸ばすと真から偽に高々一度だけ変わる、副作用のない述語とします。

`all_prod` は $O(1)$ 時間、その他は $O(\log(N+1))$ 時間です。基底の `apply(int p, const F& f)` と `apply(int l, int r, const F& f)` は派生側の名前で隠れます（派生側の `apply` と `apply_idx` は `F` を値渡しします）。基底型 `lazy` を通して直接呼ぶ場合、作用の係数は絶対添字に対する指定です。
