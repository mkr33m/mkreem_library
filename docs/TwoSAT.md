---
title: TwoSAT
documentation_of: //Graph/TwoSAT.hpp
---

## 概要

真偽値の変数 $x_0,\dots,x_{n-1}$ について、「$x_i = f$ または $x_j = g$」の形の条件（節）をすべて満たせるか（2-SAT）を判定し、満たす割当を 1 つ求めます。「旗 $i$ は 2 つの候補位置のどちらかに立てる。近すぎる 2 つの位置は同時に選べない」のように、2 択の選び方に条件が付く問題で使います。

- クラスはグローバルな `TwoSAT` です。変数は $0$ 始まりで、`(i, f)` は「$x_i = f$」を表します。`f = true` なら $x_i$、`false` なら $\lnot x_i$ です。C++17 以降で使えます。
- ACL の `atcoder::two_sat` と同じ `add_clause` / `satisfiable` / `answer` があり、そのまま置き換えられます。このほかに、条件の形に合わせた `add_implication`、`forbid`、`set_value`、`add_equal`、`add_xor`、`add_at_most_one` があります。
- 強連結成分分解は使いません。含意グラフを直接探索して、内部の変数数と節数に対して最悪線形時間で解きます。

## 使用例

### 旗の配置

3 本の旗を立てます。旗 $i$ は `pos[i][0]` か `pos[i][1]` のどちらかに立て、どの 2 本も距離 $3$ 以上あけます。変数 $i$ が `false` なら `pos[i][0]`、`true` なら `pos[i][1]` を選ぶことにすると、距離が $3$ 未満の 2 つの位置は同時に選べないので `forbid` になります（AtCoder Library Practice Contest H と同じ作りです）。

```cpp
#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>
#include "Graph/TwoSAT.hpp"

int main() {
    const int D = 3;
    const std::vector<std::array<int, 2>> pos = { {0, 10}, {1, 5}, {3, 8} };
    const int n = int(pos.size());

    TwoSAT ts(n);
    ts.reserve(2 * n * (n - 1));  // 節の数の上限。省略しても結果は同じ
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            for (int f = 0; f < 2; ++f) {
                for (int g = 0; g < 2; ++g) {
                    // 旗 i を pos[i][f]、旗 j を pos[j][g] に立てると近すぎる
                    if (std::abs(pos[i][f] - pos[j][g]) < D) ts.forbid(i, f, j, g);
                }
            }
        }
    }

    if (!ts.satisfiable()) {
        std::cout << "No\n";
        return 0;
    }
    std::vector<bool> ans = ts.answer();  // 長さ n。ans[i] が選んだ側
    for (int i = 0; i < n; ++i) std::cout << pos[i][ans[i]] << '\n';
}
```

出力は次の 3 行です。

```
0
5
8
```

旗 2 の位置 $3$ は、旗 1 の候補 $1$、$5$ のどちらとも距離 $2$ で近すぎるので使えず、旗 2 は $8$ になります。すると旗 0 は $10$（距離 $2$）を選べず $0$ になり、旗 0 が $0$ なら旗 1 は $1$（距離 $1$）を選べず $5$ になります。この例は解が 1 通りなので、`answer()` は必ず `{false, true, true}` です。解が複数あるときは、どの割当が返るかは実装に依存します。

### 条件を組み合わせる

```cpp
#include <cassert>
#include <vector>
#include "Graph/TwoSAT.hpp"

int main() {
    TwoSAT ts(4);
    ts.set_value(0, true);                  // x0 = true
    ts.add_implication(0, true, 1, true);   // x0 = true ならば x1 = true
    ts.add_equal(1, 2);                     // x1 = x2
    ts.add_xor(2, 3);                       // x2 != x3
    assert(ts.satisfiable());
    assert((ts.answer() == std::vector<bool>{true, true, true, false}));
    assert(!ts.value(3));                   // value は satisfiable() が true のあとだけ

    ts.forbid(0, true, 3, false);           // x0 = true かつ x3 = false を禁止。x3 は false に決まっているので矛盾
    assert(!ts.satisfiable());              // 節を足したあとも判定し直せる
}
```

