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
| `in >> A`, `out << A` | 1 行 1 文字列の入出力。行列の寸法は別に与える。出力は行を `\n` で区切り、末尾に改行は付けない |

$\mathbb{F}_2$ では加算も減算も XOR で、`A-B` は用意していません。`A*B` は $B$ が $M\times L$ のとき $N\times L$ で、内側の次元 $M$ が合わないと `assert` に失敗します。`apply(v)` と `solve(b)` はベクトルの最下位ビットだけを読むので、2 は 0 として扱います。`det()` は $\mathbb{F}_2$ での値なので 0 か 1 です。`fill`, `row`, `col`, `submatrix`, `trace`, `swap_rows` は未提供で、浮動小数点の `eps` もありません。負の寸法は `std::length_error` です。

解の `particular` は特解、`basis` は核の基底です。`unique()` は一意解かを返します。`solve`、逆行列、消去法はいずれも入力を保持します。添字、形状、指数の条件は [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) と共通です。文字列からの構築で不正な文字や長さがあると `std::invalid_argument`、ストリームでは `failbit` を設定します。`in >> A` は空白区切りで 1 行ずつ読み、失敗した行は `A` を更新しません。それ以前の行は読めた時点で更新されます。$N=0$ または $M=0$ の行列は何も読みません。

## 計算量と実装

$W(x)=\lceil x/64\rceil$ とします。各行を 64 ビット単位で格納し、最後のワードの余りは常に 0 です。

- 本体は $O(1+NW(M))$ ワードです。成分アクセスは $O(1)$、加算は $O(1+NW(M))$、ベクトル積は $O(1+M+N+NW(M))$ です。転置は $64\times64$ のタイルでビット群を 6 段に交換します。短辺が 32 未満なら成分ごとに転置します。
- $M\times L$ 行列との積で、左辺の 1 の数を $z$ とすると、ビット列挙は $O(1+NW(M)+(N+z)W(L))$ 時間です。$N\ge128$、$M\ge64$、$W(L)\le4096$ のとき、左辺から 64 ワードを散らして取り、1 の数の合計が 800 以上なら密とみなして M4RM に切り替えます。M4RM は $b$ 列ずつ右辺の行の XOR を表にし、$O(1+\lceil M/b\rceil(2^b+N)W(L))$ 時間です。$b=8$ ($N\ge768$)、$b=4$ (それ未満) で、表は $2^bW(L)$ ワードです。
- M4RM を選び、$N\ge768$ かつ $W(L)\le128$ なら、$b=8$ の表 4 枚（計 32 列分）を同時に参照して 1 回の XOR で結果の行を更新します。完全な 32 列分については、結果の行の読み書きが 4 回から 1 回になります。端数の 32 列未満は表 1 枚で最大 8 列ずつ処理するので、この削減はありません（$N<768$ または $W(L)>128$ のときは 32 列分の同時処理自体を行いません）。M4RM を選ばない場合は左辺の 1 のビットごとに右辺の行を XOR します。累乗は行列積を $O(\log(k+1))$ 回行います。
- 階数を $r$ とすると消去は $O(1+NM+NrW(M))$ 時間が目安です。行数と消去する列数がともに 256 以上、行幅が 4096 ワード以下なら M4RI で処理します。パネルごとに、その幅の列だけを見て独立な行を選び、小さなブロックを簡約してから表で全行をまとめて消去します。パネル幅は 8 列で、表は $256W$ ワードです。行数 768 以上かつ行幅 128 ワード以下ならパネル幅 32 列（8 ビットの表 4 枚、$1024W$ ワード）を使い、端数の 32 列未満は 8 列ずつ処理します。逆行列と方程式ではそれぞれ列数 $2M$、$M+1$ の拡大行列を使うので、$W$ は拡大後の幅です。
- 32 列パネルと M4RM は同じ XOR 処理（4 つの表の行をまとめて更新先の行に XOR する）を共有します。x86-64 の GCC / Clang では実行時に AVX2 の有無を判定し、使えなければワード単位の通常の XOR にします。結果は変わりません。
- 文字列の構築と入出力も AVX2 があれば 64 桁（1 ワード）ずつ変換します。入力は 64 桁ごとに `0`/`1` 以外を検査し、端数の 64 桁未満はビットごとに処理します。出力は $M\ge64$ の行で使います。
- 拡大後の列数は `int` に収めてください。出力する基底はビット圧縮せず、核で $M(M-r)$、像で $Nr$ 個の `int` を使います。$0\times0$ の行列式は 1 です。
