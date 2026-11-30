---
title: LazySegtree_arith
documentation_of: //DataStructure/LazySegtree_arith.hpp
---

## 概要

ACL の遅延セグメント木を使い、区間を等差数列で上書きして区間最大値・最小値・和を管理します。以下の宣言は名前空間 `arith` に属します。ACL をインクルードパスに含める必要があります。

## 型と作用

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

## コンストラクタ

```cpp
template <typename T>
struct LazySegtree_arith : lazy {
    using lazy::lazy;
    LazySegtree_arith(int N);
    LazySegtree_arith(std::vector<T> v);

    void apply(int l, int r, F f);
    void apply_idx(int l, int r, F f);
};
```

`N` を渡すとゼロ列、`v` を渡すとその値で初期化します。`T` の値はリスト初期化で `ll` に変換可能である必要があります。基底から継承した `std::vector<S>` 版を使う場合は、各葉の端点を $[i,i+1)$ とします。空の木も構築できます。構築時間と空間は $O(N+1)$ です。

## 区間更新

- `apply` は各 $i\in[l,r)$ に $a(i-l)+b$ を代入します。$0\le l\le r\le N$ かつ $l<N$ が必要です。空区間でも内部で `get(l)` を呼びます。
- `apply_idx` は現行実装では `apply` と同じ相対添字の更新です。制約も `apply` と同じです。絶対添字 $i$ に対する $ai+b$ を指定する場合は、基底型 `lazy` の区間 `apply` を呼びます。

いずれも $O(\log(N+1))$ 時間です。端点を番兵と区別できるよう $0\le N<\texttt{INF}$ とし、内部の `int` および `ll` の計算が途中式を含めて各型の範囲に収まる必要があります。集計する値は $[-\texttt{LLINF},\texttt{LLINF}]$ に収めます。空区間の番兵に対して恒等作用以外の `mapping` を直接呼ぶと、正しい空区間の集計になりません。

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
