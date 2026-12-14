---
title: MatrixProduct
documentation_of: //Math/MatrixProduct.hpp
---

[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) の積で自動的に使う内部処理です。呼び出し側は `A * B` を使います。法をコンパイル時に決められるときは ACL の `static_modint` を指定すると、一括加算と遅延剰余を利用できます。

## 使用例

```cpp
#include "Math/Matrix.hpp"
#include <atcoder/modint>
#include <cassert>

int main() {
    using mint = atcoder::modint1000000007;
    Mat<mint> a(32, 64, -1), b(64, 24, -1);
    auto c = a * b;
    assert(c.rows() == 32 && c.cols() == 24);
    assert(c(0, 0).val() == 64);
}
```

## 選択される処理

| 条件 | `A * B` の計算方法 |
| --- | --- |
| 独自の半環 | 行、内側の添字、列の順。右辺の行を連続して読む。大きな右辺は内側の添字を分割 |
| 等値比較が可能で左辺の零が多い | 左辺が 128 要素以上のとき 64 個を標本とし、零が 16 個以上なら、零元と一致する項を省略。`AddMulOps<static_modint>` だけは 48 個以上が条件で、選ばれると下の 2 行より先に疎な専用経路を使う |
| `AddMulOps` と ACL の `static_modint` | $M\geq8$ で 64 ビットに積和を蓄積。$N\geq16$, $L\geq8$ で AVX2 が使えれば 4 行 8 列を同時処理 |
| `AddMulOps` と `int`, `unsigned`, `float`, `double` | $N\geq24$, $M,L\geq16$ で AVX2 と FMA が使えれば、右辺を並べ替えて 6 行と 2 ベクトル分の列を一括処理 |

零を省く経路は標本で選ばれたときだけ使い、零元が加法の単位元かつ乗法の零元であることを前提にします。浮動小数点では有限値だけを扱ってください。無限大や NaN は利用条件外で、どの経路で結果が何になるかは保証しません。零の省略や FMA の有無で、丸め誤差を含む結果が変わることがあります。`dynamic_modint` は固定法の高速化の対象外で、汎用の経路を使います。

SIMD 版は x86-64 の GCC・Clang で CPU 機能を実行時に調べます。他の環境でも通常のループを使えます。FMA の丸めは積と和を別々に計算した場合から変わることがあります。汎用の経路で左辺と右辺を入れ替えることはありません。

## 剰余の安全性

法 $p$ は正の `int` です。$H=2^{63}$、$D=\lfloor H/p\rfloor p$ とし、区間長は $\min(256,\lfloor D/\max(1,(p-1)^2)\rfloor)$ にします。区間開始時の値が $H$ 未満なら、各積は高々 $(p-1)^2$ なので、加算後も $H+D\leq 2^{64}$ 未満です。値が $H$ 以上のときだけ $D$ を引くと、合同なまま再び $H$ 未満になります。最後にだけ法で割った余りを求めます。

998244353 と 1000000007 では 9 項、2147483647 では 2 項ずつ加算します。法 1 の成分は常に 0 です。消去法でも正規化済みのピボット行と係数が $p$ 未満なので同じ上界を使えます。

## 計算量

$N\times M$ と $M\times L$ の積は最悪 $O(1+NL+NML)$ 時間です。結果は $O(1+NL)$、パネルや積和の一時領域は $O(1+M+L)$ 空間です。疎な左辺の非零項が $z$ 個なら零を省く経路は $O(1+NM+NL+zL)$ 時間です。入力自体を小さくするには [SparseMatrix](https://mkr33m.github.io/mkreem_library/Math/SparseMatrix.hpp.html) を使います。

[測定条件・比較結果](https://github.com/mkr33m/mkreem_library/blob/main/benchmarks/matrix.md)
