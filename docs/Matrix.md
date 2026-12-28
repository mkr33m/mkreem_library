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

## 使い分け

目的に応じて、要素の型・演算（`Ops`）と、累乗・消去法の入口を選びます。詳しい条件は後続の節にあります。

| 目的 | 使うもの | 注意 |
| --- | --- | --- |
| 整数・実数・固定法 modint（[ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) の `StaticModInt<M>`。外部 ACL の `static_modint` も可）の通常の積と累乗 | `Mat<T>` | 整数は積・途中の和が型の範囲に収まること。固定法 modint は、条件に応じて専用の積を使う |
| 最短路（最小の和）、最長路 | `Matrix<MinPlusOps>`, `Matrix<MaxPlusOps<S>>` | 加法が `min` / `max`、乗法が和。`-` と消去法は使えない |
| 到達可能性、ビット集合の遷移、ボトルネック | `BoolOps`, `OrAndOps<S>`, `MinMaxOps<S>`, `MaxMinOps<S>` | `sub` がないので `-` と消去法は使えない |
| $\mathbb{F}_2$ 上の行列 | `Matrix<XorAndOps<bool>>`（大きいときは `BinaryMatrix`） | 消去法も使える |
| $A^k$ または $A^kv$ を 1 回だけ求める | `A.pow(k)`, `A.pow_vec(k,v)` | $A^k$ 全体が不要なら `pow_vec`。選んだ二乗のべきをベクトルに作用させるだけで、結果の行列を作らない |
| 同じ $A$ で指数 $k$ が何度も変わる | [MatrixPower](https://mkr33m.github.io/mkreem_library/Math/MatrixPower.hpp.html) | 構築で $A^{2^i}$ を保存し、各問い合わせは $A^kv$ なら $O(N^2\log k)$ |
| $I+A+\dots+A^{k-1}$ | `pow_sum(k)`, `pow_and_sum(k)` | 減算も除算も使わない |
| `rank`, `det`, `inv`, `solve`, `kernel` | `Matrix` のメンバ関数（`A.rank()` など。詳細は [LinearAlgebra](https://mkr33m.github.io/mkreem_library/Math/LinearAlgebra.hpp.html)）。同名の自由関数はない | 体の要素が必要。`double`、素数法の固定法 modint（`StaticModInt<M>` など）、動的法 modint（素数法のとき）、`XorAndOps<bool>` を使う。整数型は不可 |
| 次元が小さく固定、または非零項が少ない | [StaticMatrix](https://mkr33m.github.io/mkreem_library/Math/StaticMatrix.hpp.html)、[SparseMatrix](https://mkr33m.github.io/mkreem_library/Math/SparseMatrix.hpp.html) | 積の高速化の条件は [MatrixProduct](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html) |

## 基本操作

`Mat<T>` は `Matrix<AddMulOps<T>>` の別名です。以下では `T = Ops::T`、`Vector = std::vector<T>`、$A$ の大きさを $N\times M$ とします。

| 呼び出し | 結果・更新内容 | 時間 |
| --- | --- | --- |
| `Matrix()`, `Matrix(n,m)`, `Matrix(n,m,x)` | 空行列、零行列、全要素が `x` の行列。負の寸法は `std::length_error` | $O(1+NM)$ |
| `Matrix(a)` | 二次元 vector または二重の初期化リストをコピー | $O(1+N+NM)$ |
| `Matrix::identity(n)` | 単位行列 | $O(1+n^2)$ |
| `rows()`, `cols()` | 行数、列数を `int` で返す | $O(1)$ |
| `A[i][j]`, `A(i,j)` | 成分の読み書き。行の長さは変更できない | $O(1)$ |
| `get(i,j)`, `set(i,j,x)` | 値を取得、または `x` に更新 | $O(1)$ |
| `fill(x)` | 全成分を `x` に更新 | $O(1+NM)$ |
| `row(i)`, `col(j)` | 行、列を `Vector` にコピー | $O(1+M)$、$O(1+N)$ |
| `swap_rows(i,j)`, `swap_cols(i,j)` | 指定した行同士、列同士を交換 | $O(1+M)$、$O(1+N)$ |
| `submatrix(r1,r2,c1,c2)` | 行 $[r_1,r_2)$、列 $[c_1,c_2)$ をコピー。$0\leq r_1\leq r_2\leq N$、$0\leq c_1\leq c_2\leq M$ | 高さ $h$、幅 $w$ で $O(1+h+hw)$ |
| `transpose()` | $M\times N$ の転置行列 | $O(1+N+NM)$ |
| `trace()` | 正方行列の対角和 | $O(1+N)$ |
| `A+B`, `A-B`, `A+=B`, `A-=B` | 同形の和・差。複合代入は左辺を更新して参照を返す | $O(1+NM)$ |
| `A==B`, `A!=B` | 形状と要素の完全一致、不一致 | $O(1+NM)$ |
| `A*B`, `A*=B` | $B$ が $M\times L$ のとき $AB$。$c_{ij}=\bigoplus_{k=0}^{M-1} a_{ik}\otimes b_{kj}$ を $k$ の昇順で計算する。$M=0$ なら $N\times L$ の零行列。複合代入は左辺を置換 | $O(1+NL+NML)$ |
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

時間は $O(1+N^2+N^3\log(k+1))$、追加空間は $O(1+N^2)$ です。`pow`、`^`、`^=` は、`Ops` が `AddMulOps<StaticModInt<mod>>`（[ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html)）や、`Math/detail/modint_traits.hpp` の固定法 modint の条件を満たす外部型（外部 ACL の `static_modint` を含む）の `AddMulOps` と一致し、$8\leq N\leq 1024$、$k\geq 65536$ のとき、幅 1〜4 の窓を比較します。要素型が同じでも独自の `Ops` は対象外です。窓幅 $w$ では指数を上位から最大 $w$ ビットずつ読み、必要な奇数乗を先に作ります。事前計算を含めて、幅 1（通常の二分累乗）より積の回数が減る場合だけ幅 2 以上に切り替えます。事前計算の奇数乗の保存に最大 8 個程度の $N\times N$ 行列を使います。結果は同じで、それ以外の型・次数・指数では通常の二分累乗です。`pow_vec`、`pow_sum`、`pow_and_sum` と [MatrixPower](https://mkr33m.github.io/mkreem_library/Math/MatrixPower.hpp.html) の二分累乗は従来どおりです。$S_{2t}=S_t+A^tS_t$ と $S_{2t+1}=S_{2t}+A^{2t}$ を使うため、減算も除算も不要です。`pow` 系は 64 ビット以下の整数型に対応します。従来の `^`, `^=` は `long long` を受け取ります。負の指数は `std::invalid_argument` です。`^` は `+` や `*` より優先順位が低いので、`(A ^ k) * B` のように括弧で囲みます。非正方行列は呼び出し側で避けてください。

## 線形代数と型の選択

[LinearAlgebra](https://mkr33m.github.io/mkreem_library/Math/LinearAlgebra.hpp.html) に `gaussian_elimination()`, `rref()`, `rank()`, `det()`, `inv()`, `solve(b)`, `kernel()`, `image()` の使用例とピボットの仕様があります。これらは体上で使います。整数行列での切り捨て除算は許していません。

- [Ops](https://mkr33m.github.io/mkreem_library/Others/Ops.hpp.html) で半環を指定します。行列積、`apply`、`pow_vec` は `zero`, `add`, `mul` だけで使えます。`identity`、`pow`、`pow_sum`、`pow_and_sum` は、乗法の両側単位元 `one` も必要です。加法は結合的かつ可換、乗法は結合的、`zero` は加法の単位元かつ乗法の零元、乗法は加法に分配するものとします。乗法の可換性は不要で、積では $a_{ik}\otimes b_{kj}$ の左右の順序を保ちます。差 `-`, `-=` には `Ops::sub`、`==` と `!=` には要素の `==` が必要です。`bool` の可変要素は `std::vector<bool>` のプロキシです。
- 型ごとの目安です。`AddMulOps<整数型>` は積・途中の和が型の範囲に収まることが条件で、消去法は使えません。`AddMulOps<double>` は体として扱い、消去法には `eps` があります。素数法の固定法 modint（自前の `StaticModInt<M>`、および `modint_traits.hpp` の条件を満たす外部型。外部 ACL の `static_modint` も含む）は体で、積と消去法に専用の経路があります。動的法 modint（自前の `DynamicModInt<Id>`・`ModInt`、条件を満たす外部型。外部 ACL の `dynamic_modint` も含む）は専用の積を使わず通常の積です。消去法では、法が素数でなければ `std::domain_error` です。`MinPlusOps`, `MaxPlusOps` は `sub` がなく、`-` や消去法は使えません。有限値の和が範囲を超えると `Ops::mul` が `std::overflow_error` を投げます。$\mathbb{F}_2$ は `XorAndOps<bool>` で表せますが、大きな行列では、ビットパックで保持する [BinaryMatrix](https://mkr33m.github.io/mkreem_library/Math/BinaryMatrix.hpp.html) を使います。
- [MatrixProduct](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html) は型と密度による高速化を説明します。小さい固定次元は [StaticMatrix](https://mkr33m.github.io/mkreem_library/Math/StaticMatrix.hpp.html)、非零項だけを保存する場合は [SparseMatrix](https://mkr33m.github.io/mkreem_library/Math/SparseMatrix.hpp.html) を使えます。
- 寸法は非負の `int`、添字は 0 始まりです。空の行リストは $0\times0$、寸法指定なら $0\times M$ や $N\times0$ も区別します。不揃いの行は `std::invalid_argument` です。添字、形、ベクトル長の条件は呼び出し側で満たしてください。`assert` で検査するだけなので、`NDEBUG` ではこの検査が消え、前提に反すると未定義動作になり得ます。$N\times0$ と $0\times M$ は `==` で別の行列として扱います。
- 通常の整数演算では積・途中の和も型の範囲内に収めます。浮動小数点は有限な値を使い、丸め誤差に注意してください。`in >> A` は、自前の modint も条件を満たす外部の modint も `long long` として読んでから要素を構築し、`out << A` は `val()` を出力します。自前の modint を使うときは `Math/ModInt.hpp` を自分でインクルードしてください（`Math/Matrix.hpp` は `ModInt.hpp` を読み込みません）。行列本体は $O(1+NM)$ 空間です。

## アフィン変換

同次座標 $(x,y,1)^\mathsf{T}$ に左から掛ける $3\times3$ 行列を返します。積は右の変換から適用されます。既定型は `int`、生成は時間・空間とも $O(1)$ です。

| 関数 | 変換後の座標 |
| --- | --- |
| `shift(dx,dy)` | $(x+dx,y+dy)$ |
| `rot_cw<T>()`, `rot_ccw<T>()` | 時計回り $(y,-x)$、反時計回り $(-y,x)$ |
| `reflect_x_eq(p)`, `reflect_y_eq(p)` | $(2p-x,y)$、$(x,2p-y)$ |
