---
title: RangeSet
documentation_of: //DataStructure/RangeSet.hpp
---

## 概要

整数の集合を、重ならず隣り合わない半開区間 $[l,r)$ の列として左端の昇順に管理します。区間や一点の追加・削除・反転、所属判定、前後の登録値の検索、最小の未登録値（mex）、集合演算ができます。計算量は整数の個数ではなく区間の数で決まるので、座標が $10^{18}$ 程度でも使えます。

型は二つあり、同じヘッダーにあって操作も同じです。更新と検索が中心なら `RangeSet<T>`、更新の合間に `rank`、`kth`、`kth_mex`、`count`、`max_length` を何度も呼ぶなら `RangeSetOrderStatistic<T>` を使います。後者は `RangeSet<T, true>` の別名なので、型名を変えるだけで切り替えられます。

| 型 | 内部 | 特徴 |
| --- | --- | --- |
| `RangeSet<T>`（通常版） | `std::map`（左端から右端への対応） | 区間更新の計算量が小さく、メモリも少なめです。`rank`、`kth`、`kth_mex`、`max_length` は区間を先頭から数えるので $O(m)$ です。 |
| `RangeSetOrderStatistic<T>`（順序統計版） | 左端をキーとする AVL 木。各節点が部分木の整数の個数と最長の区間の幅を持つ | `rank`、`kth`、`kth_mex`、`count` が $O(\log(m+2))$、`max_length` が $O(1)$ です。区間更新は通常版より重く、メモリも多めです。 |

`#include "DataStructure/RangeSet.hpp"` で使えます（C++17 以上）。`T` は 64 bit 以下の符号付き整数（`int`、`long long` など）で、$m$ は区間の数です。

## 使用例

それぞれ `main` を含む独立したプログラムです。出力はコメントに示します。

### 区間の追加・削除と mex

```cpp
#include <iostream>
#include "DataStructure/RangeSet.hpp"

int main() {
    RangeSet<int> rs;
    rs.insert(0, 3);                        // {0, 1, 2}
    rs.insert(5, 8);                        // {0, 1, 2, 5, 6, 7}
    std::cout << rs.insert(2, 6) << '\n';   // 2   3 と 4 が増えて [0, 8) になる
    std::cout << rs.mex() << '\n';          // 8
    std::cout << rs.erase(3, 5) << '\n';    // 2   3 と 4 を除く
    std::cout << rs.mex() << '\n';          // 3
    for (auto [l, r] : rs) std::cout << '[' << l << ", " << r << ")\n";
    // [0, 3)
    // [5, 8)
    if (auto p = rs.find_interval(6)) std::cout << p->first << ' ' << p->second << '\n';  // 5 8
    std::cout << rs.find_interval(4).has_value() << '\n';                                  // 0
    rs.erase(0, 8);
    std::cout << rs.empty() << ' ' << rs.size() << '\n';   // 1 0   空になり、幅 0 の区間も残らない
}
```

### 順序統計版

```cpp
#include <iostream>
#include "DataStructure/RangeSet.hpp"

int main() {
    RangeSetOrderStatistic<long long> rs;
    rs.insert(10, 14);                                 // 10 11 12 13
    rs.insert(20, 23);                                 // 20 21 22
    rs.insert(100);                                    // 100
    std::cout << rs.sum_all() << '\n';                 // 8
    std::cout << rs.rank(21) << '\n';                  // 5   21 未満は 10 11 12 13 20
    std::cout << rs.kth(5).value_or(-1) << '\n';       // 21  0 始まりで 5 番目
    std::cout << rs.kth(8).value_or(-1) << '\n';       // -1  8 個しかない
    std::cout << rs.count(12, 21) << '\n';             // 3   12 13 20
    std::cout << rs.kth_mex(10).value_or(-1) << '\n';  // 14  未登録は 0〜9 の次が 14 なので 10 番目は 14
    std::cout << rs.max_length() << '\n';              // 4   [10, 14)
    std::cout << rs.next_ge(15).value_or(-1) << '\n';  // 20
    std::cout << rs.prev_le(19).value_or(-1) << '\n';  // 13
}
```

### 構築と集合演算

