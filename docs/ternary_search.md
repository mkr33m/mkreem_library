---
title: ternary_search
documentation_of: //Algorithm/ternary_search.hpp
---

## 概要

単峰関数を最小化し、`std::pair` で位置と評価値を返します。最大化は `<false>` です。従来の `ternary_search` は整数・実数ともに閉区間、整数専用の `ternary_search_int` は半開区間を探索します。

## 使用例

```cpp
#include "Algorithm/ternary_search.hpp"
#include <cassert>
#include <cmath>

int main() {
    auto f = [](int x) { return (x - 1) * (x - 1); };
    auto [x, y] = ternary_search(0, 2, f);
    assert(x == 1 && y == 0);
    assert(ternary_search_int(0, 1, f).first == 0);  // 右端 1 は含まない
    auto [t, z] = ternary_search<false>(0., 5., [](double s) {
        return -(s - 2.) * (s - 2.);
    }, 120, 1e-10);
    assert(std::abs(t - 2.) < 1e-9 && std::abs(z) < 1e-18);
}
```

## 操作早見表

| 呼び出し | 区間 | 返り値 |
| --- | --- | --- |
| `ternary_search_int(l, r, f, tie, comp)` | 整数 $[l,r)$ | 最適な `(x, f(x))` |
| `ternary_search(l, r, f, tie, comp)` | 整数 $[l,r]$ | 最適な `(x, f(x))` |
| `ternary_search(l, r, f, itr, abs_eps, rel_eps, tie, comp)` | 実数 $[l,r]$ | 近似点とその評価値 |

端点は変更しません。`tie = SearchTie::Left` は左優先、`SearchTie::Right` は右優先です。`comp` の既定値は `std::less<>{}` で、評価値の小さい順を定めます。実数の既定値は `itr = 100`、`abs_eps = 0`、`rel_eps = 0` です。

## 条件と計算量

- 最小化では最適区間まで狭義減少、その後は狭義増加とします。最大化では逆です。端点が最適でも、区間全体が最適でも構いません。最適区間外にも平坦部があると、等値時に正しい側を決められません。
- 整数では型の全幅を扱えます。候補数 $N$ が 6 以下になったら全候補を調べるため、幅が狭くても停止し、同値の端も正しく選びます。評価回数は $O(1+\log N)$ です。
- 実数は有限な端点上の連続関数が対象です。各反復で 2 点を評価し、最後に両端と中点を比較します。評価は最大 $2\,\mathrm{itr}+3$ 回です。区間幅が絶対誤差と相対誤差の大きい方以下になったとき、または異なる内点を取れなくなったときも終了します。[共通仕様](detail/unimodal.hpp.html) に停止条件と例外をまとめています。
- 半開区間の `ternary_search_int` は $l\ge r$ のとき `std::invalid_argument` です。閉区間の整数版 `ternary_search` は $l>r$ のときだけ `std::invalid_argument` で、$l=r$ は有効な単一点として、その点だけを評価します。実数の不正な引数と非有限の評価値も例外になります。
- 追加空間は $O(1)$ です。評価が重い場合は、整数なら [フィボナッチ探索](fibonacci_search.hpp.html)、実数なら [黄金分割探索](golden_section_search.hpp.html) を使うと評価結果を再利用できます。
