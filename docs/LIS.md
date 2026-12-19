---
title: LIS
documentation_of: //Algorithm/LIS.hpp
---

## 概要

数列の最長増加部分列（LIS）に関する問題をまとめたライブラリです。長さ、復元、各位置での長さ、所属判定、個数、重み付き、山型、最小分割、2 次元（点集合）を扱えます。必要なものを下の表から選んでください。

- 長さだけなら `lis_length`。追加空間は $O(L+1)$（$L$ は答え）で済みます。
- 1 つ復元するなら `lis_indices`（添字）または `lis_values`（値）。
- 末尾へ 1 要素ずつ追加しながら答えを見るなら [OnlineLIS](https://mkr33m.github.io/mkreem_library/Algorithm/OnlineLIS.hpp.html)、追加の取り消しも要るなら [RollbackLIS](https://mkr33m.github.io/mkreem_library/Algorithm/RollbackLIS.hpp.html) です。

添字はすべて 0-indexed です。

### 旧 `Algorithm/LIS.cpp` との関係

実装は `Algorithm/LIS.hpp` に移りました。`Algorithm/LIS.cpp` は `#include` の互換のために残してあり、中身は `LIS.hpp` を読み込むだけです。新しく書くコードでは `LIS.hpp` を使ってください。

従来の `LIS(a)` と `LIS<int, false>(a)` はそのまま使えます。

| 従来 | 現在の同等な呼び出し |
| --- | --- |
| `LIS(a)` | `lis_length(a)` |
| `LIS<T, false>(a)` | `lis_length<false>(a)` |

`LIS<T, strict>` は `std::vector<T>` 専用です。配列や反復子、比較関数を使いたい場合は `lis_length` を使います。

## 使用例

```cpp
#include <cassert>
#include <functional>
#include <vector>
#include "Algorithm/LIS.hpp"

int main() {
    std::vector<int> a{3, 1, 2, 2, 5};

    // 長さ。Strict = true が狭義、false が広義
    assert(lis_length(a) == 3);          // 1, 2, 5
    assert(lis_length<false>(a) == 4);   // 1, 2, 2, 5
    assert((LIS(a) == 3 && LIS<int, false>(a) == 4));  // 従来の書き方
    assert(lis_length(std::vector<int>{}) == 0);
    assert(lis_length<false>(std::vector<int>{4, 3, 3, 1}, std::greater<>()) == 4);

    // 各位置での長さ
    assert((lis_ending_lengths(a) == std::vector<int>{1, 1, 2, 2, 3}));
    assert((lis_starting_lengths(a) == std::vector<int>{2, 3, 2, 2, 1}));

    // 復元
    assert((lis_indices(a) == std::vector<int>{1, 3, 4}));
    assert((lis_values(a) == std::vector<int>{1, 2, 5}));
    assert((lis_lexicographic_indices(a) == std::vector<int>{1, 2, 4}));
    assert((lis_earliest_indices(a) == std::vector<int>{1, 2, 4}));

    // 所属。possible は「ある LIS に含まれる」、essential は「すべての LIS に含まれる」
    assert((lis_possible(a) == std::vector<bool>{false, true, true, true, true}));
    assert((lis_essential(a) == std::vector<bool>{false, true, false, false, true}));

    // 個数（添字が異なれば別の部分列）
    assert(lis_count(a) == 2);
    assert(lis_count(std::vector<int>{}) == 1);

    // 重み付き。空部分列も選べる
    auto w = weighted_lis(a, std::vector<int>{5, 1, 2, 3, 1});
    assert(w.weight == 6 && (w.indices == std::vector<int>{0, 4}));

    // 山型（増加してから減少）
    std::vector<int> b{1, 3, 5, 4, 2, 6};
    assert(bitonic_length(b) == 5);
    assert((bitonic_indices(b) == std::vector<int>{0, 1, 2, 3, 4}));

    // 増加列への最小分割
    auto groups = lis_partition(a);
    assert((groups == std::vector<std::vector<int>>{ {0, 4}, {1, 2}, {3} }));

    // 2 次元。入力順は問わず、元の添字を返す
    std::vector<std::pair<int, int>> p{ {3, 4}, {1, 1}, {2, 3}, {3, 1}, {2, 2} };
    assert(lis_2d_length(p) == 3);
    assert((lis_2d_length<false, true>(p) == 4));  // x は広義、y は狭義
    assert((lis_2d_indices<false, true>(p) == std::vector<int>{1, 4, 2, 0}));
}
```

## 関数の選び方

すべて `Strict`（既定は `true`）を先頭のテンプレート引数に取ります。`true` なら狭義増加、`false` なら広義増加です。比較関数の既定は `std::less<>` で、減少列にしたいときは `std::greater<>` を渡します。

| 求めたいもの | 関数 | 返り値 | 時間計算量 |
| --- | --- | --- | --- |
| 長さだけ | `lis_length` | `int` | $O(N \log (L+1))$ |
| 1 つ復元（添字） | `lis_indices` | `std::vector<int>` | $O(N \log (L+1))$ |
| 1 つ復元（値） | `lis_values` | `std::vector<値の型>` | $O(N \log (L+1))$ |
| 各位置を終点とする長さ | `lis_ending_lengths` | `std::vector<int>` | $O(N \log (L+1))$ |
| 各位置を始点とする長さ | `lis_starting_lengths` | `std::vector<int>` | $O(N \log (L+1))$ |
| 値が辞書順最小の LIS | `lis_lexicographic_values`, `lis_lexicographic_indices` | 値または添字の列 | $O(N \log (L+1))$ |
| 添字が辞書順最小の LIS | `lis_earliest_indices` | `std::vector<int>` | $O(N \log (L+1))$ |
| 所属（可能かつ必須） | `lis_membership` | `LisMembership`（`possible`, `essential`） | $O(N \log (L+1))$ |
| 所属（片方だけ） | `lis_possible`, `lis_essential` | `std::vector<bool>` | $O(N \log (L+1))$ |
| LIS の個数 | `lis_count` | `Count`（既定は `std::uint64_t`） | $O(N \log N)$ |
| 重み最大の増加部分列 | `weighted_lis` | `WeightedLISResult<Weight>`（`weight`, `indices`） | $O(N \log N)$ |
| 山型の長さ | `bitonic_length` | `int` | $O(N \log (N+1))$ |
| 山型の復元 | `bitonic_indices` | `std::vector<int>` | $O(N \log (N+1))$ |
| 増加列への最小分割 | `lis_partition` | `std::vector<std::vector<int>>` | $O(N \log N)$ |
| 2 次元の長さ | `lis_2d_length` | `int` | $O(N \log N)$ |
| 2 次元の復元 | `lis_2d_indices` | `std::vector<int>`（元の添字） | $O(N \log N)$ |

$N$ は要素数、$L$ は LIS の長さです。$L=0,1$ でも正しく表せるよう $\log(L+1)$ と書いています。$L \le N$ なので、すべて $O(N \log (N+1))$ でも抑えられます。山型だけは、通常の LIS の長さ $L$ が小さくても逆方向の列が長くなり得るため、時間は $O(N \log (N+1))$ です。空列では長さ・個数を除いて空の結果を返します（下の「空列と端点」を参照）。

### テンプレート引数の順と既定値

実際の宣言順です。`Compare` の既定は `std::less<>`、`Strict`・`StrictX`・`StrictY` の既定は `true` です。

| 関数 | テンプレート引数 | 関数引数 |
| --- | --- | --- |
| `lis_length`, `lis_ending_lengths`, `lis_starting_lengths`, `lis_indices`, `lis_values` | `Strict, It, Compare`（範囲版は `Strict, R, Compare`） | `(first, last, comp)` または `(a, comp)` |
| `lis_membership`, `lis_possible`, `lis_essential` | `Strict, R, Compare` | `(a, comp)` |
| `lis_lexicographic_indices`, `lis_lexicographic_values`, `lis_earliest_indices` | `Strict, R, Compare` | `(a, comp)` |
| `lis_count` | `Strict, Count, R, Compare` | `(a, comp)` |
| `weighted_lis` | `Strict, R, W, Compare` | `(a, weights, comp)` |
| `bitonic_length`, `bitonic_indices`, `lis_partition` | `Strict, R, Compare` | `(a, comp)` |
| `lis_2d_length`, `lis_2d_indices` | `StrictX, StrictY, R, CompareX, CompareY` | `(points, cx, cy)` |

`lis_count` は `Strict` の次が `Count` なので、`lis_count<true, Mod>(a)` のように書きます。`lis_2d_*` は `lis_2d_length<false, true>(p)` のように x と y の狭義・広義を別々に指定します。

## 入力の要件

### 先頭 5 関数: 反復子の対応

`lis_length`, `lis_ending_lengths`, `lis_starting_lengths`, `lis_indices`, `lis_values` は、配列版のほかに反復子の組 `(first, last)` を受け取ります。必要な反復子の種類は次のとおりです。

| 関数 | 必要な反復子 |
| --- | --- |
| `lis_length`, `lis_ending_lengths`, `lis_indices` | 入力反復子（1 回走査できればよい） |
| `lis_starting_lengths` | 双方向反復子（逆向きに走査する） |
| `lis_values` | 前進反復子（`static_assert` で検査） |

配列版は `std::begin` と `std::end` を使うので、`std::vector`, `std::array`, 生配列, `std::string`, `std::list` などが渡せます。`lis_indices` が返す添字は `first` を 0 とした位置です。

### それ以外の関数

上の 5 関数以外は `a[i]` と `std::size(a)` が使える配列（`std::vector`, `std::array`, 生配列など）が必要です。`lis_2d_*` は `points[i].first` と `points[i].second` を持つ要素（`std::pair` など）の配列、`weighted_lis` は `weights[i]` と `std::size(weights)` が使える重みの配列も必要です。要素数は `int` に収まる必要があります。

### Strict と比較関数

- `Strict = true`: 選んだ値 $x_1, x_2, \dots$ が `comp(x_i, x_{i+1})` を満たす列です。`std::less<>` なら狭義増加です。
- `Strict = false`: `!comp(x_{i+1}, x_i)` を満たす列です。`std::less<>` なら広義増加（同じ値を続けて選べる）です。

比較関数は狭義弱順序である必要があります（NaN は不可）。

## 各関数の仕様

### 長さと各位置での長さ

- `lis_length` は空列で $0$ を返します。追加空間は $O(L+1)$ です。
- `lis_ending_lengths(a)[i]` は、`a[i]` を最後に選ぶ増加部分列の最大の長さです。
- `lis_starting_lengths(a)[i]` は、`a[i]` を最初に選ぶ増加部分列の最大の長さです。
- 両方とも空列では空の `std::vector<int>` を返します。

### 復元

- `lis_indices` は、添字が昇順の LIS を 1 つ返します。空列では空です。
- `lis_values` は、その添字に対応する値を返します。この値の列は、LIS の中で値の辞書順が最小になるものです。
- `lis_lexicographic_values` は `lis_values` と比較関数の下で等価な列です。`lis_lexicographic_indices` は、その値の列になる添字のうち、添字の列も辞書順で最小のものを返します。同じ値が複数あるときにどれを選ぶかだけが違います。
- 比較関数が、異なるレコードを等価とみなす場合（たとえば pair の first だけで比較する場合）、等価な列でも選ばれる要素そのものは異なることがあります。
- `lis_earliest_indices` は、値ではなく添字の列を辞書順で最小にします。

値の辞書順は `comp` に従います。値の辞書順と添字の辞書順は別の基準なので、LIS が複数あると結果が異なることがあります。

### 所属

`lis_membership(a)` は `possible` と `essential` を返します。

- `possible[i]`: `a[i]` を含む LIS が存在する。
- `essential[i]`: すべての LIS が `a[i]` を含む。

内部では、先に `lis_ending_lengths` を求めます。同じ長さの位置は、左から見ると値が非増加です。そのため右から走査すると、「長さ $k+1$ の側で接続できる最大の値」は、その段で最後に見た（最も左の）位置の値だけで決まります。このため、順方向の DP（`lis_ending_lengths`）の後は、各位置の判定が $O(1)$、全体で $O(N)$ になります。`essential` は、同じ段の `possible` がちょうど 1 個の位置だけを選びます。

### 個数

`lis_count` は LIS の個数を数えます。

- 添字の集合が異なれば別の部分列として数えます。値が同じでも位置が違えば別です。たとえば `{3, 1, 2, 2, 5}` の狭義 LIS は、添字が (1,2,4) と (1,3,4) の 2 個です。
- 空列では、空部分列が 1 個あるので $1$ を返します。
- `Count` は既定で `std::uint64_t` です。`Count(0)`, `Count(1)`, `+=` が使えれば、modint のような型も指定できます。
- `Count` が組み込みの整数型のとき、最終的な結果が桁あふれする場合に限って `std::overflow_error` を投げます。途中の値が大きくても、最終結果に影響しなければ例外にはなりません。
- modint などは桁あふれを検査せず、そのまま `+=` で足します。

### 重み付き

`weighted_lis(a, weights)` は、増加部分列のうち重みの和が最大のものを返します。

- 空部分列も選べます。正の重みがなければ、`weight` は $0$、`indices` は空です。
- 返り値の `Weight` は、`weights` の要素が `long long` より小さい整数型なら `long long`、それ以外なら要素の型です。
- `a` と `weights` の長さが違うと `std::invalid_argument` を投げます。
- `Weight` が組み込みの整数型のとき、和が桁あふれするなら `std::overflow_error` を投げます。

### 山型

`bitonic_length`, `bitonic_indices` は、増加してから減少する部分列を求めます。`Strict = true` なら狭義増加の後に狭義減少、`false` なら広義増加の後に広義減少です。片側が頂点だけでもよいので、単調増加だけ、単調減少だけの列も山型として数えます。空列では $0$ と空です。

### 最小分割

`lis_partition` は、列全体を増加部分列にちょうど分割し、その個数が最小になる分割を返します。各部分列の添字は昇順で、すべての添字がちょうど 1 つの部分列に入ります。個数は、`Strict = true` なら最長の非増加部分列の長さ、`false` なら最長の狭義減少部分列の長さに一致します。空列では空です。

### 2 次元

`lis_2d_length`, `lis_2d_indices` は、点の集合から、x と y がともに増加する最長の列（鎖）を求めます。

- 点の入力順は関係ありません。返す添字は入力の元の添字で、鎖の順（x の小さい側から）に並びます。
- x と y の狭義・広義を `StrictX`, `StrictY` で別々に指定します。比較関数も `cx`, `cy` で別々です。
- 同じ座標の点が複数あっても扱えます。`StrictX = false, StrictY = false` なら同一点を何個でも選べ、どちらかが狭義なら、同一点は 2 個以上選びません。
- 空列では $0$ と空です。

x でソートし、同じ x の中で y を並べてから y に対して LIS を取っています。`StrictX = true` では同じ x の点が連続して選ばれないように、y を逆順に並べます。

## 空列と端点

- `lis_length`, `lis_ending_lengths`, `lis_starting_lengths`, `lis_indices`, `lis_values` は、空列で $0$ または空を返します。
- `lis_count` だけは空列で $1$ を返します。
- 要素が 1 個なら、長さは $1$ です。

## 整数型の高速化

要素が 64 bit 以下の組み込み整数型（`bool` は除く）で、比較関数が `std::less<>` か `std::greater<>`（または `std::less<T>`, `std::greater<T>`）のときは、内部で高速な探索に切り替わります。結果は同じです。`#include` の前に `MKREEM_LIS_PORTABLE` を定義すると、この高速化を無効にして標準の二分探索だけを使います。

## 計算量のまとめ

- 長さだけの `lis_length` は、時間 $O(N \log (L+1))$、追加空間 $O(L+1)$ です。
- 他の関数は、結果や途中の配列のために $O(N)$ の空間を使います。
- 内部では「長さ $k$ の増加部分列の末尾の最小値」を保持し、各要素を二分探索で置き換えます。狭義は `lower_bound`、広義は `upper_bound` に相当します。