### 高々 1 つを選ぶ

```cpp
#include <cassert>
#include "Graph/TwoSAT.hpp"

int main() {
    TwoSAT ts(6);
    // x0, ..., x5 のうち true にできるのは高々 1 つ
    ts.add_at_most_one({ {0, true}, {1, true}, {2, true}, {3, true}, {4, true}, {5, true} });
    ts.set_value(4, true);
    assert(ts.satisfiable());
    assert(ts.size() == 6);                 // 補助変数は size() にも answer() にも現れない
    for (int i = 0; i < 6; ++i) assert(ts.value(i) == (i == 4));
}
```

## 操作表

### 条件を足す

`i`, `j` は $0 \le i, j < n$ の変数番号、`f`, `g` は `bool` です。

| 操作 | 意味 | 使い分け |
| --- | --- | --- |
| `add_clause(i, f, j, g)` | $(x_i = f) \lor (x_j = g)$ | 「少なくとも一方」。基本の形です。 |
| `add_implication(i, f, j, g)` | $(x_i = f) \Rightarrow (x_j = g)$ | 「…ならば…」。`add_clause(i, !f, j, g)` と同じです。対偶 $(x_j = \lnot g) \Rightarrow (x_i = \lnot f)$ は自動で成り立つので、別に足す必要はありません。 |
| `forbid(i, f, j, g)` | $(x_i = f)$ かつ $(x_j = g)$ を禁止 | 「同時に選べない」。`add_clause(i, !f, j, !g)` と同じです。旗の配置はこれです。 |
| `set_value(i, f)` | $x_i = f$ | 値の固定。`add_clause(i, f, i, f)` と同じです。 |
| `add_equal(i, j)` | $x_i = x_j$ | 「同じ側を選ぶ」。 |
| `add_xor(i, j)` | $x_i \ne x_j$ | 「ちょうど一方だけ true」。`add_equal` の逆です。 |
| `add_at_most_one(literals)` | `(i, f)` の組を並べた `std::vector<std::pair<int, bool>>` のうち、真になる組が高々 1 個 | 3 個以上の排他。2 個なら `forbid` で足ります。 |

「少なくとも 1 個」は、3 個以上では 2-SAT で表せません。`add_at_most_one` で表せるのは「高々 1 個」までです。

### 構築・判定・取り出し

| 操作 | 返り値 | 内容 |
| --- | --- | --- |
| `TwoSAT()` | | 変数 $0$ 個。変数は後から増やせません。 |
| `TwoSAT(n)` | | 変数 $n$ 個。$n$ が負、または `INT_MAX / 2` を超えると `std::length_error` |
| `size()` | `int` | $n$。`add_at_most_one` の補助変数は数えません。 |
| `reserve(m)` | | $m \ge 0$ が必要です（守らないと `assert` で止まります）。節を合計 $m$ 本まで足しても辺の追加用配列が再確保されないよう、$2m$ 辺分の領域を確保します。追加済みの節と、`add_at_most_one` が展開した節も数えます。確保するのはこの配列だけです。`add_at_most_one` の補助変数で頂点用の配列が再確保されることはあります。結果は変わらず、時間とメモリだけに関わります。 |
| `satisfiable()` | `bool` | 現在の式を満たす割当があるか。`const` ではありません。 |
| `value(i)` | `bool` | $x_i$ の値。`const` |
| `answer()` | `std::vector<bool>` | 長さ $n$ の割当のコピー。`const` |

## 仕様と注意

### 判定と答え

