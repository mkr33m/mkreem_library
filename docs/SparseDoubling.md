---
title: Sparse Doubling
documentation_of: //Algorithm/SparseDoubling.hpp
---

## 概要

状態が整数の連続範囲に収まらない、あるいは状態空間が極めて大きい場合に、ハッシュ表で必要になった状態・段のみをメモ化します。

## 使用例

```cpp
#include "Algorithm/SparseDoubling.hpp"

SparseDoubling<long long> db([](long long x) { return x / 2; });
auto v = db.to(1000000000000000000LL, 1000000); // 0

constexpr auto add = [](int a, int b) { return a + b; };
constexpr auto zero = [] { return 0; };
SparseDoubling<long long, int, add, zero> agg(
    [](long long x) { return x / 2; },
    [](long long x) { return int(x % 2); });
auto [dest, bits] = agg.jump(15, 4); // 0, 4
```

## 構築と操作

`SparseDoubling<State, S=void, op=nullptr, e=nullptr, Hash=std::hash<State>>` として、遷移関数を、モノイド版ではさらに元の状態での値を返す関数を渡します。状態はコピー、等値比較、ハッシュ化可能である必要があります。関数は決定的かつ不変とします。値は既定構築不要です。終端を使いたい場合は吸収状態と、その状態の単位元をコールバックで指定します。

| 操作 | 意味 |
| --- | --- |
| `next_vertex(v)` | 直後の状態 |
| `to(v,k)` | k 回移動した先 |
| `jump(v,k)` | 移動先または（移動先、区間積） |
| `prod(v,k)`, `prod(v,l,r)` | 訪問順の積、半開区間の積（モノイド版） |
| `cached_states(b)` | 指定段のキャッシュ登録数 |
| `cached_entries()` | 全段のキャッシュ登録数 |
| `clear_cache()` | 全メモを解放（遷移・値は変更しない） |

回数は非負の `uint64_t` です。問い合わせは const でも可能ですが内部キャッシュを更新します。外部同期なしで同時に問い合わせてはいけません。

## 計算量

構築時は状態空間全体に対応する配列を確保しません。未登録の組を再帰的に分割して計算し、登録後はハッシュ表による平均定数時間で取得します。クエリ当たり新規登録数を $M$ とすると平均 $O(M+1+\operatorname{popcount}(k))$ 時間で、空間はその時点までの全登録数に比例します。初回は $M$ が大きくなることがあり、任意の遷移で必ず対数時間になるわけではありません。
