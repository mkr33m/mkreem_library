---
title: Matrix
documentation_of: //Math/Matrix.hpp
---

通常の行列は `Mat<T>`、最短路やビット演算など加法・乗法を選ぶときは `Matrix<Ops>` を使います。`A.pow(k)` は行列全体、`A.pow_vec(k,v)` は列ベクトルに作用させた結果を返します。行列が同じで指数だけ異なるときは [MatrixPower](https://mkr33m.github.io/mkreem_library/Math/MatrixPower.hpp.html)、$\mathbb{F}_2$ の大きな行列には [BinaryMatrix](https://mkr33m.github.io/mkreem_library/Math/BinaryMatrix.hpp.html) が適しています。

## 使用例

```cpp
#include "Math/Matrix.hpp"
#include <cassert>

int main() {
    Mat<long long> a = { {1, 1}, {1, 0} };
    auto v = a.pow_vec(5, {1, 0});
    assert(v[0] == 8 && v[1] == 5);
    auto [p, s] = a.pow_and_sum(3);
    assert(p[0][0] == 3 && s(0, 0) == 4);  // A^3 と I + A + A^2
    auto b = a.submatrix(0, 2, 1, 2);
    assert(b.rows() == 2 && b.cols() == 1 && b.get(0, 0) == 1);
    auto point = mat_mul_vec(shift(2, -1) * rot_cw<>(), {3, 5, 1});
    assert(point == std::vector<int>({7, -4, 1}));
}
```

## 基本操作

`Mat<T>` は `Matrix<AddMulOps<T>>` の別名です。以下では `T = Ops::T`、`Vector = std::vector<T>`、$A$ の大きさを $N\times M$ とします。

| 呼び出し | 結果・更新内容 | 時間 |
| --- | --- | --- |
| `Matrix()`, `Matrix(n,m)`, `Matrix(n,m,x)` | 空行列、零行列、全要素が `x` の行列 | $O(1+NM)$ |
| `Matrix(a)` | 二次元 vector または二重の初期化リストをコピー | $O(1+N+NM)$ |
| `Matrix::identity(n)` | 単位行列 | $O(1+n^2)$ |
| `rows()`, `cols()` | 行数、列数を `int` で返す | $O(1)$ |
| `A[i][j]`, `A(i,j)` | 成分の読み書き。行の長さは変更できない | $O(1)$ |
| `get(i,j)`, `set(i,j,x)` | 値を取得、または `x` に更新 | $O(1)$ |
| `fill(x)` | 全成分を `x` に更新 | $O(1+NM)$ |
| `row(i)`, `col(j)` | 行、列を `Vector` にコピー | $O(1+M)$、$O(1+N)$ |
| `swap_rows(i,j)`, `swap_cols(i,j)` | 指定した行同士、列同士を交換 | $O(1+M)$、$O(1+N)$ |
| `submatrix(r1,r2,c1,c2)` | 行 $[r_1,r_2)$、列 $[c_1,c_2)$ をコピー | 高さ $h$、幅 $w$ で $O(1+h+hw)$ |
| `transpose()` | $M\times N$ の転置行列 | $O(1+N+NM)$ |
| `trace()` | 正方行列の対角和 | $O(1+N)$ |
| `A+B`, `A-B`, `A+=B`, `A-=B` | 同形の和・差。複合代入は左辺を更新して参照を返す | $O(1+NM)$ |
| `A==B`, `A!=B` | 形状と要素の完全一致、不一致 | $O(1+NM)$ |
| `A*B`, `A*=B` | $B$ が $M\times L$ のとき $AB$。複合代入は左辺を置換 | $O(1+NL+NML)$ |
| `A.apply(v)`, `mat_mul_vec(A,v)` | 長さ $M$ の列ベクトルから長さ $N$ の `Vector` を返す | $O(1+N+NM)$ |
| `in >> A`, `out << A` | 確保済みの形に行優先で入力。列間に空白、行間に改行を出力 | $O(1+N+NM)$ |

## 累乗と累乗和

正方行列で $S_k=\sum_{i=0}^{k-1} A^i$ とします。すべて $k=0$ を許し、$A^0=I,\ S_0=0$ です。

| 呼び出し | 戻り値 |
| --- | --- |
| `pow(k)`, `A ^ k`, `A ^= k` | $A^k$。`^=` は左辺を置換して参照を返す |
| `pow_vec(k,v)` | $A^k v$。選んだ二乗のべきだけをベクトルに作用させる |
| `pow_sum(k)` | $S_k$。最後の $A^k$ は計算しない |
| `pow_and_sum(k)` | `std::pair<Matrix,Matrix>` に $A^k,S_k$ の順で格納 |

時間は $O(1+N^2+N^3\log(k+1))$、追加空間は $O(1+N^2)$ です。$S_{2t}=S_t+A^tS_t$ と $S_{2t+1}=S_{2t}+A^{2t}$ を使うため、減算も除算も不要です。`pow` 系は 64 ビット以下の整数型に対応します。従来の `^`, `^=` は `long long` を受け取ります。負の指数は `std::invalid_argument` です。

## 線形代数と型の選択

[LinearAlgebra](https://mkr33m.github.io/mkreem_library/Math/LinearAlgebra.hpp.html) に `gaussian_elimination()`, `rref()`, `rank()`, `det()`, `inv()`, `solve(b)`, `kernel()`, `image()` の使用例とピボットの仕様があります。これらは体上で使います。整数行列での切り捨て除算は許していません。

- [Ops](https://mkr33m.github.io/mkreem_library/Others/Ops.hpp.html) で半環を指定します。積では乗法の順序を保ちます。差には `Ops::sub`、等値比較には要素の `==` が必要です。`bool` の可変要素は `std::vector<bool>` のプロキシです。
- [MatrixProduct](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html) は型と密度による高速化を説明します。小さい固定次元は [StaticMatrix](https://mkr33m.github.io/mkreem_library/Math/StaticMatrix.hpp.html)、非零項だけを保存する場合は [SparseMatrix](https://mkr33m.github.io/mkreem_library/Math/SparseMatrix.hpp.html) を使えます。
- 寸法は非負の `int`、添字は 0 始まりです。空の行リストは $0\times0$、寸法指定なら $0\times M$ や $N\times0$ も区別します。不揃いの行は `std::invalid_argument` です。添字、形、ベクトル長の条件は呼び出し側で満たしてください。
- 通常の整数演算では積・途中の和も型の範囲内に収めます。浮動小数点は有限な値を使い、丸め誤差に注意してください。ACL の modint は `long long` から入力し、`val()` を出力します。行列本体は $O(1+NM)$ 空間です。

## アフィン変換

同次座標 $(x,y,1)^\mathsf{T}$ に左から掛ける $3\times3$ 行列を返します。積は右の変換から適用されます。既定型は `int`、生成は時間・空間とも $O(1)$ です。

| 関数 | 変換後の座標 |
| --- | --- |
| `shift(dx,dy)` | $(x+dx,y+dy)$ |
| `rot_cw<T>()`, `rot_ccw<T>()` | 時計回り $(y,-x)$、反時計回り $(-y,x)$ |
| `reflect_x_eq(p)`, `reflect_y_eq(p)` | $(2p-x,y)$、$(x,2p-y)$ |
