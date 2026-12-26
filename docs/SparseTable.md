---
title: SparseTable
documentation_of: //DataStructure/SparseTable.hpp
---

## 概要

更新のない配列に対して、任意の区間 $[l,r)$ の積を **$O(1)$** で返す表です。前処理は $O(N\log N)$ の時間と領域を使います。区間最小値（RMQ）、区間最大値、区間 gcd、区間 AND / OR などに向きます。

演算 `op` は**結合的かつ冪等**（任意の `x` で `op(x, x) == x`）でなければなりません。表は区間を 2 つの冪乗幅の区間で覆い、重なった部分を二重に数えて答えにするので、冪等性が必要です。単位元と可換性は要りません。

| 状況 | 使うもの |
| --- | --- |
| 静的な配列、最小・最大・gcd・AND・OR | `SparseTable` |
| 更新がある、または和・XOR・積など冪等でない演算 | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |
| 和と一点更新だけ | [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) |

C++17 以降で使えます。

## 使用例

```cpp
#include <algorithm>
#include <numeric>
#include <utility>
#include <vector>
#include "DataStructure/SparseTable.hpp"

int max_op(int a, int b) { return std::max(a, b); }
int gcd_op(int a, int b) { return std::gcd(a, b); }

int main() {
    std::vector<int> a = {5, 2, 8, 2, 7, 1};

    SparseTable<int> mn(a);                  // 既定は区間最小
    int m1 = mn.prod(0, 3);                  // 2（[5, 2, 8]）
    int m2 = mn.prod(2, 6);                  // 1（[8, 2, 7, 1]）
    int g = mn.get(4);                       // 7
    int all = mn.all_prod();                 // 1

    SparseTable<int, max_op> mx(a);          // 区間最大
    int x1 = mx.prod(1, 4);                  // 8（[2, 8, 2]）

    std::vector<int> b = {12, 18, 30, 8};
    SparseTable<int, gcd_op> gc(b);          // 区間 gcd
    int d1 = gc.prod(0, 3);                  // 6
    int d2 = gc.prod(2, 4);                  // 2

    // 最小値の位置も欲しいときは (値, 添字) の組にして最小を取る
    std::vector<std::pair<int, int>> p;
    for (int i = 0; i < (int)a.size(); ++i) p.emplace_back(a[i], i);
    SparseTable<std::pair<int, int>> arg(p);
    int pos = arg.prod(0, 4).second;         // 1（[5, 2, 8, 2] の最小 2 のうち添字が小さい方）

    (void)m1; (void)m2; (void)g; (void)all; (void)x1; (void)d1; (void)d2; (void)pos;
}
```

大きな配列を渡すときは `SparseTable<int> st(std::move(a));` とすると、最下段の表に移動して元の配列のコピーを避けられます。

## 操作早見表

区間は半開 $[l,r)$、添字は $0$ 始まりです。$N$ は長さです。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `SparseTable()` | 長さ $0$ の空の表を作ります。 | $O(1)$ |
| `SparseTable(a)` / `build(a)` | `std::vector<S>` から表を（再）構築します。 | $O(N\log N)$ |
| `size()` / `empty()` | 長さ、長さが $0$ かを返します。 | $O(1)$ |
| `get(i)` | `a[i]` を返します。 | $O(1)$ |
| `prod(l, r)` | 区間 $[l,r)$ の積を返します。`op` を $1$ 回だけ呼びます。 | $O(1)$ |
| `all_prod()` | `prod(0, N)` を返します。 | $O(1)$ |

## 仕様と注意

```cpp
template<class S, auto op = sparse_table_detail::minimum<S>>
class SparseTable;
```

- `op` は非型テンプレート引数で、`S op(S, S)` の形の関数（`S op(const S&, const S&)` でも可）を渡します。C++17 では、ラムダではなく名前のある関数を使ってください。既定の `op` は `std::min` で、`S` には `operator<` が必要です。
- **冪等性**: `op(x, x) == x` が必要です。最小、最大、gcd、lcm、AND、OR、「左を選ぶ」`op(a, b) = a` などは使えます。ただし gcd / lcm は値が非負で、lcm は途中の値が `S` に収まる場合に限ります。和、XOR、積、個数は使えません。結合律は区間の分割に使います。
- **単位元がない**ので、空区間の積は定義できません。`prod(l, r)` は $l<r$ が必要です（`assert`）。`N = 0` の表に `all_prod()` を呼ぶことも `prod(0, 0)` と同じで不正です。失敗を返す値はありません。範囲の判定は呼び出し側で行います。
- **非可換でもよい**: 積は `op(左側の幅 2^k の区間, 右側の幅 2^k の区間)` の順に呼ぶので、`op` の第 1 引数が列の左側です。結合的で冪等なら、重なりがあっても区間の左から右の順の積になります。
- **範囲**: `get(i)` は $0\le i<N$、`prod(l, r)` は $0\le l<r\le N$ です。範囲外は `assert` で検出します。長さは `int` の範囲に収まる必要があります。
- **領域**: 幅 $2^k$ の区間の積を $k=0,1,\dots,\lfloor\log_2 N\rfloor$ の各段に持ち、全体で約 $N\log_2 N$ 要素です。$N=5\times10^5$ の `int` で約 $36$ MB です。構築での `op` の呼び出しも約 $N\log_2 N$ 回です。
- **コピー**: `bool` 以外の算術型（`int`、`long long`、`double` など）の `S` では、構築後の各段は変更されず、コピーした表どうしで共有されます。コピー後に片方へ `build` しても、新しい段を作るのでもう片方には影響しません。それ以外の型（`bool` やユーザー定義型）はコピー時に各段を複製します。
- **更新はできません**。値を変えるときは `build` で作り直します（$O(N\log N)$）。

## Verify

- Library Checker Static RMQ: 既定の `op`（最小）で `prod` を呼びます（`tests/verify/array_tools/staticrmq.test.cpp`）。
- 回帰テスト: `tests/array_tools.cpp`（最小、gcd、「左を選ぶ」非可換な `op` の各区間を素朴な計算と比較。長さ $0$、$1$、$2$ の冪の前後、コピー後の `build`、`bool` やユーザー定義型の確認を含む）。
