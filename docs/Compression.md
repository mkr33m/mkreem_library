---
title: Compression
documentation_of: //Algorithm/Compression.hpp
---

## 概要

座標圧縮です。値を「異なる値の中での小さい順の順位」（$0$ 始まり）に置き換えます。値の大小関係と等しさは保たれます。比較できる型なら何でも扱えます（`int`、`long long`、`std::string`、`std::pair` など）。使い分けは次のとおりです。

| 目的 | 使うもの |
| --- | --- |
| 配列 1 本を順位に置き換えるだけ | `compress(a)` |
| 順位から元の値も引きたい | `compress_with_values(a)`、または `Compression` |
| 別の配列・クエリの値も同じ表で変換したい、元の値の位置を二分探索したい | `Compression` |
| 複数の配列をまとめて 1 つの表にしたい | `Compression(a, b, ...)` |

C++17 以降で使えます。

## 使用例

```cpp
#include <vector>
#include "Algorithm/Compression.hpp"

int main() {
    std::vector<int> a = {30, 10, 30, -5, 10};

    std::vector<int> id = compress(a);                // {2, 1, 2, 0, 1}
    auto [rank, values] = compress_with_values(a);    // rank == id, values == {-5, 10, 30}

    Compression<int> comp(a);
    int sz = comp.size();                             // 3
    int v = comp[2];                                  // 30
    int i10 = comp.index(10);                         // 1
    int i20 = comp.index(20);                         // -1（20 は含まれない）
    int lo = comp.lower_bound(20);                    // 2（20 以上で最小の値 30 の順位）
    int hi = comp.upper_bound(10);                    // 2（10 より大きい最小の値 30 の順位）
    std::vector<int> enc = comp.encode({10, 99});     // {1, -1}
    std::vector<int> dec = comp.decode({0, 2});       // {-5, 30}

    // 複数の配列を 1 つの表にまとめる
    std::vector<int> xs = {5, 1}, ys = {3, 1};
    Compression<int> both(xs, ys);                    // values() == {1, 3, 5}
    int pos = both.index(3);                          // 1

    (void)sz; (void)v; (void)i10; (void)i20; (void)lo; (void)hi;
    (void)enc; (void)dec; (void)pos;
}
```

## 操作早見表

$n$ は配列の長さ、$m$ は異なる値の個数です。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `compress(a)` | `a[i]` の順位を並べた `std::vector<int>` を返します。空なら空です。 | 下記参照 |
| `compress_with_values(a)` | `{順位, 昇順で重複なしの値}` の組を返します。 | 下記参照 |
| `Compression(a)` | `a` の値（重複を除いて昇順）から表を作ります。 | $O(n\log n)$（整列済みなら $O(n)$） |
| `Compression(a, b, ...)` | 2 本以上の `std::vector<T>` を連結して表を作ります。 | 全体の長さを $n$ として同上 |
| `size()` / `empty()` | 異なる値の個数 $m$、それが $0$ かを返します。 | $O(1)$ |
| `values()` | 昇順で重複のない値の `const` 参照を返します。 | $O(1)$ |
| `comp[i]` | 順位 `i` の値を返します。$0\le i<m$。 | $O(1)$ |
| `lower_bound(x)` | `x` 以上の最小の値の順位を返します。なければ $m$。 | $O(\log m)$ |
| `upper_bound(x)` | `x` より大きい最小の値の順位を返します。なければ $m$。 | $O(\log m)$ |
| `index(x)` | `x` の順位を返します。含まれなければ $-1$。 | $O(\log m)$ |
| `contains(x)` | `index(x) >= 0` かを返します。 | $O(\log m)$ |
| `encode(a)` | 各要素に `index` を適用します。含まれない要素は $-1$ です。 | $O(n\log m)$ |
| `decode(ids)` | 各順位を値に戻します。 | $O(n)$ |

## 仕様と注意

- 型 `T` には `operator<` だけが必要です。等しいとは `!(x < y) && !(y < x)` のことで、`operator==` は使いません。
- **順位の定義**: 同じ値は同じ順位です。値が $m$ 種類なら順位は $0,\dots,m-1$ で、全体で隙間がありません。
- **半開区間**: 値の閉区間 $[x,y]$ に入る要素の順位は、半開区間 $[\mathrm{lower\_bound}(x),\ \mathrm{upper\_bound}(y))$ です。`index` は含まれない値に対して $-1$ を返すので、`encode` の結果を配列の添字に使う前に確認してください。
- **範囲外・失敗値**: `comp[i]` と `decode` は `i` が範囲外だと `assert` に失敗します。`lower_bound` / `upper_bound` は該当する値がないとき $m$ を返すので、そのまま `comp[...]` に渡せません。空の `Compression` では `size() == 0` で、`index` は $-1$、`lower_bound` / `upper_bound` は $0$ です。
- **表は固定**: 構築後に値を追加できません。クエリの値を後から加えるときは、はじめから全部を `Compression(a, b, ...)` に渡すか、全部連結した 1 本の配列を使います。
- **配列の長さ**: `int` の範囲に収まる必要があります（`assert`）。

### `compress` の計算量

結果は常に同じですが、型や入力の形によって内部の方法を切り替えます。

- すでに昇順に並んでいれば $O(n)$ です。
- 整数型（`bool` を除く 8 バイト以下）で、値域の幅が $2n$ 未満なら、整列も二分探索も使わず $O(n+\text{値域})$ です。
- 整数型で $n\ge 1024$ なら、基数ソートで $O(n\cdot\text{バイト数})$ です。
- それ以外（`std::string`、小さい $n$ など）は比較による整列で $O(n\log n)$ 回の比較です。

追加の領域は $O(n)$ です（値域が狭い場合の表も $2n$ 以下の大きさです）。`Compression` の構築は整列済みかを先に調べ、整列済みでなければ `std::sort` します。

## Verify

- ABC213 C「Reorder Cards」: 行と列をそれぞれ `compress` して、$1$ 始まりに直して出力します（`tests/verify/array_tools/abc213_c.test.cpp`）。
- 回帰テスト: `tests/array_tools.cpp`（`int`、`long long` の極値、`std::string`、`vector<bool>`、値域の広さ別の乱数列、複数配列の構築）。
