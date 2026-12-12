---
title: Lazy Doubling
documentation_of: //Algorithm/LazyDoubling.hpp
---

## 概要

頂点番号が有限範囲にある一方で、問い合わせる頂点・回数の組が限定される場合の遅延ダブリングです。遷移関数版では構築時に遷移さえ評価しません。

## 使用例

```cpp
#include "Algorithm/LazyDoubling.hpp"

const LazyDoubling<> db(1000000000, [](int v) { return v / 2; });
int dest = db.to(123456, UINT64_MAX); // 0

constexpr auto add = [](int x, int y) { return x + y; };
constexpr auto zero = [] { return 0; };
LazyDoubling<int, add, zero> agg({1, 2, -1}, {10, 20, 30});
auto [v, sum] = agg.jump(0, 5); // -1, 60
```

## 構築・操作

`LazyDoubling<S=void, op=nullptr, e=nullptr>` として、遷移配列 P（モノイド版は値配列 V も）、または頂点数 N とコールバック `f(int)`（モノイド版は値関数も）を指定します。遷移先は -1 または頂点番号の範囲内とします。-1 は吸収状態・単位元として扱います。配列版は値をコピーして保持します。関数版は到達時に遷移先を検査します。

`next_vertex(v)`、`to(v,k)`、`jump(v,k)`、モノイド版の `prod(v,k)`・`prod(v,l,r)` を提供します。回数は非負の `uint64_t`。さらに `size()`、`cached_states(b)`、`cached_entries()`、`clear_cache()` を提供します。const 問い合わせでもキャッシュを更新するので、同時アクセスには外部同期が必要です。

## 計算量

配列版の構築に $O(N)$ 時間・空間、関数版の構築は頂点数に依存しません。各問い合わせの平均時間は新規キャッシュ組数を $M$ として $O(M+1+\operatorname{popcount}(k))$、キャッシュ空間は全登録数に比例します。終点のない新規状態を多く通過する最初の問い合わせは重くなる可能性があります。
