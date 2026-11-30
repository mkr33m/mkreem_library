---
title: TopkSumStructure
documentation_of: //DataStructure/TopkSumStructure.hpp
---

## 概要

多重集合の小さい方または大きい方から $\min(k,n)$ 個の和を管理します。$n$ は削除されていない要素数です。二つのヒープに選択済みと未選択の要素を分け、削除は別のヒープに予約できます。

```cpp
template< typename T, typename Compare = std::less<T>, typename RCompare = std::greater<T>>
struct TopkSumStructure;
template <typename T>
using MinTopkSum = TopkSumStructure<T, std::less<T>, std::greater<T>>;
template <typename T>
using MaxTopkSum = TopkSumStructure<T, std::greater<T>, std::less<T>>;
```

既定では小さい方を選びます。`Compare` と `RCompare` は既定構築でき、互いに逆向きで `==` と整合する順序とします。`T` は `T(0)`, `+=`, `-=` を備え、生成される中間和を表現できる必要があります。

## コンストラクタと操作

```cpp
TopkSumStructure(int k);
void insert(T x);
void erase(T x);
T sum() const;
void set_k(int k_);
int get_k() const;
int size() const;
```

コンストラクタは空集合を作ります。$k,k_\mathrm{new}\ge0$。`insert` は `x` を一個追加し、`erase` は現に存在する `x` を一個削除します。`set_k` は選択個数を変更します。`sum`, `get_k`, `size` はそれぞれ現在の和、設定された $k$、現在の要素数を返し、$O(1)$ 時間です。

保持空間は予約削除分を含むヒープの総要素数 $H$ に対し $O(H+1)$ です。遅延削除の後処理をその削除操作に課金すると、`insert`, `erase` は償却 $O(\log(H+2))$、`set_k` は償却 $O(1+d\log(H+2))$ 時間です。$d$ は変更前後で選択数 $\min(k,n)$ が変わる量です。一回の操作で後処理が集中する場合は $O((H+1)\log(H+2))$ 時間かかり得ます。
