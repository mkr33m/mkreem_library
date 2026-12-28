---
title: Assignment
documentation_of: //Graph/Assignment.hpp
---

## 概要

費用行列 $a$（$n$ 行 $m$ 列、$n \le m$）が与えられたとき、各行 $i$ に相異なる列 $p_i$ を割り当てて、総費用 $\sum_i a_{i,p_i}$ を最小にします（割当問題）。`min_cost_assignment(a)` は、最小の総費用と、各行に割り当てた列の番号 $p$ を `std::pair<long long, std::vector<int>>` で返します。

- 行と列が同数の $n \times n$ に限らず、列が余ってもかまいません。余った列は使われません。
- 費用は負でもかまいません。
- 辺が一部しかない疎なグラフ、列を複数回使える、行を割り当てなくてよいなど、容量や選択の自由度がある問題は [MinCostFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostFlow.hpp.html) を使います。

## 使用例

$2 \times 3$ の行列で、総費用と復元した列を確かめます。最小は、行 $0$ に列 $1$（費用 $-2$）、行 $1$ に列 $0$（費用 $-1$）を割り当てた $-3$ です。

```cpp
#include <cassert>
#include <stdexcept>
#include <vector>
#include "Graph/Assignment.hpp"

int main() {
    std::vector<std::vector<int>> a = {
        { 3, -2, 5 },
        { -1, 0, 4 },
    };
    auto [cost, cols] = min_cost_assignment(a);
    assert(cost == -3);
    assert((cols == std::vector<int>{ 1, 0 }));  // 行 i は列 cols[i] に割り当てる

    // 行数が列数より多いと std::invalid_argument
    std::vector<std::vector<int>> bad = { { 1 }, { 2 } };
    bool threw = false;
    try {
        (void)min_cost_assignment(bad);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}
```

## 関数

| 関数 | 返り値 | 内容 |
| --- | --- | --- |
| `min_cost_assignment(a)` | `std::pair<long long, std::vector<int>>` | （最小の総費用, 各行に割り当てた列）。`a` は `std::vector<std::vector<T>>` |

- `T` は 64 bit 以下の符号付き整数型です。それ以外は `static_assert` で弾かれます。
- 返す列は長さ $n$ で、`cols[i]` が行 $i$ の割当先です。値は相異なり、$0 \le \mathrm{cols}[i] < m$ です。
- 最大化したいときは、費用の符号を反転して呼び、返った費用の符号を戻します。符号反転は、各要素の型の最小値（`int` なら `INT_MIN`）で桁あふれするので、`T` より十分広い型（`int` なら `long long`）の行列に変換してから反転します。`long long` の行列は、これ以上広い型を渡せないため、最小値を含むなら反転できません。返った費用も、`long long` の最小値は符号を戻せないので、範囲を確かめてから戻します。
- `a` は変更されません。

## 仕様と注意

- **空**: `a` が空（$n = 0$）なら `(0, {})` を返します。
- **形状エラー**: 行数が列数より多い場合（列が 0 個の行だけの `{ {} }` も含む）と、行ごとに長さが違う場合は `std::invalid_argument` を投げます。
- **桁あふれ**: 総費用は 128 bit で求め、`long long` に収まらなければ `std::overflow_error` を投げます。
- **探索の内部精度**: `T` が 32 bit 以下なら、探索は常に 64 bit で行います。`T` が 64 bit のときは、全要素の絶対値が `LLONG_MAX / 8` 以下なら 64 bit、1 つでも超えれば 128 bit です。費用の絶対値の最大値を $A$ とすると、確定した距離の絶対値は $2A$ 以下ですが、緩和の途中に現れる中間値の絶対値は安全側に見積もって $8A$ 以下で、これが 64 bit に収まるかを判定します。$8A$ は確定距離そのものではなく、中間値の上界です。返す結果は精度によって変わりません。最適費用の合計は、どちらでも 128 bit で行います。絶対値が大きい `long long` の行列は、128 bit の演算の分だけ遅くなります。
- **最適解が複数あるとき**: どの最適解を返すかは決まっていません。割当そのものではなく、費用と、割当が条件を満たすかどうかで確かめます。
- `T` が 32 bit 以下でも、返す費用は `long long` です。

## 計算量

$n$ を行数、$m$ を列数とします。

- 最悪 $O(n^2 m)$ 時間です。高速化のための候補列の探索を使っても、最悪の計算量は変わりません。
- 補助空間は $O(n + m)$ です（入力と、返す長さ $n$ の列を除く）。
- $n = m$ で行列が Monge 行列または逆 Monge 行列なら、確認に $O(nm)$ かかり、そのまま解が決まります。確認で外れても、無駄になるのは $O(nm)$ だけです。
- $n = m$ の一般の行列では、各行の費用の小さい列だけを調べる探索を先に試します。これが使えない入力では、全列を調べる通常の探索に戻るので、$O(n^2 m)$ のままです。

## アルゴリズム

