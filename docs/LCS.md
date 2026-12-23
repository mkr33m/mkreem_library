---
title: LCS
documentation_of: //String/LCS.hpp
---

## 概要

2 本の列の最長共通部分列（LCS）を求めます。文字列と整数列のどちらにも使え、ビット並列の DP で 64 位置を一括処理します。通常の $O(nm)$ の DP に対する速度倍率は入力に依存し、常に 64 倍になるわけではありません。何を求めたいかで関数を選んでください。

- 長さだけなら `lcs_length`。DP 表を持たないので最も軽く、メモリも短い列の長さ程度で済みます。
- 部分列そのものが欲しいなら `longest_common_subsequence`。
- 元の列の何文字目同士が対応するかが欲しいなら `lcs_indices`。
- 挿入・削除・置換の最小回数が知りたいときは LCS ではなく [EditDistance](https://mkr33m.github.io/mkreem_library/String/EditDistance.hpp.html) です。

添字はすべて 0-indexed です。LCS が複数あるとき、どれが返るかは決まっていません（長さは常に同じです）。

## 使用例

```cpp
#include <cassert>
#include <string>
#include <utility>
#include <vector>
#include "String/LCS.hpp"

int main() {
    // 文字列。string, string_view, const char*, 文字列リテラルが使える
    assert(lcs_length("abc", "zabac") == 3);                     // "abc"
    assert(longest_common_subsequence("abc", "zabac") == "abc");  // std::string
    auto idx = lcs_indices("abc", "zabac");                      // (a の添字, b の添字)
    assert((idx == std::vector<std::pair<int, int>>{ {0, 1}, {1, 2}, {2, 4} }));

    // 整数列。型が違ってもよい（比較は共通の型で行う）
    std::vector<int> p{3, 1, 4, 1, 5, 9, 2, 6};
    std::vector<long long> q{1, 5, 9, 2, 6, 5, 3};
    assert(lcs_length(p, q) == 5);
    // 第 1 引数の要素型の vector が返る
    assert((longest_common_subsequence(p, q) == std::vector<int>{1, 5, 9, 2, 6}));

    // 空の列
    assert(lcs_length(std::string(), "abc") == 0);
    assert(lcs_indices(std::string(), "abc").empty());
}
```

## 操作表

`a`, `b` は文字列または整数列です。`n`, `m` を長い方・短い方の長さとします。引数の順を入れ替えても LCS の長さは変わりません。復元では、LCS が複数あるときにどれが返るかが変わることがあります。添字の組は常に `(a の添字, b の添字)` です。

| 関数 | 返り値 | 内容 | 時間 |
| --- | --- | --- | --- |
| `lcs_length(a, b)` | `int` | LCS の長さ | $O(n \lceil m/64 \rceil)$ |
| `lcs_indices(a, b)` | `std::vector<std::pair<int, int>>` | 対応する添字の組。両方とも狭義増加で、`a[i] == b[j]` | $O(nm/64 + (n+m)\log(n+1))$（下記「計算量」参照） |
| `longest_common_subsequence(a, b)` | `std::string` または `std::vector<T>` | LCS の 1 つ | 上と同じ |

### 返り値の型

`longest_common_subsequence` は、第 1 引数が `std::string`・`std::string_view`・`const char*`・文字列リテラルなど `std::string_view` に変換できる型なら `std::string` を返します。それ以外（`std::vector<int>` など）では、第 1 引数の要素型 `T` の `std::vector<T>` です。`std::vector<char>` を渡すと `std::string` ではなく `std::vector<char>` が返ります。

## 入力の要件

- 要素は 64 bit 以下の整数型（`char` を含む）です。`std::pair` や `std::string` の列、浮動小数点数の列は `static_assert` で弾かれます。`std::vector`, `std::array`, 生配列、`std::string` などが渡せます。
- 型の違う 2 列（`int` と `long long` など）は `std::common_type` に変換して比較します。符号付きと符号なしを混ぜると、符号付きの負の値が大きな値に化けるので避けてください。
- `char` の配列とリテラルは、最初の `'\0'` までを文字列とみなします。`'\0'` を含む文字列は `std::string` で渡してください。
- どちらの長さも `INT_MAX` 未満である必要があります。超えると `std::length_error` を投げます。
- 空の列を渡すと、長さ $0$、空の添字列、空の列（`std::string` か `std::vector<T>`）を返します。両方が空でも同じです。
- GCC / Clang の組み込み関数 `__builtin_popcountll` を使います。

### 整数でない要素の列

要素が文字列や `pair` の場合は、[Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) で 2 本をまとめて整数に直してから呼びます。

```cpp
#include <cassert>
#include <string>
#include <vector>
#include "Algorithm/Compression.hpp"
#include "String/LCS.hpp"

int main() {
    std::vector<std::string> x{"foo", "bar", "baz"}, y{"bar", "baz", "qux"};
    Compression<std::string> c(x, y);  // x と y を同じ番号付けにする
    assert(lcs_length(c.encode(x), c.encode(y)) == 2);  // bar, baz
}
```

## 計算量

$n \ge m$ とします。

- 時間は $O(n \lceil m/64 \rceil)$ です。$n = m = 10^5$ でおよそ $1.6 \times 10^8$ 回の語演算です。$n = m = 5 \times 10^5$ では $4 \times 10^9$ 回程度になるので、制限時間を見て判断してください。
- 文字列と、最大値と最小値の差が 256 未満の整数列は、記号ごとの表を引くだけです。値の範囲が広い整数列は、短い列の各値を `std::map` で管理するので、追加で $O(m \log m + n \log m)$ かかります。
- 先に共通の接頭辞と接尾辞を取り除きます。ほとんど同じ列どうしなら残りの部分だけが DP の対象です。
- `lcs_indices` と `longest_common_subsequence` は Hirschberg 法で復元します。DP 表は持ちません。時間は $O(nm/64 + (n+m)\log(n+1))$ です。値の範囲が広い整数列では、各再帰層にさらに $O((n+m)\log(m+1))$ かかります。復元が長さだけを求める場合の一定倍で収まるという保証はありません。
- 追加メモリは、長さだけなら $O(m)$ 語です。復元の作業領域は再帰を含めて $O(m + \log(n+1))$ で、これに加えて出力の分が必要です。

## 補足

- LCS は編集距離の「置換なし」版です。挿入・削除だけで一方を他方に変える最小回数は $n + m - 2 \cdot \mathrm{LCS}$ です。
- 一方の列に同じ値が現れない（順列など）場合は、位置に写して [LIS](https://mkr33m.github.io/mkreem_library/Algorithm/LIS.hpp.html) に帰着でき、$O((n+m) \log (n+m))$ になります。この帰着は自分で書く必要があります。
- 3 本以上の列の LCS は扱えません。
