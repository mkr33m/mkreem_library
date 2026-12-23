---
title: XorBasis
documentation_of: //Math/XorBasis.hpp
---

## 概要

非負整数の集合に対する XOR 線形基底（$\mathbb{F}_2$ 上のビットベクトルの基底）です。追加した数の部分集合の XOR で作れる値の集まり（以下、張る空間）について、ある値が作れるか、`x` と XOR した値の最大・最小、小さい方から $k$ 番目を求めます。値の追加だけができ、削除はできません。

空の部分集合の XOR は $0$ とみなすので、$0$ は常に作れます。基底の階数を $r$ とすると、作れる値は重複を除いてちょうど $2^r$ 個です。

使う場面は、次の問いで選びます。

| 知りたいこと | 使うもの |
| --- | --- |
| 部分集合の XOR で作れるか、最大値、最小値、$k$ 番目 | この `XorBasis` |
| 値を追加・削除しながら、ある値との XOR が最大・最小となる**要素**を探す | [BinaryTrie](https://mkr33m.github.io/mkreem_library/DataStructure/BinaryTrie.hpp.html) |
| 連立一次方程式、行列の階数や逆行列（$\mathbb{F}_2$） | [BinaryMatrix](https://mkr33m.github.io/mkreem_library/Math/BinaryMatrix.hpp.html) |

C++17 以降で使え、GCC または Clang の組み込み関数（`__builtin_ctzll` など）を使います。

## 使用例

```cpp
#include <iostream>
#include "Math/XorBasis.hpp"

int main() {
    XorBasis<> b;                              // unsigned long long の 64 bit
    std::cout << b.insert(5) << '\n';          // 1（独立なので追加）
    std::cout << b.insert(3) << '\n';          // 1
    std::cout << b.insert(6) << '\n';          // 0（6 = 5 ^ 3 なので追加されない）
    std::cout << b.rank() << '\n';             // 2

    // 張る空間は {0, 3, 5, 6}
    std::cout << b.contains(6) << ' ' << b.contains(4) << '\n';  // 1 0
    std::cout << b.max_xor() << '\n';          // 6
    for (int k = 0; k < 4; ++k) std::cout << b.kth_smallest(k) << (k < 3 ? ' ' : '\n');  // 0 3 5 6

    // x = 1 と XOR した値の集合は {1, 2, 4, 7}
    std::cout << b.min_xor(1) << ' ' << b.max_xor(1) << '\n';  // 1 7
    std::cout << b.kth_smallest(1, 1) << '\n'; // 2
}
```

数列から基底を作り、基底そのものを見ることもできます。

```cpp
#include <iostream>
#include <vector>
#include "Math/XorBasis.hpp"

int main() {
    XorBasis<int, 30> c(std::vector<int>{12, 5, 10});  // 2^30 未満（30 bit 以下）の値だけを入れる
    // 張る空間は {0, 3, 5, 6, 9, 10, 12, 15}
    std::cout << c.rank() << '\n';             // 3
    std::cout << c.max_xor() << '\n';          // 15
    std::cout << c.max_xor(8) << ' ' << c.min_xor(8) << '\n';  // 14 1
    std::cout << c.kth_smallest(5) << '\n';    // 10
    for (int v : c.basis()) std::cout << v << ' ';             // 3 5 9
    std::cout << '\n';
}
```

## 操作早見表

$B$ は `Bits`（値のビット数）、$r$ は階数です。時間は 64 bit ワード操作の回数です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `XorBasis()` | 空の基底（階数 $0$） | $O(B)$ |
| `XorBasis(a)` | 数列 `a`（長さ $n$）の全要素を `insert` する | $O(nB)$ |
| `rank()` / `empty()` | 階数 / 階数が $0$ か | $O(1)$ |
| `clear()` | 空にする | $O(1)$ |
| `insert(v)` | 独立なら基底に加えて真、既に作れるなら偽 | $O(B)$ |
| `contains(x)` | `x` が作れるか | $O(r)$ |
| `min_xor(x)` | 作れる値 $s$ に対する $x\oplus s$ の最小（既定の `x` は $0$） | $O(r)$ |
| `max_xor(x)` | 同じ最大 | $O(r)$ |
| `kth_smallest(k, x)` | 値 $x\oplus s$ を重複なく昇順に並べた $k$ 番目（$0$ 始まり） | $O(r)$ |
| `basis()` | 基底の各行を、最上位ビットの小さい順に返す | $O(r)$ |
| `merge(other)` | `other` の基底を全て `insert` する | $O(r_{\text{other}}B)$ |

## 仕様

```cpp
template <class T = unsigned long long, int Bits = std::numeric_limits<T>::digits>
class XorBasis;
```

- `T` は 64 bit 以下の整数型（`bool` 以外）、`Bits` は $1\le\text{Bits}\le$ `T` の値ビット数（`std::numeric_limits<T>::digits`）です。`static_assert` で検査します。
- 扱える値は $0\le v<2^{\text{Bits}}$ です。範囲外の値（符号付き型の負数を含む）は、`insert`、`min_xor`、`max_xor`、`kth_smallest` では `assert` に失敗します。`contains` は範囲外なら偽を返します。
- 空間は $O(B)$ です。

### 操作

```cpp
XorBasis() = default;
explicit XorBasis(const std::vector<T>& a);
int rank() const;
bool empty() const;
void clear();
bool insert(T value);
bool contains(T x) const;
T min_xor(T x = 0) const;
T max_xor(T x = 0) const;
T kth_smallest(std::uint64_t k, T x = 0) const;
std::vector<T> basis() const;
void merge(const XorBasis& other);
```

- `insert` は、`value` が既に張る空間にあるとき（$0$ を含む）は何もせず偽を返し、新しい方向なら基底に加えて真を返します。階数が `Bits` に達した後は、常に偽です。
- `min_xor(x)` は、作れる値 $s$（$s=0$ を含む）に対する $x\oplus s$ の最小値です。基底が空なら `x` そのものです。階数が `Bits` に達していれば $0$ です。
- `max_xor(x)` は同じ最大値です。基底が空なら `x`、階数が `Bits` に達していれば $2^{\text{Bits}}-1$ です。
- `contains(x)` は、`x` が作れる（$0$ も真）かを返します。
- `kth_smallest(k, x)` は、各部分集合の XOR 値 $s$ と $x$ の XOR で得られる値の集合を重複なく昇順にしたときの $k$ 番目を返します（$k=0$ が最小）。$k$ は $0\le k<2^r$ で、`assert` で検査します（$r=64$ のときは検査しません）。`x` の既定値 $0$ では、$k=0$ が空集合に対応する $0$ で、$k=1$ が $0$ でない最小値です。基底が空なら、`kth_smallest(0, x)` は `x` です。
- `basis()` は階数 $r$ 個の値を、最上位ビットの昇順に返します。各行の最上位ビットの列は、他の全ての行で $0$ です（簡約階段形）。そのため、同じ空間を張る数列なら、挿入順によらず同じ `basis()` になります。
- `merge(other)` は `other.basis()` の各行を `insert` します。同じ型の `XorBasis` だけを渡せます。`merge` で自分自身を渡しても結果は変わりません。
- `clear()` は階数を $0$ に戻します。

## 空集合と部分集合の扱い

`min_xor()`、`kth_smallest(0)` などの結果には、空の部分集合の XOR である $0$ が含まれます。問題が「空でない部分集合」に限るときは、次のように読み替えます。以下は、挿入した元の列が 1 個以上あることを前提にします（元の列が空なら、空でない部分集合がありません）。

- 最大値は `max_xor()` のままです。最大値が $0$ より大きければ、それを作る部分集合は必ず空ではありません。
- 最小値は、挿入した要素数が `rank()` より多ければ $0$ です（独立でない要素があり、空でない部分集合で $0$ を作れます）。挿入した要素数と `rank()` が等しければ、$0$ は作れないので、`kth_smallest(1)`（$0$ でない最小値）が答えです。挿入の成否は `insert` の戻り値でも分かります。
- 作れる異なる値の個数は、空集合を含めて $2^r$ 個です。空でない部分集合に限ると、$0$ を作れるなら $2^r$ 個、作れないなら $2^r-1$ 個です。

## 計算量と前提

- `insert` と問い合わせの時間は、階数 $r$（高々 $B$）に比例します。
- 値の追加だけができます。削除が必要なら、基底をコピーして状態を保存し、戻したい時点のコピーに戻します。
- 型 `T` が `int` のような符号付き型でも、値は非負で `Bits` ビットに収まる必要があります。`XorBasis<int>` の既定の `Bits` は $31$ です。
- 範囲の検査は `assert` で、`NDEBUG` では行いません。

## Verify

- 作れる値の昇順の列挙: AtCoder Beginner Contest 283 G（`tests/verify/strings_basis/abc283_g.test.cpp`。`kth_smallest(k - 1)` を $L\le k\le R$ で出力します）
- 回帰: `tests/strings_basis.cpp`（階数 $64$ の基底と、9 bit の基底を作れる値の集合の直接の列挙と比較。`insert` の成否、`contains`、`min_xor`、`max_xor`、`kth_smallest`、`merge`、`basis` を検査します）