1. $n = m$ のときは、隣り合う 2 行の差 $a_{i,j} - a_{i-1,j}$ が $j$ について単調に減る（Monge）か増える（逆 Monge）かを調べます。Monge なら対角 $p_i = i$、逆 Monge なら逆対角 $p_i = n - 1 - i$ が最適です。両方に当てはまるときは対角を返します。
2. 一般の場合は、列にポテンシャル $\pi_j$ を持たせ、割当済みの行 $i$ について $a_{i,p_i} - \pi_{p_i}$ が、その行の $\min_j (a_{i,j} - \pi_j)$ になるように保ちます。最初に、各行の最安と次点の差だけ列のポテンシャルを下げる貪欲な割当を、回数に上限を付けて試します。この段階で決まった行は、次の段階の起点にはなりませんが、後の増加路で割当先が変わることがあります。
3. $n = m$ のときは、初期のポテンシャルに各列の最小値 $\mathrm{low}_j$ を使います。補正費用 $a_{i,j} - \pi_j$ は非負で、各行の費用の小さい列（候補列）は $a_{i,j} - \mathrm{low}_j$ が閾値以下の列として列挙できます。ポテンシャルは単調に非増加なので、補正費用は増える一方です。したがって、候補にない列の補正費用は、常に閾値を超えます。この下界を使って、全列を調べずに次の 2 か所を高速化します。
   - 貪欲な割当では、候補列の中の最安と次点を使います。次点が閾値以下で、候補外の列に負けないと確かめられた行だけを採用します。確かめられない行は、全列を調べて決めます。
   - 増加路では、候補外の列への緩和を省きます。省いた列の距離は、その時点の下界より必ず大きくなります。見つけた最短距離がこの下界以下なら、増加路の最短性が保証されるので採用します。保証できなければ、ポテンシャルも割当も変えずに全列の探索へ戻り、以後は全列で探索します。

   候補列が多すぎる行がある場合や、規模が小さい場合は、最初から候補列を使いません。閾値は速さにだけ影響し、返す費用には影響しません。
4. 残った行は、密グラフ用の最短増加路法で 1 行ずつ決めます。優先度付きキューを使わず、未確定の列を配列で走査します。このとき、始点からの距離が同じで最小の列をまとめて取り出します。その中に空き列があれば、そこで増加路が確定します。なければ、まとめた列に割り当てられた行から順に、残りの列の距離を更新します。候補列を使う探索では、列をブロックに分けてブロックごとの最小距離を持ち、最小の列を探す走査を短くします。1 本の増加路が $O(nm)$、全体で $O(n^2 m)$ です。

`T` が `int` で、実行環境が AVX2 に対応していれば（x86-64 の GCC / Clang）、候補列の列挙に AVX2 を使います。それ以外はスカラーで列挙し、結果は変わりません。

## 使い分け

| 状況 | 使うもの |
| --- | --- |
| 密な費用行列（$n \le m$）の割当 | `min_cost_assignment` |
| 一部の組にしか辺がない、疎である | [MinCostFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostFlow.hpp.html) |
| 同じ列を複数回使える、容量がある、流量ごとの費用が欲しい | `MinCostFlow` |
| 供給・需要・流量の下限がある | [MinCostBFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostBFlow.hpp.html) |

`MinCostFlow` の `flow` は、条件を満たす二部グラフの割当に当たるとき、内部で `min_cost_assignment` を自動で使うことがあります。条件を確認できなければ通常の経路で、`slope` は常に従来の経路です。`add_edge` が行優先で連続した、左右の頂点が連番の単位容量辺で、費用が `int` に収まるときは、辺を費用行列に圧縮して保持し、未送流の完全な割当にだけ、その行列を直接渡すことがあります。それ以外の使い方（`slope`、部分的な送流、追加の送流など）では、必要に応じて元の辺に戻して通常の経路で解きます。自動判定の条件、行列の作り方、圧縮が使える条件は、この関数の仕様ではなく `MinCostFlow` 側の仕様なので、詳細は [MinCostFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostFlow.hpp.html) を参照してください。右の方が小さい場合や多重辺がある場合などには、圧縮を使えるとは限りません。

## Verify

- [`tests/verify/min_cost_flow/dense_assignment.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/min_cost_flow/dense_assignment.test.cpp.html): [Library Checker Assignment problem](https://judge.yosupo.jp/problem/assignment)。$n \times n$ の `int` 行列を読み、`min_cost_assignment` の費用と、各行の列 $p$ を出力します。

回帰テスト `tests/assignment_regression.cpp` は、空と形状エラー、`signed char` / `short` / `long long` の行列、`long long` の端の値と桁あふれ、小さな行列での全探索、`MinCostFlow` の費用との比較、`slope` と `flow` の自動判定の照合（行優先の `int` 費用の経路を含む）、最小距離の列が複数ある場合、候補列の探索が使われる規模の前後の大きさや、候補列から外れた列へ割当を移す必要がある場合、64 bit と 128 bit の探索の切り替え境界（`LLONG_MAX / 8` とその次の値）、Monge / 逆 Monge の行列、大きな行列を確かめます。