```cpp
#include <iostream>
#include "DataStructure/RangeSet.hpp"

void show(const RangeSet<int>& s) {
    for (auto [l, r] : s) std::cout << '[' << l << ',' << r << ") ";
    std::cout << '\n';
}

int main() {
    RangeSet<int> a{7, 2, 1, 3, 2};   // 点の列から作る。順不同、重複可
    RangeSet<int> b;
    b.insert(3, 9);
    show(a);       // [1,4) [7,8)
    show(a | b);   // [1,9)
    show(a & b);   // [3,4) [7,8)
    show(a - b);   // [1,3)
    show(a ^ b);   // [1,3) [4,7) [8,9)
    a |= b;        // 代入版もある（&=、-=、^=）
    show(a);       // [1,9)
    a.flip(0, 5);  // [0, 5) の登録と未登録を入れ替える
    show(a);       // [0,1) [5,9)
}
```

### 最大値の扱い

```cpp
#include <iostream>
#include <limits>
#include <stdexcept>
#include "DataStructure/RangeSet.hpp"

int main() {
    constexpr long long inf = std::numeric_limits<long long>::max();
    RangeSet<long long> rs;
    rs.insert(5, inf);                          // [5, inf)。最大値は右端にだけ使える
    std::cout << rs.contains(inf) << '\n';      // 0   inf 自体は登録されない
    std::cout << rs.mex(5) << '\n';             // 9223372036854775807
    std::cout << rs.sum_all() << '\n';          // 9223372036854775802   unsigned long long
    try {
        rs.insert(inf);                         // 点としては登録できない
    } catch (const std::out_of_range&) {
        std::cout << "out_of_range\n";          // out_of_range
    }
}
```

## 操作早見表

$m$ は区間の数、$k$ は操作の範囲に接触する（重なるか隣り合う）区間の数、$n$ は集合演算の相手の区間の数、$p$ は構築に渡す列の長さです。`x` は点、$[l,r)$ は半開区間（$l\le r$）、`i` は 0 始まりの添字、`v` は列を表します。`width_type` と $B$ は「仕様と注意点」で説明します。

### 構築と状態

| 操作 | 内容 | 通常版 | 順序統計版 |
| --- | --- | --- | --- |
| `RangeSet<T> rs;` | 空集合を作ります。 | $O(1)$ | $O(1)$ |
| `RangeSet<T> rs{x0, x1, ...}`、`RangeSet<T> rs(v)` | 点の列（`std::vector<T>` の `v`）から作ります。順不同で、重複してもかまいません。`{l, r}` は区間ではなく 2 点です。 | $O(p\log(p+1))$ | $O(p\log(p+1))$ |
| `build(v)` | 点の列（順不同、重複可）から作り直します。 | $O(m+p\log(p+1))$ | $O(m+p\log(p+1))$ |
| `build_sorted(v)` | 昇順（重複可）の点の列から作り直します。 | $O(m+p)$ | $O(m+p)$ |
| `build_intervals(v)` | `std::vector<std::pair<T, T>>` の区間から作り直します。順不同でよく、重なる区間と隣り合う区間はまとめ、空区間は捨てます。 | $O(m+p\log(p+1))$ | $O(m+p\log(p+1))$ |
| `clear()` | 空にします。 | $O(m)$ | $O(m)$ |
| `empty()`、`size()`、`interval_count()` | 空か、区間の数（`int` と `std::size_t`）を返します。`size()` は整数の個数ではありません。 | $O(1)$ | $O(1)$ |
| `sum_all()`、`total_length()` | 登録済みの整数の個数を返します（`width_type`）。二つは同じ値です。 | $O(1)$ | $O(1)$ |

`build`、`build_sorted`、`build_intervals` は以前の内容を破棄します。表の $m$ は、その破棄する区間の数です。

### 更新

| 操作 | 内容 | 通常版 | 順序統計版 |
| --- | --- | --- | --- |
| `insert(x)`、`erase(x)` | 点を加える、除きます。実際に変わったときは 1、変わらないときは 0 を返します（`width_type`）。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `toggle(x)` | 点の登録を反転します。反転後に登録されていれば `true` を返します。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `insert(l, r)`、`erase(l, r)` | 区間を加える、除きます。実際に増減した整数の個数を返します（`width_type`）。 | 償却 $O(\log(m+2)+k)$ | $O((k+1)\log(m+2))$ |
| `flip(l, r)` | 区間内の登録と未登録を入れ替えます。戻り値はなく、補助領域を $O(k+1)$ 使います。 | 償却 $O(\log(m+2)+k)$ | $O((k+1)\log(m+2))$ |

### 検索

