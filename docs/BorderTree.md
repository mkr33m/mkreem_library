---
title: BorderTree
documentation_of: //String/BorderTree.hpp
---

## 概要

文字列 $s$（長さ $n$）の各接頭辞を頂点にした木（失敗木）を作り、border の問い合わせに答えます。頂点 $i$（$0\le i\le n$）は長さ $i$ の接頭辞で、親は長さ $i$ の接頭辞の最長の真の border です。根は空の接頭辞の $0$ です。頂点 $i$ の長さ $1$ 以上の真の border は、根と $i$ 自身を除く祖先になります。

前処理は $O(n)$ で、次の問い合わせに $O(\log n)$ 以下で答えます。

- 長い順に $k$ 番目の border（`kth_border`）
- $x$ 以下で最長、$x$ 以上で最短の border（`max_border_leq`、`min_border_geq`）
- 2 つの接頭辞の共通の border（`common_border`、`common_border_count`）と、木の LCA（`lca`）
- border かどうかの判定（`is_border`）と、部分木の区間（`subtree_range`）

| 状況 | 使うもの |
| --- | --- |
| 全接頭辞の最長の border だけ欲しい | [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `MP(s)` |
| ある接頭辞の border を 1 回だけ全部列挙する | `KMP::borders(i)` |
| 全接頭辞 $i$ で、重ならない（$2k\le i$）最長の border | `KMP::non_overlapping_border_lengths()`（線形で、木は不要） |
| 同じ文字列に対して、$k$ 番目、大きさの条件つきの最大・最小、共通の border を何度も聞く | `BorderTree` |

`#include "String/BorderTree.hpp"` で使えます。コンストラクタは `MP` と同じ列（文字列、整数列、組み込み配列）を受け取ります。

## 使用例

### 基本操作

```cpp
#include <iostream>
#include "String/BorderTree.hpp"

int main() {
    BorderTree bt("ababa");              // 頂点 0..5。頂点 i は長さ i の接頭辞
    std::cout << bt.size() << ' ' << bt.parent(5) << ' ' << bt.border_count(5) << '\n';
    std::cout << bt.kth_border(5, 0) << ' ' << bt.kth_border(5, 1) << ' ' << bt.kth_border(5, 2) << '\n';
    std::cout << bt.max_border_leq(5, 2) << ' ' << bt.min_border_geq(5, 2) << '\n';
    std::cout << bt.is_border(5, 3) << ' ' << bt.is_border(5, 2) << '\n';
    std::cout << bt.lca(3, 5) << ' ' << bt.common_border(3, 5) << ' ' << bt.common_border_count(3, 5) << '\n';

    const auto [l, r] = bt.subtree_range(3);
    const int p = bt.subtree_range(5).first;
    std::cout << (l <= p && p < r) << '\n';   // 頂点 5 は頂点 3 の部分木に入るか
}
```

`ababa` の長さ $5$ の接頭辞の border は、長さ $3$（`aba`）と長さ $1$（`a`）です。結果です。

```text
6 3 2
3 1 0
1 3
1 0
3 1 1
1
```

### ABC141 E: 重ならずに 2 回現れる最長の部分文字列

各開始位置 $l$ の接尾辞に対して木を作ります。接尾辞の長さ `len` の接頭辞について、`len / 2` 以下で最長の border が、重ならない同じ部分文字列の長さです。

```cpp
#include <algorithm>
#include <iostream>
#include <string>
#include <string_view>
#include "String/BorderTree.hpp"

int main() {
    int n, ans = 0;
    std::string s;
    std::cin >> n >> s;
    for (int l = 0; n - l >= 2 * (ans + 1); ++l) {
        BorderTree bt(std::string_view(s).substr(l));
        for (int len = n - l; len >= 2 * (ans + 1); --len)
            ans = std::max(ans, bt.max_border_leq(len, len / 2));
    }
    std::cout << ans << '\n';
}
```

入力が次のとき、

```text
5
ababa
```

結果は次のとおりです（`ab` が位置 $0$ と $2$ に重ならず現れます）。

```text
2
```

全体は $O(N^2\log N)$ です。同じ答えは、各接尾辞の `KMP::non_overlapping_border_lengths()` の最大値でも求まり、その場合は $O(N^2)$ です。

## API

頂点番号 $i$、$j$ は $0\le i,j\le n$ です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `BorderTree(s)` | `s` から作る | $O(n)$ |
| `size()` | 頂点数 $n+1$（文字列の長さではない） | $O(1)$ |
| `parent(i)` | 長さ $i$ の接頭辞の最長の真の border の長さ。なければ根の $0$。`parent(0) = -1` | $O(1)$ |
| `depth(i)` | 根からの深さ。`depth(0) = 0` | $O(1)$ |
| `border_count(i)` | 長さ $1$ 以上の真の border の個数。$i=0$ は $0$、それ以外は `depth(i) - 1` | $O(1)$ |
| `is_border(i, k)` | $k$ が長さ $i$ の接頭辞の長さ $1$ 以上の真の border か（$0<k<i$ で、$k$ が祖先） | $O(1)$ |
| `kth_border(i, k)` | 長い順に $k$ 番目（$0$ 始まり）の border の長さ。$k<0$ か $k\ge$ `border_count(i)` なら $0$ | $O(\log n)$ |
| `max_border_leq(i, x)` | $x$ 以下で最長の border の長さ。なければ $0$ | $O(\log n)$ |
| `min_border_geq(i, x)` | $x$ 以上で最短の border の長さ。なければ $0$ | $O(\log n)$ |
| `lca(i, j)` | 失敗木での LCA。$i$、$j$ 自身も候補 | $O(\log n)$ |
| `common_border(i, j)` | 両方の接頭辞に共通する、長さ $1$ 以上の真の border のうち最長のもの。なければ $0$ | $O(\log n)$ |
| `common_border_count(i, j)` | 共通する長さ $1$ 以上の真の border の個数 | $O(\log n)$ |
| `subtree_range(i)` | 頂点 $i$ の部分木が占める半開区間 $[l,r)$（`std::pair<int, int>`） | $O(1)$ |
| `failure_tree()` | 隣接リスト `std::vector<std::vector<int>>`。`tree[v]` は親が $v$ の頂点を昇順に並べたもの | $O(n)$ |

`max_border_leq` と `min_border_geq` の $x$、`kth_border` の $k$、`is_border` の $k$ には、どんな整数を渡してもかまいません。該当するものがなければ $0$（`is_border` は偽）を返します。

## lca と common_border の違い

| | `lca(i, j)` | `common_border(i, j)` |
| --- | --- | --- |
| 木での意味 | $i$ と $j$ の LCA。$i$ や $j$ 自身も候補 | $i$ と $j$ の親どうしの LCA |
| 文字列での意味 | 長さ $k$ の接頭辞が、長さ $i$ と $j$ の接頭辞の両方の接尾辞（自身を含む）になる最大の $k$ | 上の $k$ のうち、$0<k<i$ かつ $0<k<j$ を満たす最大のもの |
| なければ | $0$ | $0$ |

`ababa` で、長さ $3$（`aba`）と長さ $5$（`ababa`）を比べます。長さ $3$ の接頭辞は長さ $5$ の接頭辞の border なので `lca(3, 5)` は $3$ ですが、$3$ は長さ $3$ の接頭辞自身なので、`common_border(3, 5)` は $1$（`a`）です。$i,j\ge1$ のとき、`common_border(i, j)` は `lca(parent(i), parent(j))` で、$i$ か $j$ が $0$ なら $0$ です。`common_border_count(i, j)` は `depth(common_border(i, j))` で、共通の border の個数です。

## 前提と注意点

- 頂点番号の範囲外は `assert` だけで検査し、`NDEBUG` では未定義動作です。
- 「なし」は $0$ で表します。返す border は長さ $1$ 以上なので、根の $0$ と混同しません。
- `subtree_range(i)` の $[l,r)$ は、頂点番号ではなく、重い子を先にした DFS の並びでの位置です。`r - l` は部分木の頂点数です。頂点 $j$ が $i$ の部分木に入るのは、`subtree_range(j).first` が $[l,r)$ に入るときで、$i$ が $j$ の border であるか、$i=j$ か、$i=0$ のときに当たります。$i\ge1$ のとき `r - l` は、長さ $i$ の接頭辞が $s$ に現れる回数で、`KMP::prefix_counts()[i]` と同じ値です。
- `failure_tree()` は呼ぶたびに隣接リストを作ります。根は誰の子でもありません。
- 空の文字列では `size() == 1`（根だけ）で、`parent(0) = -1`、`border_count(0) = 0` です。問い合わせはすべて $0$ か偽を返し、`failure_tree()` は子のない根 1 つです。
- 文字列そのものは保持しません。

## 計算量

構築は時間・空間とも $O(n)$（長さ $n+1$ の `int` の配列が 6 本）です。`parent`、`depth`、`border_count`、`is_border`、`subtree_range` は $O(1)$、`kth_border`、`max_border_leq`、`min_border_geq`、`lca`、`common_border`、`common_border_count` は $O(\log n)$、`failure_tree` は $O(n)$ です。

## アルゴリズム

失敗木では親の番号が子より小さいので、番号の降順に見て部分木の大きさと最大の子（重い子）を決め、昇順に見て位置を割り当てます。重い子は親の直後に、軽い子は親の区間の右端から順に置きます。再帰も隣接リストも使わない反復の重軽分解なので、深さ $n$ の鎖（`x` が $n$ 個並ぶ列など）でもスタックを使い切りません。

同じ重い鎖の頂点番号は昇順に並びます。`max_border_leq` と `min_border_geq` は、鎖の先頭が条件に合わない間は鎖ごと飛ばし、該当する鎖の中で二分探索します。`kth_border` は、深さから目的の祖先を含む鎖を探し、鎖の中の位置から直接求めます。

## Verify

- [`tests/verify/mp/abc141_e.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/abc141_e.test.cpp.html): [AtCoder ABC141 E](https://atcoder.jp/contests/abc141/tasks/abc141_e)。上の使用例と同じ方法で、`max_border_leq` を使います。

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。回帰テスト `tests/mp_tree.cpp` は、全問い合わせを定義どおりの愚直な計算と比較します。入力は、長さ $9$ までの二値列の全列挙、乱択の三値列、整数列、`x` が $5\times10^5$ 個並ぶ鎖です。