- `satisfiable()` の結果は、式が変わるまで保存されます。変更なしで呼び直すと $O(1)$ です。節を足したあとに呼ぶと式全体を解き直します（差分更新ではありません）。
- **空の式**（節が 1 つもない式。変数 $0$ 個の `TwoSAT()` を含む）は、常に満たせます。`true` を返し、`answer()` は長さ $n$ です。
- **矛盾**する条件があれば `false` です。たとえば `set_value(i, true)` と `set_value(i, false)`、`add_equal(i, j)` と `add_xor(i, j)`、`add_xor(i, i)` です。`false` と分かった式に節を足しても無視され、`false` のままです。
- 恒真の節（`add_clause(i, true, i, false)`、`add_equal(i, i)` など）は何も追加せず、判定済みの結果も変えません。
- `value(i)` は、**現在の式**に対して `satisfiable()` が `true` を返したあとにだけ呼べます。節を足したら、もう一度 `satisfiable()` を呼ぶまで使えません。守らないと `assert` で止まります（`NDEBUG` では未定義動作です）。
- `answer()` は `satisfiable()` を呼びません。現在の式に対して `satisfiable()` が `true` を返したあとなら、各 $i$ について `value(i)` と同じ値が入った長さ $n$ のコピーです（$O(n)$）。判定前、節を足したあと、`false` のあとの中身は未規定です。
- 満たす割当は一般に複数あり、返る割当は ACL と同じとは限りません。

### `add_at_most_one`

並べた `(i, f)` のうち、$x_i = f$ が成り立つ組が高々 1 個になるようにします。同じ組を複数回渡すと、出現ごとに別々に数えます。

- `{ {0, true}, {0, true} }` は、$x_0$ が true なら 2 個数えるので、$x_0$ は `false` になります。
- `{ {0, true}, {0, false} }` は、どちらか一方が必ず成り立つので 1 個で、制約になりません。
- 空や 1 個を渡しても何も起きません。

展開の仕方は個数 $k$ で変わります。

- $k \le 4$: すべての対 $(\lnot a \lor \lnot b)$ を足します。
- $k \ge 5$: 「ここまでに真があった」を表す補助変数を $k-3$ 個作り、節を高々 $3(k-2)$ 本足します。これは各節を含意 2 本にする前の数で、恒真になる節は足されません。

補助変数は、ここまでの接頭辞に真があれば真になるよう強制されます。逆向き（補助変数が真ならば接頭辞に真がある）は不要です。補助変数が余分に真になっても、制約が弱まることはないからです。

補助変数は `size()`、`value`、`answer` からは見えません。内部の変数は増えるので、求解の時間と空間には数えます。

### 上限と例外

- 内部の変数（補助変数を含む）は `INT_MAX / 2` 個までです。超える `TwoSAT(n)` や `add_at_most_one` は `std::length_error` です。
- 辺の格納数にも上限があり、超えると `std::length_error` です（上限は実装を参照してください）。`add_equal`、`add_xor`、`add_at_most_one` のように節を複数足す操作の途中で投げたときは、一部の節だけが入った状態で残るので、その `TwoSAT` は使わず作り直してください。
- 範囲外の添字は `assert` で止まります（`NDEBUG` では未定義動作です）。

### ACL からの移行

| ACL | 本ライブラリ |
| --- | --- |
| `#include <atcoder/twosat>` | `#include "Graph/TwoSAT.hpp"` |
| `atcoder::two_sat sat(n);` | `TwoSAT sat(n);` |
| `sat.add_clause(i, f, j, g);` | そのまま |
| `sat.satisfiable()` | そのまま |
| `sat.answer()` | そのまま（`satisfiable()` が `true` のあとで呼ぶ） |

節の意味、添字、引数の順は ACL と同じなので、型名と include を換えるだけで動きます。そのうえで、`add_clause(i, !f, j, g)` のような否定を含む書き方を `add_implication` や `forbid` に書き換えると、否定の付け間違いを減らせます。ACL にない `value`、`size`、`reserve` も使えます。

## 計算量

