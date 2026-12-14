---
title: BinaryMatrix
documentation_of: //Math/BinaryMatrix.hpp
---

$\mathbb{F}_2$ 上で行列積、累乗、階数、逆行列、連立一次方程式などを求めます。加算が XOR なので、経路数の偶奇やスイッチの反転に使えます。経路が存在するかを調べる場合は `Matrix<BoolOps>` を選びます。

## 使用例

```cpp
#include "Math/BinaryMatrix.hpp"
#include <cassert>

int main() {
    BinaryMatrix a({"110", "011"});
    auto s = a.solve({1, 0});
    assert(s && !s->unique() && a.rank() == 2);
    assert(s->particular == std::vector<int>({1, 0, 0}));
    assert(s->basis[0] == std::vector<int>({1, 1, 1}));
    auto b = a * a.transpose();
    assert(b == BinaryMatrix({"01", "10"}));
    assert(b.pow(2) == BinaryMatrix::identity(2));
}
```

## API

$A$ の形を $N\times M$、`Vector` を `std::vector<int>` とします。ベクトルの各要素は 0 または 1 です。

| 呼び出し | 戻り値・副作用 |
| --- | --- |
| `BinaryMatrix()`, `BinaryMatrix(n,m)` | $0\times0$、または全要素 0 の行列 |
| `BinaryMatrix(rows)` | 同じ長さの 0/1 文字列の vector を行ごとに格納 |
| `BinaryMatrix::identity(n)` | $n$ 次単位行列 |
| `rows()`, `cols()` | 行数、列数 |
| `A[i][j]`, `A(i,j)`, `get(i,j)`, `set(i,j,x)` | ビットの参照・更新、`bool` の取得、代入 |
| `A+B`, `A+=B` | 同形の行列の XOR。`+=` は左辺を更新 |
| `A*B`, `A*=B` | 行列積。`*=` は左辺を置換 |
| `A==B`, `A!=B` | 形状と内容を比較 |
| `pow(k)` | 正方行列の非負整数乗。指数 0 なら単位行列 |
| `apply(v)`, `mat_mul_vec(A,v)` | $Av$ を `Vector` で返す |
| `transpose()` | 転置行列 |
| `gaussian_elimination()`, `rref()` | 行階段形、簡約行階段形 |
| `rank()`, `det()` | 階数、正方行列の行列式を `int` で返す |
| `inv()` | 正方行列の逆行列。特異なら `std::nullopt` |
| `solve(b)` | `std::optional<LinearSolution<int>>`。解なしは `std::nullopt` |
| `kernel()`, `image()` | 核の基底、元の列から選んだ像の基底を `std::vector<Vector>` で返す |
| `in >> A`, `out << A` | 1 行 1 文字列の入出力。行列の寸法は別に与える |

$\mathbb{F}_2$ では加算も減算も XOR で、`A-B` は用意していません。`A*B` は $B$ が $M\times L$ のとき $N\times L$ で、内側の次元 $M$ が合わないと `assert` に失敗します。`apply(v)` と `solve(b)` はベクトルの最下位ビットだけを読むので、2 は 0 として扱います。`det()` は $\mathbb{F}_2$ での値なので 0 か 1 です。`fill`, `row`, `col`, `submatrix`, `trace`, `swap_rows` は未提供で、浮動小数点の `eps` もありません。負の寸法は `std::length_error` です。

解の `particular` は特解、`basis` は核の基底です。`unique()` は一意解かを返します。`solve`、逆行列、消去法はいずれも入力を保持します。添字、形状、指数の条件は [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) と共通です。文字列からの構築で不正な文字や長さがあると `std::invalid_argument`、ストリームでは `failbit` を設定します。

## 計算量と実装

$W(x)=\lceil x/64\rceil$ とします。各行を 64 ビット単位で格納し、最後のワードの余りは常に 0 です。

- 本体は $O(1+NW(M))$ ワードです。成分アクセスは $O(1)$、加算は $O(1+NW(M))$、ベクトル積は $O(1+M+N+NW(M))$ です。転置は $64\times64$ のタイルでビット群を 6 段に交換します。短辺が 32 未満なら成分ごとに転置します。
- $M\times L$ 行列との積で、左辺の 1 の数を $z$ とすると、ビット列挙は $O(1+NW(M)+(N+z)W(L))$ 時間です。大きな密行列では $b=4,8$ 列ずつ行の XOR を表にし、$O(1+\lceil M/b\rceil(2^b+N)W(L))$ 時間で計算します。大きい場合は 4 組の表を同時に参照します。累乗は行列積を $O(\log(k+1))$ 回行います。
- 階数を $r$ とすると消去は $O(1+NM+NrW(M))$ 時間が目安です。両辺が 256 以上で行幅が 4096 ワード以下なら、8 列ずつ独立な行を選んで表でまとめて消去します。表は最大 $256W(M)$ ワードです。逆行列と方程式ではそれぞれ列数 $2M$、$M+1$ の拡大行列を使います。
- 拡大後の列数は `int` に収めてください。出力する基底はビット圧縮せず、核で $M(M-r)$、像で $Nr$ 個の `int` を使います。$0\times0$ の行列式は 1 です。
