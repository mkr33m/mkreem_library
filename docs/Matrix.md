---
title: Matrix
documentation_of: //Math/Matrix.hpp
---

## 概要

行列積、行列の累乗、行列と列ベクトルの積を求めます。通常の加算・乗算を使う場合は `Mat<T>` を選びます。行列累乗を使うと漸化式をまとめて進められます。

## 使用例

```cpp
#include "Math/Matrix.hpp"

Mat<long long> step(2, 2);
step.set(0, 0, 1);
step.set(0, 1, 1);
step.set(1, 0, 1);  // [[1, 1], [1, 0]]
auto after = mat_mul_vec(step ^ 5, std::vector<long long>{1, 0});
// after == {8, 5}。フィボナッチ数列の隣り合う項。
```

## テンプレート引数

```cpp
template <typename Ops>
struct Matrix;

template <typename T>
using Mat = Matrix<AddMulOps<T>>;
```

`Ops::T` は要素型です。通常の行列代数として用いるには、`Ops::add` と `zero()` が可換モノイド、`Ops::mul` と `one()` がモノイドをなし、乗法が加法に左右から分配され、`zero()` が乗法の両側吸収元である半環を指定します。乗法の交換法則は不要です。

## コンストラクタと操作

```cpp
Matrix();
Matrix(int N, int M);
static Matrix identity(int N);
int rows() const;
int cols() const;
void set(int i, int j, T v);
T get(int i, int j) const;
Matrix operator*(const Matrix& other) const;
Matrix& operator*=(const Matrix& other);
Matrix operator^(long long n) const;
Matrix& operator^=(long long n);
```

- `Matrix()` は $0\times0$、`Matrix(N, M)` は全成分が `zero()` の $N\times M$ 行列を作ります。$N,M\ge0$。初期化時間・空間は $O((N+1)(M+1))$ です。`identity(N)` は対角を `one()` にした $N\times N$ 行列を作り、時間・空間は $O((N+1)^2)$ です。
- `rows`, `cols` は行数、列数を返します。`set` は $0\le i<N,\ 0\le j<M$ の要素を設定し、`get` はその値を返します。いずれも $O(1)$ 時間です。
- `operator*` は $N\times M$ と $M\times K$ の行列積です。`operator*=` は左辺を結果で置き換え、左辺の参照を返します。時間は $O((N+1)(M+1)(K+1))$、結果を含む追加空間は $O((N+1)(K+1))$ です。
- `operator^` は正方行列の $n$ 乗を二分累乗法で返します。必要な指数までだけ底を平方します。$n\ge0$ で、$n=0$ の結果は単位行列です。`operator^=` は左辺を結果で置き換え、左辺の参照を返します。時間 $O((N+1)^2+(N+1)^3\log(n+1))$、追加空間 $O((N+1)^2)$ です。

## 行列と列ベクトルの積

```cpp
template <typename Ops>
std::vector<typename Ops::T> mat_mul_vec(const Matrix<Ops>& A, const std::vector<typename Ops::T>& x);
```

$A$ の列数と $\lvert x\rvert$ が同じとき $Ax$ を返します。時間 $O(1+N(M+1))$、結果を含む追加空間 $O(N+1)$ です。上記の計算量は要素演算とコピーを定数時間とします。

## アフィン変換

```cpp
template<typename T = int>
Matrix<AddMulOps<T>> shift(T dx, T dy);
template<typename T = int>
Matrix<AddMulOps<T>> rot_cw();
template<typename T = int>
Matrix<AddMulOps<T>> rot_ccw();
template<typename T = int>
Matrix<AddMulOps<T>> reflect_x_eq(T p);
template<typename T = int>
Matrix<AddMulOps<T>> reflect_y_eq(T p);
```

同次座標 $(x,y,1)^\mathsf{T}$ に左から掛ける $3\times3$ 行列を返します。`shift` は $(dx,dy)$ の平行移動、`rot_cw` と `rot_ccw` は原点まわりの時計回り・反時計回りの $90^\circ$ 回転、`reflect_x_eq` と `reflect_y_eq` はそれぞれ $x=p$、$y=p$ に関する鏡映です。すべて時間・空間 $O(1)$ です。型 `T` は各変換に必要な符号付き係数と演算結果を表現できる必要があります。