| 操作 | 内容 | 通常版 | 順序統計版 |
| --- | --- | --- | --- |
| `contains(x)`、`contains(l, r)` | 点が登録済みか、$[l,r)$ がすべて登録済みかを返します（`bool`）。空区間は `true`。旧名は `contained(x)`、`covered(l, r)`。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `find_interval(x)`、`find_interval(l, r)` | 点 `x` を含む区間、または $[l,r)$ をすべて含む区間を返します（`std::optional<std::pair<T, T>>`）。なければ `nullopt`。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `covered_by(x)`、`covered_by(l, r)` | 旧 API。`find_interval` と同じ区間を `std::pair<T, T>` で返し、ないときは $(-B,-B)$ です。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `intersects(l, r)` | $[l,r)$ に登録済みの整数が一つでもあるかを返します（`bool`）。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `min()`、`max()` | 登録済みの最小値、最大値を返します（`std::optional<T>`）。空なら `nullopt`。`max()` は右端ではなく、登録済みの最大の整数です。 | $O(1)$ | $O(\log(m+2))$ |
| `next_ge(x)`、`next_gt(x)` | `x` 以上、`x` より大きい最小の登録済みの値を返します（`std::optional<T>`）。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `prev_le(x)`、`prev_lt(x)` | `x` 以下、`x` 未満で最大の登録済みの値を返します（`std::optional<T>`）。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `mex()` | 0 以上で最小の未登録値を返します（`T`）。 | $O(1)$ | $O(1)$ |
| `mex(x)` | `x` 以上で最小の未登録値を返します（`T`）。`x` を含む区間の右端、なければ `x` です。 | $O(\log(m+2))$ | $O(\log(m+2))$ |
| `prev_mex(x)` | `x` 以下で最大の未登録値を返します（`std::optional<T>`）。`T` の最小値まで登録済みが続くときだけ `nullopt` です。 | $O(\log(m+2))$ | $O(\log(m+2))$ |

### 順序統計

どちらの型でも呼べます。通常版の `rank`、`kth`、`kth_mex`、`max_length` は、区間を先頭から数えます。

| 操作 | 内容 | 通常版 | 順序統計版 |
| --- | --- | --- | --- |
| `rank(x)` | `x` 未満の登録済みの整数の個数を返します（`width_type`）。 | $O(m)$ | $O(\log(m+2))$ |
| `count(l, r)` | $[l,r)$ にある登録済みの整数の個数を返します（`width_type`）。 | $O(\log(m+2)+k)$ | $O(\log(m+2))$ |
| `kth(i)` | 登録済みの整数を昇順に並べたときの、0 始まりで `i` 番目を返します（`std::optional<T>`）。`i` が負、または個数以上なら `nullopt`。 | $O(m)$ | $O(\log(m+2))$ |
| `kth_mex(i)` | 0 以上の未登録値を昇順に並べたときの、0 始まりで `i` 番目を返します（`std::optional<T>`）。`i` が負、または答えが `T` の最大値を超えると `nullopt`。 | $O(m)$ | $O(\log(m+2))$ |
| `max_length()` | 最長の区間の幅を返します（`width_type`）。空なら 0。 | $O(m)$ | $O(1)$ |

### 列挙と集合演算

