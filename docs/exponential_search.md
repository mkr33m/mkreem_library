---
title: exponential_search
documentation_of: //Algorithm/exponential_search.hpp
---

## 概要

上限が未知のとき、`start` から右に探索幅を倍増し、真偽の切り替わりを探します。最初の真には `unbounded_first_true`、最後の真には `unbounded_last_true` を使います。開始点と異なる判定の位置が必要なら `exponential_search` です。

## 使用例

```cpp
#include "Algorithm/exponential_search.hpp"
#include <cassert>
#include <cmath>

int main() {
    auto enough = [](long long x) { return (__int128)x * x >= 1000000000000LL; };
    assert(exponential_search(0LL, enough) == 1000000);
    assert(unbounded_first_true(2000000LL, enough) == 2000000);
    auto [ok, ng] = exponential_search_bounds(0LL, enough).value();
    assert(ok == 1048576 && ng == 524288);
    assert(bisect_value(ok, ng, enough) == 1000000);
    assert(unbounded_last_true(0, [](int x) { return x <= 37; }) == 37);
    auto t = exponential_search_real(0., [](double x) { return x * x >= 2; });
    assert(t && std::abs(*t - std::sqrt(2.)) < 1e-12);
}
```

## 操作早見表

全関数とも引数の端点を変更せず、結果を `std::optional` で返します。範囲は開始点から型の最大有限値までで、両端を含みます。

| 呼び出し | 判定の向き | 結果 |
| --- | --- | --- |
| `exponential_search_bounds(start, f, step = 1)` | どちらでも可 | 変化を挟む `(真側, 偽側)`。整数・実数に対応 |
| `exponential_search(start, f)` | どちらでも可 | `f(start)` と異なる最初の整数 |
| `unbounded_first_true(start, f)` | 偽から真 | 最初の真。開始点が真なら `start` |
| `unbounded_last_true(start, f)` | 真から偽 | 最後の真。全域で真なら型の最大値 |
| `exponential_search_real(start, f, step = 1, itr = 80, abs_eps = 0, rel_eps = 0)` | どちらでも可 | `f(start)` と異なる側の境界の近似値 |

`exponential_search`、`exponential_search_real`、`exponential_search_bounds` は判定が変化しなければ `std::nullopt` です。`unbounded_first_true` と `unbounded_last_true` は真の位置がなければ `std::nullopt` です。

## 制約と計算量

- `f` は高々 1 回だけ真偽が変化し、型の上限を含めて評価できる必要があります。整数は `bool` を除きます。実数の開始点と初期幅は有限、`step` は正です。不正な入力には `std::invalid_argument` を送出します。
- 初期幅を $s$ として、開始点からの距離を $s,2s,4s,\ldots$ と広げます。型の上限で打ち切り、実数で加算しても進まないときは次の表現可能な値に進みます。
- 境界までの距離を $D$ とし、境界がなければ上限までとします。区間の決定は $O(1+\log(1+D/s))$ 回の判定、整数版全体は $O(1+\log(1+D))$ 回です。実数ではさらに最大 `itr` 回の [二分探索](bisect.hpp.html) を行い、絶対・相対誤差の指定も同じです。追加空間は $O(1)$ です。
