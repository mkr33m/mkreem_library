---
title: SuffixArray
documentation_of: //String/SuffixArray.hpp
---

## 概要

文字列や整数列の接尾辞を辞書順に並べた接尾辞配列 `sa` と、隣り合う接尾辞の最長共通接頭辞（LCP）の配列 `lcp_array` を求めます。構造体 `SuffixArray` は、これらを使って LCP と部分文字列の比較、パターン検索、異なる部分文字列の統計、LCP 区間、接尾辞木を扱います。巡回シフトを調べる関数もあります。列は構築後に変更できません。

| やりたいこと | 使うもの |
| --- | --- |
| `sa`、`rank`、LCP の配列を自分の処理に使う | 関数 `suffix_array`、`lcp_array`、`suffix_array_with_lcp`。配列だけを作り、余分な表を持たない |
| LCP・比較・検索を何度も行う、部分文字列の統計、LCP 区間、接尾辞木 | 構造体 `SuffixArray<Sequence>` |
| 巡回シフトの最小・最大、並べ替え | 関数 `min_rotation`、`max_rotation`、`cyclic_shift_order` |
| 複数の文字列をまたぐ LCP、最長共通部分文字列 | [GeneralizedSuffixArray](https://mkr33m.github.io/mkreem_library/String/GeneralizedSuffixArray.hpp.html) |
| 列を書き換えたい、確率的な比較で足りる | 末尾の追加・削除は [RollingHash](https://mkr33m.github.io/mkreem_library/String/RollingHash.hpp.html)。途中の更新は派生版の [DynamicRollingHash](https://mkr33m.github.io/mkreem_library/String/DynamicRollingHash.hpp.html)（長さ一定で 1 点の書き換え）、[EditableRollingHash](https://mkr33m.github.io/mkreem_library/String/EditableRollingHash.hpp.html)（挿入・削除・区間反転・区間代入） |

## 使用例

`banana` の接尾辞を辞書順に並べると `a`、`ana`、`anana`、`banana`、`na`、`nana` です。`sa` はその開始位置 `{5, 3, 1, 0, 4, 2}`、`lcp` は隣り合う接尾辞の共通接頭辞の長さ `{1, 3, 0, 0, 2}` になります。

```cpp
#include <cassert>
#include <string>
#include <utility>
#include <vector>
#include "String/SuffixArray.hpp"

int main() {
    const std::string s = "banana";

    // 関数: 配列だけが必要なとき
    const auto sa = suffix_array(s);
    const auto lcp = lcp_array(s, sa);
    assert(sa == std::vector<int>({5, 3, 1, 0, 4, 2}));  // a, ana, anana, banana, na, nana
    assert(lcp == std::vector<int>({1, 3, 0, 0, 2}));    // lcp[k] は sa[k] と sa[k+1] の LCP

    // 構造体: 同じ列への問い合わせを繰り返すとき
    const SuffixArray idx(s);
    assert(idx.rank[0] == 3);                            // "banana" は 3 番目（0 始まり）
    assert(idx.lcp(1, 3) == 3);                          // "anana" と "ana" の LCP
    assert(idx.compare(0, 3, 3, 6) > 0);                 // "ban" > "ana"
    assert(idx.count("ana") == 2);                       // 重なる出現も数える
    assert(idx.find_first("ana") == 1 && idx.find_last("ana") == 3);
    assert(idx.locate("ana") == std::vector<int>({3, 1}));    // 接尾辞配列の順
    assert(idx.equal_range("an") == std::make_pair(1, 3));    // 順位の半開区間 [1, 3)
    assert(idx.equal_range("") == std::make_pair(0, 6));      // 空のパターンは [0, n)
    assert(!idx.contains("band"));

    // 部分文字列の統計
    assert(idx.count_distinct_substrings() == 15);
    assert(idx.kth_substring(1) == std::make_pair(3, 5));     // "an"（0 始まり）
    assert(idx.longest_repeated_substring() == std::make_pair(3, 6));  // "ana"
    assert(idx.lcp_sums() == std::vector<long long>({6, 9, 6, 7, 4, 3}));
    assert(idx.lcp_sum() == 7);
    assert(idx.lcp_sum<__int128_t>() == 7);
}
```

整数列、LCP 区間、接尾辞木、巡回シフトの例です。接尾辞木の辺の長さを足すと、異なる部分文字列の個数に一致します。

```cpp
#include <cassert>
#include <vector>
#include "String/SuffixArray.hpp"

int main() {
    // 整数列は値の大小だけを使う。値の範囲が広くてもよい。
    const std::vector<long long> a{30, 10, 30, 10, 20};
    assert(suffix_array(a) == std::vector<int>({3, 1, 4, 2, 0}));
    const SuffixArray seq(a);
    assert(seq.count(std::vector<long long>{30, 10}) == 2);

    const SuffixArray idx("banana");

    // LCP 区間 (l, r, h): 順位 [l, r) の接尾辞が長さ h の接頭辞を共有する。内側が先
    std::vector<std::vector<int>> intervals;
    idx.for_each_lcp_interval([&](int l, int r, int h) { intervals.push_back({l, r, h}); });
    assert((intervals == std::vector<std::vector<int>>{ {1, 3, 3}, {0, 3, 1}, {4, 6, 2} }));

    // 接尾辞木: 根以外の頂点の辺の長さの総和が、異なる部分文字列の個数になる
    const auto nodes = idx.suffix_tree();
    long long edges = 0;
    for (int v = 1; v < int(nodes.size()); ++v) {
        edges += nodes[v].depth - nodes[nodes[v].parent].depth;
    }
    assert(nodes.size() == 7 && edges == 15);

    // 巡回シフト "cabab": ababc (1), abcab (3), babca (2), bcaba (4), cabab (0)
    assert(min_rotation("cabab") == 1 && max_rotation("cabab") == 0);
    assert(cyclic_shift_order("cabab") == std::vector<int>({1, 3, 2, 4, 0}));
    assert(cyclic_shift_order("abab") == std::vector<int>({0, 2, 1, 3}));  // 等しいシフトは位置の昇順
}
```

## 公開 API

以下、$n$ は列の長さです。位置は 0 始まりで、区間 $[l,r)$ は $0\le l\le r\le n$ の半開区間です。接尾辞 $i$ は位置 $i$ から末尾までの部分文字列で、$i=n$ は空の接尾辞です。順位は `sa` 上の位置（0 始まり）です。範囲外の指定は未定義動作で、多くは `assert` で検査されます。

### 関数

`s` は `std::string`、`std::string_view`、`const char*`、`std::vector<T>` のいずれか、`v` は `std::vector<int>` です。

| 関数 | 戻り値 |
| --- | --- |
| `suffix_array(s)` | `sa`。長さ $n$ で、`sa[k]` は辞書順で $k$ 番目の接尾辞の開始位置 |
| `suffix_array(v, upper)` | `v` の各値が $0$ 以上 `upper` 以下と分かっているときの `sa`。`upper` は `v` が空でも $0$ 以上 |
| `lcp_array(s)`、`lcp_array(s, sa)` | 長さ $\max(n-1,0)$ の配列。`lcp[k]` は `sa[k]` と `sa[k+1]` から始まる接尾辞の LCP。`sa` を渡すと再計算しない |
| `suffix_array_with_lcp(s)`、`suffix_array_with_lcp(v, upper)` | `std::tuple` の `(sa, rank, lcp)`。`rank[sa[k]] = k` |

### 構築と参照

`Sequence` は `std::string`（既定）、`std::string_view`、`std::vector<T>` のいずれかです。型は引数から決まるので、`SuffixArray idx(s)` のように省略できます（`const char*` は `std::string` になります）。パターン `t` は、文字列では `std::string_view` に変換できるもの、それ以外は `Sequence` と同じ型の列です。検索系には、自分自身の部分文字列 $[l,r)$ を探す `(l, r)` 版もあります。

| 操作 | 内容 |
| --- | --- |
| `SuffixArray(s)` | `s` を保持し、`sa`、`rank`、`lcp_array` を作る。`s` は値渡しなので、コピーを避けるなら `std::move` する |
| `SuffixArray(v, upper)` | `Sequence` が `std::vector<int>` で、各値が $0$ 以上 `upper` 以下のとき。`upper` は列が空でも $0$ 以上 |
| `sa`、`rank`、`lcp_array` | 公開メンバ。意味は関数版と同じで、`rank[i]` は接尾辞 $i$ の順位。読み取り専用 |
| `size()`、`empty()`、`text()` | $n$、空か、保持している列 |
| `operator[](k)`、`rank_of(i)` | `sa[k]`、`rank[i]` |
| `build_rmq()` | LCP の RMQ を先に構築する |

### LCP と比較

| 操作 | 内容 |
| --- | --- |
| `lcp(i, j)` | 接尾辞 $i$ と $j$ の LCP。$0\le i,j\le n$。$i=j$ なら $n-i$、どちらかが $n$ なら $0$ |
| `suffix_less(i, j)` | 接尾辞 $i$ が $j$ より辞書順で小さいか。空の接尾辞が最小で、$i=j$ は偽 |
| `lcp(l, r, x, y)` | 部分文字列 $[l,r)$ と $[x,y)$ の LCP |
| `equal(l, r, x, y)` | 二つの部分文字列が等しいか |
| `is_prefix(l, r, x, y)` | $[l,r)$ が $[x,y)$ の接頭辞か。空の区間は常に真 |
| `compare(l, r, x, y)`、`less(l, r, x, y)` | 辞書順で小さければ $-1$、等しければ $0$、大きければ $1$。`less` は小さいか |

### 検索

| 操作 | 内容 |
| --- | --- |
| `equal_range(t)` | `t` を接頭辞に持つ接尾辞の順位の半開区間 `{lo, hi}`（`std::pair<int, int>`）。なければ `lo == hi` で挿入位置を指す。空のパターンは $[0,n)$ |
| `lower_bound(t)`、`upper_bound(t)` | `equal_range(t)` の `first`、`second` |
| `contains(t)`、`count(t)` | 出現の有無、出現回数（重なりを含む） |
| `locate(t)` | 出現開始位置の `std::vector<int>`。接尾辞配列の順で、位置の昇順ではない |
| `find_first(t)`、`find_last(t)` | 出現開始位置の最小値、最大値。なければ $-1$ |

### 部分文字列の統計

| 操作 | 内容 |
| --- | --- |
| `count_distinct_substrings()` | 異なる空でない部分文字列の個数（`long long`） |
| `kth_substring(k)` | 異なる部分文字列を辞書順（接頭辞が先）に並べた $k$ 番目（0 始まり）の `{l, r}`。`text()` の $[l,r)$ がその部分文字列。$k < 0$ か個数以上なら `{-1, -1}` |
| `longest_repeated_substring(k = 2)` | $k$ 回以上（重なりを許す）現れる最長の部分文字列の `{l, r}`。複数あれば辞書順で最小。なければ `{-1, -1}`。$k\ge1$ で、$k=1$ は全体（空の列では `{-1, -1}`） |
| `shortest_unique_substrings()` | 長さ $n$ の配列。位置 $i$ から始まる部分文字列のうち、列全体でちょうど 1 回だけ現れる最短のものの長さ。なければ $-1$ |
| `distinct_substrings_by_length()` | 長さ $n+1$ の配列。`a[len]` は長さ `len` の異なる部分文字列の個数で、`a[0]` は $0$ |

### LCP の総和

| 操作 | 内容 |
| --- | --- |
| `lcp_sum<Sum = long long>()` | $i < j$ を満たす全ての位置の組について、接尾辞 $i$ と $j$ の LCP を足した値。`Sum` は和の型で、あふれるときは `lcp_sum<__int128_t>()` |
| `lcp_sums()` | 長さ $n$ の `std::vector<long long>`。`a[i]` は全ての $j$ について（$j=i$ も含む）、接尾辞 $i$ と $j$ の LCP を足した値 |

`lcp_sum` は全て同じ文字の列で最大の $(n^3-n)/6$ になり、$n$ が $3.8\times10^6$ ほどを超えると `long long` に収まりません。`lcp_sums` の各要素は $n^2$ 以下なので、`long long` で足ります。

### LCP 区間・接尾辞木・巡回シフト

| 操作 | 内容 |
| --- | --- |
| `for_each_lcp_interval(f)` | `f(l, r, h)` を、順位 $[l,r)$（$r-l\ge2$）の接尾辞の共通接頭辞がちょうど長さ $h>0$ で、左右どちらに広げても $h$ 未満になる区間ごとに呼ぶ。内側の区間が先で、根（$h=0$）は含まない |
| `suffix_tree()` | 接尾辞木の頂点の `std::vector<Node>`（下記） |
| `min_rotation(s)`、`max_rotation(s)` | 辞書順で最小・最大の巡回シフトの開始位置。同じものがあれば最小の位置。空文字列は $0$。`s` は `std::string_view` |
| `cyclic_shift_order(s)` | 長さ $n$ の巡回シフトを昇順に並べた開始位置。等しいものは開始位置の昇順。`s` は `std::string_view` |

`Node` は `{parent, depth, l, r, suffix}` を持つ構造体です。`parent` は親の番号（根は $-1$）、`depth` は根からその頂点までの文字列の長さ、$[l,r)$ はその頂点以下に属する接尾辞の順位、`suffix` はその頂点でちょうど終わる接尾辞の開始位置（なければ $-1$）です。`nodes[0]` が根（$[0,n)$）で、その文字列は空です。根以外の頂点の文字列は `text()` の `[sa[l], sa[l] + depth)` で、`sa[l]` を参照してよいのは根以外だけです（空の列には `sa[0]` がありません）。親は必ず子より前に、同じ親の子は辞書順に並びます。頂点数は $O(n)$ です。終端文字を付けないので、他の接尾辞の接頭辞になる接尾辞は内部頂点で終わります。

## 制約と注意

- **長さ**: $n$ は `int` で扱い、構築時に `n < INT_MAX` を `assert` で検査します。`suffix_tree` と `cyclic_shift_order` は頂点数や 2 倍の長さを `int` で持つため `n <= INT_MAX / 2` が必要です。添字と区間の範囲外は未定義動作です。多くは `assert` で検査しますが、`operator[]` と `rank_of` は検査せず、`NDEBUG` を付けると検査は無効になります。
- **空の列**: `sa`、`rank`、`lcp_array` は空で、検索は 0 件、`kth_substring` は `{-1, -1}`、`suffix_tree()` は根だけです。`min_rotation` と `max_rotation` は $0$、`cyclic_shift_order` は空です。
- **文字の順序**: 文字列は各バイトを `unsigned char`（0〜255）として比較するので、`char` が符号付きでも `'\xff'` が最大です。`std::vector<T>` は `T` 自身の順序（`<` と `==`）で比較し、符号なし整数は符号なしの順です。`std::vector<std::string>` のような列も使えます。
- **整数列**: 最小値を引く高速化と基数ソートは、`bool` を除く 64 ビット以下の整数の列だけが対象です。最大値と最小値の差が $\max(255,n)$ 以下なら、最小値を引いてそのまま SA-IS に渡します。差がそれより大きければ、$n\ge1024$ なら基数ソート、それ未満なら `std::sort` で順位に置き換えます。それ以外の型（`std::string` などの一般型、128 ビット整数、`bool`）は、どちらも使わず `std::sort` の比較ソートで順位に置き換えます。`suffix_array(v, upper)` も、`upper` が $\max(255,n)$ を超えると `upper` を使わず `suffix_array(v)` と同じ処理になります。
- **書き換え禁止**: `sa`、`rank`、`lcp_array` は公開メンバですが、構築後に書き換えてはいけません。RMQ、境界表、累積表は構築時の内容から作られ、後から書き換えても更新されません。
- **遅延構築**: 検索や LCP の `const` メンバ関数は、初回に内部の表を `mutable` なメンバへ作ります。複数のスレッドから同時に呼ばないでください。
- **`std::string_view`**: `SuffixArray<std::string_view>` は列をコピーせず、参照先をそのまま使います。参照先の文字列は `SuffixArray` より長く生かし、途中で書き換えないでください。一時的な `std::string` から作ってはいけません。
- **`const char*`**: NUL までの文字列として読みます。NUL を含むバイト列は、`std::string` か長さを指定した `std::string_view` で渡します。
- **`lcp_array(s, sa)`**: `sa` は `s` の接尾辞配列でなければなりません。`assert` で調べるのは順列かどうかだけです。
- **コンパイラ**: RMQ に `__builtin_clz` と `__builtin_ctz` を使うので、GCC または Clang が必要です。`__int128_t` の値を出力するには [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) を使います。

## 計算量

$\lvert t\rvert$ をパターンの長さ、$k$ を出現数、$B=\lfloor n/32\rfloor$ とします。

| 処理 | 時間 |
| --- | --- |
| `suffix_array`（文字列、`bool` を除く 64 ビット以下の整数で差が $\max(255,n)$ 以下の列） | $O(n)$ |
| `suffix_array`（同じ整数で、差がそれより大きい列） | $n\ge1024$ は $O(n)$（基数ソート）、それ未満は $O(n\log(n+1))$ |
| `suffix_array`（その他の一般型、128 ビット整数、`bool`） | $O(n\log(n+1))$（比較ソート）。要素の比較などは定数時間と仮定 |
| `lcp_array(s, sa)`、`rank` と `lcp_array` の構築 | $O(n)$ |
| RMQ の構築 | $O(n+B\log(B+1))$ |
| `lcp`、`compare` など（RMQ 構築後） | $O(1)$ |
| 検索（RMQ 構築後） | $O(\lvert t\rvert+\log(n+1))$。`(l, r)` 版は $O(\log(n+1))$。`locate` は $k$ が加わる |
| `kth_substring` | 累積表を作る最初の呼び出し（下記）は $O(n)$、以後 $O(\log(n+1))$。$k<0$ や空の列は $O(1)$ |
| 上記以外の統計、LCP の総和、LCP 区間、接尾辞木、巡回シフト | $O(n)$ |

構築後に保持する領域は、`sa`、`rank`、`lcp_array` の約 $3n$ 個の `int` と保持する列に、次に述べる表を加えたものです。SA-IS の作業領域は構築中だけ使います。

### 初回に作られる表

最初に必要になった呼び出しが、その表の構築時間を負担します。`sa`、`rank`、`lcp_array` だけを使うなら、どれも作られません。

| 表 | 作られるとき | 時間・領域 |
| --- | --- | --- |
| LCP の RMQ | 隣り合う順位以外の LCP が必要な最初の呼び出し（`lcp`、比較、検索、`equal_range(l, r)` など）、または `build_rmq()` | $O(n+B\log(B+1))$。マスクが約 $n$ 個、表が最大 $26B$ 要素 |
| 位置の最小値・最大値の RMQ | 出現が 2 つ以上ある最初の `find_first`、`find_last` | 同上。最小値用と最大値用を別々に作る |
| 先頭バイトの境界表 | $n\ge256$ の `std::string`・`std::string_view` で、空でないパターンを渡した最初の検索 | 異なる先頭バイトごとの二分探索で $O(\min(n,256)\log n)$。`int` が 257 個 |
| 累積表 | $n>0$ かつ $k\ge0$ で呼んだ最初の `kth_substring` | $O(n)$。`long long` が $n$ 個 |

総時間は変わりませんが、最初の問い合わせだけが遅くなるのを避けたいとき（時間を測るときなど）は、`build_rmq()` で LCP の RMQ を先に作れます。位置の RMQ は `build_rmq()` では作られません。

## アルゴリズム

- **接尾辞配列**: SA-IS（誘導ソート）です。LMS 部分文字列に名前を付けて縮約した列を、再帰して解きます。長さ 64 以下の列（縮約した列も含む）は SA-IS を使わず、全て同じ文字なら逆順、16 以下は接尾辞を直接比較して整列し、17 以上は計数ソートによる倍加法で求めます。
- **LCP**: Kasai 法です。位置を 1 つ進めても LCP は高々 1 しか減らない性質を使い、`rank` を介して $O(n)$ で求めます。
- **RMQ**: 配列を 32 要素のブロックに分け、ブロック内の各位置 $i$ について、ブロックの先頭から $i$ までの単調スタックを 32 ビットのマスクで持ちます。同じブロック内の区間 $[l,r)$ は、$r-1$ のマスクのうち $l$ 以上で最下位のビットが最小値の位置です。ブロックをまたぐ区間は、両端の部分ブロックをマスクで、間のブロックをブロック間の Sparse Table で求めます。`int` の添字では、ブロック数 $B$ に対して表は最大 $26B$ 要素です。
- **検索**: 接尾辞配列上の二分探索です。直前に直接比べた接尾辞とパターンの一致長を $h$ とします。$h\ge8$ なら、直前に比べた接尾辞と次の候補の LCP を RMQ で求め、パターンを比べ直さずに左右を決めます（LCP がちょうど $h$ のときだけ、一致済みの $h$ 文字の続きを直接比べます）。$h<8$ のときは RMQ を使わず、パターンの先頭から比べ直します。先頭バイトの境界表で範囲を絞った場合は 1 文字目が一致済みなので、2 文字目から比べます。見つかった範囲の端も、RMQ を使った二分探索で求めます。
- **統計**: 異なる部分文字列の数は $n(n+1)/2-\sum\mathrm{lcp}$ です。$k$ 番目は、順位 $i$ の接尾辞が新しく加える個数 $n-\mathrm{sa}[i]-\mathrm{lcp}[i-1]$（$i=0$ では $\mathrm{lcp}[-1]=0$ とみなす）の累積和を二分探索します。LCP の総和は順位順に走査し、LCP の値と個数をスタックに持って、左側の全接尾辞との LCP の和を更新します。
- **LCP 区間と接尾辞木**: スタックで LCP 区間を列挙し、これを内部頂点、各接尾辞を葉（または内部頂点）として組み立てます。
- **巡回シフト**: `min_rotation` と `max_rotation` は、二つの候補位置を比べ、負けた側を一致した長さの分だけまとめて捨てます。`cyclic_shift_order` は、列を最小周期の繰り返しとみなせるなら周期を、そうでなければ全体を、2 回繰り返した文字列の接尾辞配列から求めます。

## Verify

`tests/suffix_array.cpp` は、接尾辞配列・LCP・検索・比較・統計を愚直な実装と照合します。小さい列では全ての部分文字列と全ての区間の組を試し、`std::string`、`std::string_view`、整数列、SA-IS と短い列の分岐、先頭バイトの境界表も通ります。`tests/suffix_tree.cpp` は LCP 区間、接尾辞木、巡回シフトを愚直な実装と照合します。`tests/generalized_suffix_array.cpp` は、このヘッダーの `SuffixArray<std::vector<int>>` を使う [GeneralizedSuffixArray](https://mkr33m.github.io/mkreem_library/String/GeneralizedSuffixArray.hpp.html) のテストです。

`tests/verify/suffix_array/` には、次の問題を解くテストがあります。

- [Library Checker: Suffix Array](https://judge.yosupo.jp/problem/suffixarray)（`suffix_array`）
- [Library Checker: Number of Substrings](https://judge.yosupo.jp/problem/number_of_substrings)（`count_distinct_substrings`）
- [AOJ ALDS1_14_D](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_D)（`contains`）
- [ABC362 G](https://atcoder.jp/contests/abc362/tasks/abc362_g)（`count`）
- [ABC213 F](https://atcoder.jp/contests/abc213/tasks/abc213_f)（`lcp_sums`）

同じディレクトリの `longest_common_substring.test.cpp` は GeneralizedSuffixArray のテストです。`tests/verify/rolling_hash/ALDS1_14_D.test.cpp` は、上の AOJ の問題を `suffix_array` と RollingHash の辞書順比較による二分探索で解きます。