| 操作 | 内容 | 通常版 | 順序統計版 |
| --- | --- | --- | --- |
| `begin()`、`end()` | 区間を左端の昇順にたどる双方向イテレータ。`*it` は区間 $[l,r)$ を表す組です。 | 全体で $O(m)$ | 全体で $O(m)$ |
| `to_vector()` | 全区間を昇順の `std::vector<std::pair<T, T>>` で返します。 | $O(m)$ | $O(m)$ |
| `get_intervals()` | 全区間を `std::set<std::pair<T, T>>` で返します。 | $O(m)$ | $O(m)$ |
| `output()` | 区間を `[l, r)` の形で 1 行ずつ標準出力に書きます。出力先は [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に連動します（既定は `std::cout`、`INPUT_FASTIO` なら `FastIO`）。 | $O(m)$ | $O(m)$ |
| `intersection(l, r)` | $[l,r)$ に含まれる登録済みの区間を、$[l,r)$ で切って昇順の `std::vector` で返します。 | $O(\log(m+2)+k)$ | $O(\log(m+2)+k)$ |
| `gaps(l, r)` | $[l,r)$ 内の未登録の区間を昇順の `std::vector` で返します。 | $O(\log(m+2)+k)$ | $O(\log(m+2)+k)$ |
| `complement(l, r)` | `gaps(l, r)` の区間でできた、同じ型の集合を返します。 | $O(\log(m+2)+k)$ | $O(\log(m+2)+k)$ |
| 集合演算 | 和、積、差、対称差を、同じ型の集合どうしで求めます。演算子は使用例の「構築と集合演算」を参照してください。 | $O(m+n)$ | $O(m+n)$ |

## 仕様と注意点

### 型と範囲

- `T` は 64 bit 以下の符号付き整数です。符号なし整数や 64 bit を超える整数は、`static_assert` でコンパイルエラーになります。
- 区間は半開区間 $[l,r)$ で、$l\le r$ とします（`assert` で検査し、`NDEBUG` では検査しません）。端点には `T` の最小値から最大値までのすべての値を使え、番兵はありません。
- `T` の最大値は右端にだけ使えます。登録される整数にはなれないので、`insert(l, r)` の `r` に最大値を渡しても、最大値自体は登録されません。`insert(x)`、`toggle(x)`、点の列からの構築（コンストラクタ、`build`、`build_sorted`）に最大値を渡すと `std::out_of_range` を投げ、集合は変わりません。最大値に対する `erase(x)` は何もせず 0 を返し、`contains(x)` は `false` です。
- `width_type` は個数や幅を表す型で、`sizeof(T) < 8` なら `long long`、`sizeof(T) == 8` なら `unsigned long long` です。`insert`、`erase` が返す増減の個数と、`sum_all`、`count`、`rank`、`max_length` の戻り値がこの型です。8 バイトの `T` では全体の幅が $2^{64}-1$ になるので符号なしです。差を取るときは、負の値にならないよう注意してください。
- `interval_type` は `std::pair<T, T>` です。`const_iterator` は区間 $[l,r)$ を左端の昇順にたどる双方向イテレータです。

### 空区間と見つからない場合

- 空区間 $[l,l)$ を渡すと、`insert`、`erase`、`flip` は何もせず、`insert`、`erase` は 0 を返します。`count` は 0、`intersects` は `false`、`contains`、`covered` は `true` です。`intersection`、`gaps`、`complement` の結果は空で、`build_intervals` は空区間を捨てます。
- 保持する区間は必ず $l<r$ です。`erase` で集合が空になっても幅 0 の区間は残らず、`size()` は 0 で、`get_intervals()` や `output()` にも現れません。
- 該当する値がないとき、`std::optional` を返す関数（`find_interval`、`min`、`max`、`next_ge`、`next_gt`、`prev_le`、`prev_lt`、`prev_mex`、`kth`、`kth_mex`）は `std::nullopt` を返します。`mex` は常に値を返します。
- `.value_or(-1)` で既定値にできるのは、`std::optional<T>` を返す関数（`find_interval` 以外）に限ります。`find_interval` は `std::optional<std::pair<T, T>>` を返すので `value_or(-1)` は使えません。使用例の「区間の追加・削除と mex」のように `if (auto p = rs.find_interval(x))` で調べ、見つかったときだけ `p->first`、`p->second` を読みます。

`find_interval` と `covered_by` は、見つかったときは同じ区間を返します。違いは、見つからないとき（空区間を含む）の表し方です。

| 項目 | `find_interval` | `covered_by` |
| --- | --- | --- |
| 戻り値の型 | `std::optional<std::pair<T, T>>` | `std::pair<T, T>` |
| 見つかったとき | 点または $[l,r)$ を含む区間 $[a,b)$ | 同じ |
| 見つからないとき、空区間 | `std::nullopt` | $(-B,-B)$ |

$M$ を `T` の最大値として $B=\lfloor M/2\rfloor$ です。`int` なら $(-B,-B)$ は $(-1073741823,-1073741823)$ です。保持する区間は必ず $l<r$ なので、本物の区間と取り違えることはありません。どちらも登録されている区間そのものを返し、$[l,r)$ では切りません。新しく書くなら `find_interval` を使い、`covered_by` は従来のコードをそのまま動かすために残してあります。

### 添字と順序

- `kth(i)` と `kth_mex(i)` の `i` は 0 始まりで、64 bit 以下の整数型（`int`、`long long`、`std::size_t` など）を渡せます。`T` と違って符号なしでもかまいません。浮動小数点数や 64 bit を超える整数は `static_assert` でコンパイルエラーです。`kth_mex` が数えるのは 0 以上の未登録値だけで、`kth_mex(0)` は `mex()` と同じです。
- `rank(x)` は `x` 未満の個数です。`x` 以下の個数は `rank(x + 1)` で求められます。`x` が `T` の最大値のときは `x + 1` が溢れるので、代わりに `sum_all()` を使います。
- `mex`、`kth_mex` は `T` の最大値を返すことがあります。最大値は決して登録されないからです。

### 更新・走査・構築

- 更新すると、それまでに得たイテレータは無効になるものとして扱ってください。走査中に更新しないでください。
- `get_intervals()` は $O(m)$ のコピーなので、読むだけなら `for (auto [l, r] : rs)` で直接走査できます。
- `build_sorted` の列は昇順で、重複はかまいません。昇順でないと `assert` に失敗し、`NDEBUG` では正しい集合になりません。最大値を含む列を `build` や `build_sorted` に渡して `std::out_of_range` が起きたときは、以前の内容が残ります。
- ムーブすると、元の集合は空になります。
- 通常版と順序統計版は別の型なので、代入や集合演算はできません。変換するときは `to_vector()` の結果を `build_intervals` に渡します。

### 従来の API からの変更

従来の名前（`covered`、`contained`、`covered_by`、`size`、`sum_all`、`get_intervals`、`output`）はそのまま使えます。`contained` と `covered` は `contains` と同じ動作です。変わった点は次の通りです。

- 従来は端点が $-B<l\le r<B$ に限られ、`erase` の後に幅 0 の区間が `size()`、`get_intervals()`、`output()` に残ることがありました。現在は `T` の全範囲を端点に使え、幅 0 の区間は残りません。
- `insert`、`erase`、`sum_all` の戻り値が `T` から `width_type` に変わりました。`RangeSet<long long>` では `unsigned long long` です。
- `mex(x)` の `x` に制限はなくなりました。

### 計算量の補足

保持空間はどちらも $O(m)$ で、順序統計版は節点が大きい分だけ多く使います。

- 通常版の区間更新が償却なのは、`std::map` の位置を指定した挿入と削除が償却 $O(1)$ だからです。順序統計版は、挿入や削除のたびに根まで部分木の情報を更新するので、1 回あたり $O(\log(m+2))$ かかります。多くの区間にまたがる更新が多いなら通常版が有利です。
- 順序統計版の `rank` と `kth` は、部分木の整数の個数を見ながら、根から一本の経路を下ります。空でない区間の `count(l, r)` は `rank(r) - rank(l)` で求めます。`kth_mex` は、`rank(0)` で負の登録済みの整数の個数を数えてから、もう一度木をたどります。このとき、左端が $l>0$ の区間の手前にある未登録の非負整数が「$l$ から $[0,l)$ の登録済みの個数を引いた数」になることを使います。`max_length` は根が持つ最長の幅です。各々の計算量は「順序統計」の表の通りです。
- `mex()` は更新のたびに保持している値を直すので $O(1)$ です。
- `flip` は未登録の部分を先に `gaps` で取り出すので、補助領域を $O(k+1)$ 使います。
- 集合演算は両方の区間を端から一度ずつたどり、結果を $O(m+n)$ で作ります。
- 実測の比較（旧実装を含む）は `benchmarks/rangeset.cpp.in` と `benchmarks/rangeset.csv` にあります。

## Verify

- [AtCoder ABC256 D](https://atcoder.jp/contests/abc256/tasks/abc256_d): 区間の和集合。`insert(l, r)` と走査（`tests/verify/rangeset/abc256_d.test.cpp`）
- [AtCoder ABC330 E](https://atcoder.jp/contests/abc330/tasks/abc330_e): 点の `insert`、`erase` と `mex()`（`tests/verify/rangeset/abc330_e.test.cpp`）
- [Library Checker Ordered Set](https://judge.yosupo.jp/problem/ordered_set): 順序統計版の `kth`、`rank`、`prev_le`、`next_ge`（`tests/verify/rangeset/ordered_set.test.cpp`）
- [Library Checker Predecessor Problem](https://judge.yosupo.jp/problem/predecessor_problem): `build_sorted`、`contains`、`next_ge`、`prev_le`（`tests/verify/rangeset/predecessor_problem.test.cpp`）

AtCoder の 2 問は公開サンプルでの検証で、提出が AC になることを確認したものではありません。`tests/rangeset.cpp` は、通常版と順序統計版の両方を、小さい座標のビット配列で持つ愚直な実装との乱択比較と、`int`、`long long` の最小値から最大値までの場合で確認します。
