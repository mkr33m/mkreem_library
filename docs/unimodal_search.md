---
title: unimodal_search
documentation_of: //Algorithm/unimodal_search.hpp
---

## 概要

単峰関数の最適な位置だけなら `argmin_int` や `argmax_real`、値も必要なら `minimize_int` や `maximize_real` を使います。整数の最適解が複数ある場合、`argmin_range` と `argmax_range` で全体を半開区間として取得できます。

## 使用例

```cpp
#include "Algorithm/unimodal_search.hpp"
#include <cassert>
#include <cmath>

int main() {
    auto f = [](int x) { return x < 10 ? 10 - x : (x > 20 ? x - 20 : 0); };
    auto [l, r] = argmin_range(0, 100, f);
    assert(l == 10 && r == 21);  // [10, 21)
    assert(argmin_int(0, 100, f, SearchTie::Right) == 20);
    assert(minimize_int(0, 100, f) == std::make_pair(10, 0));
    auto [x, value] = maximize_real(0., 8., [](double t) { return -(t - 3) * (t - 3); });
    assert(std::abs(x - 3) < 1e-9 && std::abs(value) < 1e-15);
}
```

## 操作早見表

各関数の先頭 3 引数は `l, r, f` です。整数は半開区間 $[l,r)$、実数は閉区間 $[l,r]$ を使い、端点は変更しません。

| 最小化 | 最大化 | 戻り値 |
| --- | --- | --- |
| `argmin_int` | `argmax_int` | 最適な整数位置 |
| `minimize_int` | `maximize_int` | 最適な `(x, f(x))` |
| `unimodal_search_int<true>` | `unimodal_search_int<false>` | 同上。`true` は省略可 |
| `argmin_range` | `argmax_range` | 最適な位置全体を表す半開区間の両端 |
| `argmin_real` | `argmax_real` | 実数の近似位置 |
| `minimize_real` | `maximize_real` | 近似位置とその評価値 |

- 整数の位置・値を求める関数は `tie = SearchTie::Left, comp = std::less<>{}` を続けて指定できます。`SearchTie::Right` で最適区間の右端を選びます。区間を求める 2 関数は `comp` のみを追加できます。
- 実数は `itr = 100, abs_eps = 0, rel_eps = 0, tie = SearchTie::Left, comp = std::less<>{}` の順です。誤差と同値の扱いは [共通仕様](detail/unimodal.hpp.html) に従います。

## 条件と計算量

整数の最小化では最適区間まで狭義減少、以降は狭義増加とします。左端なら $f(m)\le f(m+1)$、右端なら $f(m)<f(m+1)$ が初めて成立する境界を二分探索します。最大化では大小を逆にします。最適区間外に平坦部のある列、例えば `[5, 5, 2, 3]` には適用できません。

整数の候補数を $N$ とすると評価は $O(1+\log N)$ 回です。評価が重い場合は [フィボナッチ探索](fibonacci_search.hpp.html) も使えます。実数では [黄金分割探索](golden_section_search.hpp.html) を使い、評価は最大 $\mathrm{itr}+4$ 回です。どちらも追加空間は $O(1)$ です。
