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

構築は時間・空間とも $O(n)$（長さ $n+1$ の `int` の配列が 6 本）です。`parent`、`depth`、`border_count`、`is_border`、`subtree_range` は $O(1)$、`failure_tree` は $O(n)$ です。`max_border_leq` と `min_border_geq` は最小周期を使った祖先への移動で $O(\log n)$、`kth_border`、`lca`、`common_border`、`common_border_count` は重軽分解で $O(\log n)$ です。

## アルゴリズム

失敗木では親の番号が子より小さいので、番号の降順に見て部分木の大きさと最大の子（重い子）を決め、昇順に見て位置を割り当てます。重い子は親の直後に、軽い子は親の区間の右端から順に置きます。再帰も隣接リストも使わない反復の重軽分解なので、深さ $n$ の鎖（`x` が $n$ 個並ぶ列など）でもスタックを使い切りません。

重軽分解を使うのは `kth_border`、`lca`、`common_border`、`common_border_count` です。同じ重い鎖の頂点番号は昇順に並びます。`kth_border` は、深さから目的の祖先を含む鎖を探し、鎖の中の位置から直接求めます。`lca` は鎖の先頭を親へたどって、2 頂点を同じ鎖に載せます。軽い辺をたどる回数が $O(\log n)$ です。`is_border` と `subtree_range` は DFS の区間だけを使います。

### max_border_leq と min_border_geq

この 2 つは重軽分解を使わず、各頂点の最小周期を使って祖先へ移動します。どちらも、長さ $x$ 以上で最短の祖先（自身を含む）を求める操作に帰着します。`min_border_geq(i, x)` は `parent(i)` から $\max(x,1)$ 以上で最短の祖先を求めます。`max_border_leq(i, x)` は、`parent(i)` が $x$ 以下ならそれが答えです。そうでなければ、`parent(i)` から $x+1$ 以上で最短の祖先を求め、その親を返します。

頂点 $v$ の最小周期を $p=v-\mathrm{parent}(v)$ とします。長さ $b\ge p$ の border があれば、$v$ は周期 $p$ と周期 $q=v-b$ をもち、$p+q=p+v-b\le v$ です。Fine and Wilf の定理から $\gcd(p,q)$ も周期になり、$p$ の最小性から $p\mid q$ です。逆に、$v-kp>0$ なら長さ $v-kp$ の接頭辞は border です。したがって、長さ $p$ 以上の border の長さは $v$ と $p$ を法として合同なものだけで、$v-p,\ v-2p,\ \dots$ と等差に並びます。長さ $p$ 未満には、この並びに乗らない border があってもかまいません。

`abaababaaba`（$v=11$）の border は長さ $6,3,1$ で、最小周期は $p=5$ です。長さ $5$ 以上の border は $6\equiv11\pmod 5$ だけで、長さ $3$ は並びに乗りません。

長さ $x$ 以上で最短の祖先を求めるときは、$v$ から次のように進みます。$\mathrm{parent}(v)<x$ なら $v$ が答えです。

- $x\ge p$: 答えは長さ $p$ 以上の並びにあり、$x+(v-x)\bmod p$ です。ここで終わります。
- $x<p$ で $\mathrm{parent}(v)<p$: 長さ $p$ 以上の祖先は $v$ 自身だけなので、$v$ を `parent(v)` に置き換えます。
- $x<p$ で $\mathrm{parent}(v)\ge p$: 長さ $p$ 以上で最短の祖先は $p+(v\bmod p)$ です。答えはこれ以下の祖先なので、$v$ をこれに置き換えます。

探索を続けるとき、長さは必ず $2/3$ 以下になります。

- $\mathrm{parent}(v)<p$ のとき、$v<2p$ なので、$v=\mathrm{parent}(v)+p>2\,\mathrm{parent}(v)$ です。新しい長さは $v/2$ 未満です。
- $\mathrm{parent}(v)\ge p$ のとき、$v=kp+r$（$k\ge2$、$0\le r<p$）と書けます。$2v-3(p+r)=(2k-3)p-r\ge p-r>0$ なので、新しい長さ $p+r$ は $2v/3$ 未満です。

よって繰り返しは $O(\log n)$ 回で、1 回は剰余 1 回の $O(1)$ です。

`abaababaaba` の `min_border_geq(11, 2)` は、`parent(11) = 6` から始めます。$v=6$ の最小周期は $p=3$ で、$x=2<p$ かつ $\mathrm{parent}(6)=3\ge p$ なので、$3+(6\bmod 3)=3$ に移ります。`parent(3) = 1` は $x$ 未満なので、答えは $3$ です。

## Verify

- [`tests/verify/mp/abc141_e.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/abc141_e.test.cpp.html): [AtCoder ABC141 E](https://atcoder.jp/contests/abc141/tasks/abc141_e)。上の使用例と同じ方法で、`max_border_leq` を使います。

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。回帰テスト `tests/mp_tree.cpp` は、全問い合わせを定義どおりの愚直な計算と比較します。入力は、長さ $9$ までの二値列の全列挙、乱択の三値列、整数列、`x` が $5\times10^5$ 個並ぶ鎖です。

`tests/perf_BorderTree.cpp` は、`max_border_leq` と `min_border_geq` を接頭辞と接尾辞の直接比較と照合します。各 $i$ について $x=-1,\dots,i+1$ と `INT_MIN`、`INT_MAX` を試します。入力は空文字列、`x` が $257$ 個並ぶ列、`abaababaaba`、周期列（半分は 1 文字を書き換えたもの）です。`--bench` を付けると、構築を除いた問い合わせの時間を計測します。