$n$ を `size()`、$N$ を内部の変数の総数（$n$ と補助変数の合計）、$M$ を足した節の総数とします。$M$ は `add_at_most_one` を展開したあとの数で、恒真の節は数えません。

- `add_at_most_one` 以外の追加（`add_clause`、`add_implication`、`forbid`、`set_value`、`add_equal`、`add_xor`）は償却 $O(1)$ です。`add_at_most_one` は個数 $k$ に対して償却 $O(k)$ です。
- `satisfiable()` は、式が前回の判定から変わっていなければ $O(1)$ です。変わっていれば解き直しで、最悪 $O(N+M)$ です。節の追加と判定を交互に $q$ 回行うと、最悪 $O(q(N+M))$ になります。
- `size()`、`value(i)` は $O(1)$、`answer()` は $O(n)$、`TwoSAT(n)` は $O(n)$ です。
- 空間は $O(N+M)$ です。`reserve` で確保した分は別です。

## アルゴリズム

### 含意グラフと真の閉包

節 $(a \lor b)$ を、含意 $\lnot a \to b$ と $\lnot b \to a$ の 2 辺にします（単位節 $(a \lor a)$ は $\lnot a \to a$ の 1 辺）。頂点はリテラル $2N$ 個です。辺 $u \to v$ があれば必ず $\lnot v \to \lnot u$ もある（対偶）のが要点です。

リテラルの集合 $S$ が、閉じていて（$S$ から出る辺の行き先がすべて $S$ に入る）、矛盾しない（$\ell$ と $\lnot\ell$ を両方含まない）とします。このとき $S$ を真と決めて、後で取り消す必要はありません。

- $S$ のリテラルを含む節は満たされます。
- $s \in S$ の否定を含む節 $(\lnot s \lor b)$ は辺 $s \to b$ に当たり、$S$ が閉じているので $b \in S$ で、やはり満たされます。
- よって、残る節は $S$ に現れない変数だけの節で、残りの問題は独立に解けます。未確定のリテラル $u$ から、偽に確定したリテラル $\lnot s$（$s \in S$）へ向かう辺もありません。辺 $u \to \lnot s$ があれば対偶の辺 $s \to \lnot u$ もあり、$S$ が閉じているので $\lnot u \in S$ となって、$u$ が未確定であることに反します。

未確定のリテラル $u$ から到達できる集合 $C(u)$ を求め（確定済みの真に着いたら止めます）、矛盾しなければ確定します。$C(u)$ が $\ell$ と $\lnot\ell$ の両方を含むなら、$u$ は偽でなければならないので、$\lnot u$ から到達できる $C(\lnot u)$ を調べ、矛盾しなければ確定します。満たす割当があれば、その割当で真になる $u$ か $\lnot u$ の $C$ は矛盾しません。

試行の前に、次の準備をします。

- 変数ごとに、出辺がない側のリテラルを先に真にします。両方とも出辺がなければ、変数を `false` にします。
- 各リテラルの出辺は 2 本まで直接格納します。残りの辺だけを別の配列に置きます。
- 出辺が 2 本以下で、行先がすべて真に確定済みなら、そのリテラルを真にして試行を省略します。
- 出辺のない側を確定したあとの未確定の変数のうち、先頭の最大 256 個を先に処理します。矛盾が早く見つかる式では、ここで `false` と分かります。
- 残りの変数は、次の一括確定を繰り返します。各変数について、出辺が 2 本以下ですべて真に確定済みの行先へ向かう側があれば、その側を真にします。先行処理で確定済みの変数は値を保ったまま取り除きます。残りの未確定数が前回の $3/4$ 未満に減る間だけ繰り返します。1 周のリスト走査量は前回の未確定数に比例し、それが等比的に減るので、走査量の総和は線形です。
- 一括確定をやめたあとに残った変数は、後述の試行で 1 つずつ確定します。

