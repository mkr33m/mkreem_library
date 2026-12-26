---
title: LazySegtree_arith
documentation_of: //DataStructure/LazySegtree_arith.hpp
---

## 概要

区間の値を等差数列で**上書き**し、その後の最大値・最小値・区間和を求めます。`apply` は区間の左端を基準にし、`apply_idx` は配列全体の添字を基準にします。既存の値に足し込みたい場合は `LazySegtree_arith_add` を使います。

## 使用例

```cpp
#include "DataStructure/LazySegtree_arith.hpp"

arith::LazySegtree_arith<long long> seg(5);  // {0, 0, 0, 0, 0}
seg.apply(1, 4, {2, 5});                    // {0, 5, 7, 9, 0}
auto s = seg.prod(1, 4);                     // s.min == 5, s.max == 9, s.sum == 21
seg.apply_idx(1, 4, {2, 5});                 // {0, 7, 9, 11, 0}

arith::LazySegtree_arith<long long> init(std::vector<long long>{3, 1, 4});
auto total = init.all_prod();                // total.min == 1, total.max == 4, total.sum == 8
init.apply(0, 3, {0, 7});                    // {7, 7, 7}。all_prod().sum == 21
```

## 型と作用

型と関数は名前空間 `arith` に属します。ACL をインクルードパスに含めてください。

```cpp
struct S { ll max, min, sum; int l, r; };
struct F { ll a, b; };

S op(S L, S R);
S e();
S mapping(F f, S s);
F composition(F f, F g);
F id();

using lazy = atcoder::lazy_segtree<S, op, e, F, mapping, composition, id>;
```

`S` は連続区間 $[l,r)$ とその集計です。`op` は隣接区間を結合し、最大・最小を比較して和を加算します。`e()` は番兵 `{-LLINF, LLINF, 0LL, INF, -INF}` です。

`mapping` は非空区間上の各添字 $i$ に $a i+b$ を代入した集計を返します。`composition(f, g)` は `g` の後に `f` を適用する作用で、`f.a == LLINF` なら `g`、それ以外なら `f` を返します。`id()` は `{LLINF, LLINF}` で、`a == LLINF` は恒等作用として予約されています。各操作は $O(1)$ 時間です。

`mapping` の `F{a, b}` の添字 $i$ は、区間 $[l,r)$ 内の絶対添字です。`apply` は `b` を $b-al_0$（$l_0$ は指定した左端）に直してから渡すので、相対添字の指定も同じ式で扱えます。`mapping` は次のように集計します。$n=r-l$ とします。

- 空区間（`s.l >= s.r`、`e()` を含む）と `a == LLINF` は、`s` をそのまま返します。
- `a == 0` は定数代入です。最大・最小は `b`、和は $bn$ で、添字和は計算しません。
- それ以外は、$a<0$ なら最大と最小が入れ替わり、最大・最小は端点 $l, r-1$ の値 $ai+b$ です。
- 和は $a\sum_{i=l}^{r-1} i + bn$ です。添字和 $(l+r-1)(r-l)/2$ は `ll` で求めます。$0\le l<r<\texttt{INF}$ なら分子は $2\times10^{18}$ 未満で `ll` に収まります。$l+r-1$ と $r-l$ は和が奇数なので一方が偶数で、分子は必ず偶数となり、2 で割り切れます。係数との積と $bn$ の加算は `__int128` で行い、最後に `ll` へ戻します。途中で `ll` を超えても、最終値が `ll` に収まれば相殺されて正しい値になります。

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

`N` を渡すとゼロ列、`v` を渡すとその値で初期化します。どちらも各葉 $i$ を `S{x, x, x, i, i + 1}` として作った列を基底の `std::vector<S>` 版に直接渡して構築します。`T` の値は `ll` に暗黙に変換できる必要があります。基底から継承した `std::vector<S>` 版を使う場合は、各葉の端点を $[i,i+1)$ とします。空の木も構築できます。構築時間と空間は $O(N+1)$ です。要素数は `INF` 未満とします（`assert` で検査するのは、この独自コンストラクタだけです）。同梱の ACL は内部で `int` の `2 * size` を使うため、32bit の `int` では $N\le2^{29}$ も必要です。

## 区間更新

- `apply` は各 $i\in[l,r)$ に $a(i-l)+b$ を代入します。$0\le l\le r\le N$ とし、空区間は変更しません。
- `apply_idx` は各 $i\in[l,r)$ に $ai+b$ を代入します。$0\le l\le r\le N$ とし、空区間は変更しません。

係数 $a$ が `LLINF` の `F`（`id()`）は恒等作用で、どちらも何もしません。$a=-\texttt{LLINF}$ のように $a\ne\texttt{LLINF}$ なら通常の作用として扱います。

いずれも $O(\log(N+1))$ 時間です。端点を番兵と区別できるよう $0\le N<\texttt{INF}$ とし、さらに同梱の ACL 内部の `int` の `2 * size` のため、32bit の `int` では $N\le2^{29}$ とします。値は $[-\texttt{LLINF},\texttt{LLINF}]$ に収め、区間和と `apply` の内部で求める $b-al$ は `ll` に収めます。$a l$ や $a\sum i$ 自体は `ll` を超えてもかまいません。`mapping` は空区間の集計をそのまま返します。

## ACL から継承する操作

```cpp
void set(int p, S x);
S get(int p);
S prod(int l, int r);
S all_prod();
template <bool (*g)(S)> int max_right(int l);
template <class G> int max_right(int l, G g);
template <bool (*g)(S)> int min_left(int r);
template <class G> int min_left(int r, G g);
```

`set` は点の値を置き換え、`get` は点の値を返します。$0\le p<N$ で、`set` の `x` には端点 `p, p+1` と一貫した集計値を指定します。`prod` は $0\le l\le r\le N$ の区間の集計を返し、空区間なら `e()` を返します。`all_prod` は列全体の集計を返します。

`max_right` は固定した左端から条件 `g` を満たす最大の右端、`min_left` は固定した右端から条件を満たす最小の左端を返します。端点は $[0,N]$ に属し、`g(e())` は真で、対象区間を伸ばすと真から偽に高々一度だけ変わる、副作用のない述語とします。

`all_prod` は $O(1)$ 時間、その他は $O(\log(N+1))$ 時間です。基底の `apply(int p, F f)` と `apply(int l, int r, F f)` は派生側の名前で隠れます。基底型 `lazy` を通して直接呼ぶ場合、作用の係数は絶対添字に対する指定です。