なお、直近 64 節の追加は、書き込み先を先読みするために保留されます。保留分は `satisfiable()` が判定を始めるときに必ず含意グラフへ反映するので、結果には影響しません。

### 両極性を交互に進める

$C(u)$ を最後まで調べて矛盾すると、その作業は確定に結びつきません。これが続くと線形時間になりません。そこで $C(u)$ と $C(\lnot u)$ を、辺 16 本ずつ交互に進めます。1 本の辺の途中でも中断するので、出辺の多い頂点でも片方だけが先に走り過ぎることはありません。

- 先に矛盾なく終わった側を確定し、もう一方は捨てます。捨てる側が調べた辺は、確定する側より高々 16 本多いだけです。確定したリテラルは二度と展開されないので、確定する側が調べる辺は全体でも各辺 1 回までです。捨てた側の作業は確定した側の作業に含めて数えられるので、合計は $O(N+M)$ です。
- 先に矛盾が見つかった側があれば、もう一方を打ち切りなしで最後まで進めます。矛盾なく終われば、その側を確定します。矛盾した側の作業は、その時点のもう一方の作業より高々 16 辺多いだけなので、同じく確定した側の作業に含めて数えられます。
- 両側が同じリテラルに到達することもあります。確定するときは、捨てる側の印を先に消してから確定側の印を付けるので、確定済みの値は保たれます。

### 最後の矛盾

$u$ 側も $\lnot u$ 側も矛盾したときは、$u$ を真にしても偽にしても矛盾します。ここで充足不能と分かり、探索全体を打ち切って `false` を返します。このときの打ち切りなしの探索は 1 回きりで、$O(N+M)$ に収まるので、全体の線形時間は保たれます。

最後まで矛盾しなければ、すべての変数についてどちらか一方のリテラルが真に確定しており、`value(i)` は $x_i$ が真に確定したかどうかを返します。

## Verify

- [Library Checker: Two SAT](https://judge.yosupo.jp/problem/two_sat)（`tests/verify/two_sat/two_sat.test.cpp`）: 節数 $m$ を `reserve` に渡し、`add_clause` で節を足して、`satisfiable` と `value` で出力します。入出力は、自前のバッファによる高速な読み書きです。
- [AtCoder Library Practice Contest H: Two SAT](https://atcoder.jp/contests/practice2/tasks/practice2_h)（`tests/verify/two_sat/practice2_h.test.cpp`）: 距離が $D$ 未満の位置の組を `forbid` で禁止し、`answer` で各旗の位置を決めます。
- 回帰テスト `tests/two_sat.cpp`: 次を確かめます。
  - 2 変数で作れる 10 種類の節（単位節・恒真節を含む）のすべての部分集合を、全探索に照合します。
  - 変数 1〜8 個で、`add_at_most_one` を含む全種類の追加操作をランダムに 2000 組繰り返し、追加のたびに判定と割当を全探索（補助変数なし）に照合します。
  - 変数 30〜329 個で、節数が変数の約 0.8〜1.3 倍（閾値付近）のランダムな式を 500 件、既存の `Graph::scc_ids()` による判定と照合します。割当は、すべての節を満たすかで確かめます。
  - 2 つの試行が同じ経路に合流する式を、変数 31〜33、63〜65 個などの境界で確かめます。コピーした `TwoSAT` と、節を足したあとの再判定も確認します。
  - 次数の高い星状の式（約 $4000$ 変数）で、葉同士の禁止だけで中心を固定した場合と、単位節で固定した場合の割当が一致することを確かめます。判定後に辺を足した再判定と、そのあとの矛盾も確認します。
  - 先頭 256 件の先行処理のあとに、出辺の少ない変数が段階的に確定していく式を確かめます。残った変数で矛盾する節を後から足す場合も確認します。
  - $200000$ 変数の含意の鎖と、$20000$ 変数の `add_at_most_one`。後から節を足して矛盾させる場合も確認します。
