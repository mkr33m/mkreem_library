---
title: KMPAutomaton
documentation_of: //String/KMPAutomaton.hpp
---

## 概要

パターン $P$（長さ $m$）に対する KMP オートマトンを、遷移表として持ちます。状態は「今の末尾に一致する $P$ の最長の接頭辞の長さ」です。状態 $0$ が初期状態、状態 $m$ が完全一致（受理）で、1 文字の遷移は $O(1)$ です。状態を DP の添字にしたり、パターンを含まない列を数えたりするのに使います。

文字は固定の範囲 $[\mathrm{Base},\mathrm{Base}+\Sigma)$ の整数です。

| 状況 | 使うもの |
| --- | --- |
| 本文を流して、一致の個数や位置だけ欲しい | [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `KMP`（`count`、`find_all`、`matcher()`）。空間は $O(m)$ で、文字種の制限がない |
| 状態を DP の添字にする。パターンを含まない長さ $L$ の列を数える。遷移を行列にして累乗する | `KMPAutomaton` |
| 複数のパターン | [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) |

`#include "String/KMPAutomaton.hpp"` で使えます。コンストラクタは [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `MP` と同じ列（文字列、整数列、組み込み配列）を受け取ります。型引数の推論はないので、`KMPAutomaton<26, 'A'> aut("ABC");` のように `Sigma` と `Base` を書きます。

## 使用例

### 遷移と一致

`aba` の状態は、$0$（空）、$1$（`a`）、$2$（`ab`）、$3$（`aba`、完全一致）です。

```cpp
#include <iostream>
#include <string>
#include "String/KMPAutomaton.hpp"

int main() {
    KMPAutomaton<2, 'a'> aut("aba");        // 文字は 'a' と 'b'。状態 0..3
    int state = 0, matches = 0;
    for (char c : std::string("ababa")) {
        state = aut.step(state, c);
        matches += aut.is_accept(state);
    }
    std::cout << aut.size() << ' ' << matches << '\n';
    std::cout << aut.step(3, 'b') << ' ' << aut.to(3, 1) << ' ' << aut.step(0, 'z') << '\n';
}
```

結果です。

```text
4 2
2 2 0
```

`ababa` で `aba` は重なって $2$ 回現れます。遷移表は次のとおりです（`to(state, index)` の `index` は、`a` が $0$、`b` が $1$）。

| 状態 | `a` | `b` |
| --- | --- | --- |
| 0 | 1 | 0 |
| 1 | 1 | 2 |
| 2 | 3 | 0 |
| 3 | 1 | 2 |

### パターンを含まない列の個数

`transition_matrix()` は、行が遷移元、列が遷移先の行列です。`a[v][u]` は、状態 $v$ から状態 $u$ へ進む文字の個数です。既定では受理状態を除くので、パターンを一度も完成させない遷移だけが残ります。状態 $0$ から $L$ 歩の遷移の総数が、パターンを含まない長さ $L$ の列の個数です。

```cpp
#include <iostream>
#include <numeric>
#include <vector>
#include "String/KMPAutomaton.hpp"

int main() {
    KMPAutomaton<2, 'a'> aut("aba");
    const auto a = aut.transition_matrix();      // 3x3。行が遷移元、列が遷移先
    for (const auto& row : a) std::cout << row[0] << ' ' << row[1] << ' ' << row[2] << '\n';

    std::vector<long long> dp(a.size());
    dp[0] = 1;                                   // 長さ 0 の列は状態 0
    for (int len = 1; len <= 4; ++len) {
        std::vector<long long> next(a.size());
        for (std::size_t v = 0; v < a.size(); ++v)
            for (std::size_t u = 0; u < a.size(); ++u) next[u] += dp[v] * a[v][u];
        dp = next;
        std::cout << len << ": " << std::accumulate(dp.begin(), dp.end(), 0LL) << '\n';
    }
}
```

結果です。

```text
1 1 0
0 1 1
1 0 0
1: 2
2: 4
3: 7
4: 12
```

長さ $3$ の `a`/`b` の列 $8$ 個のうち、`aba` を含むのは `aba` の $1$ 個なので $7$ 個です。長さ $4$ では $16-4=12$ 個です（`abaa`、`abab`、`aaba`、`baba` が `aba` を含みます）。

$L$ が大きいときは、[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) の `Mat<T> a(aut.transition_matrix<T>())` に渡して累乗できます。長さ $L$ の列の個数は `a.pow(L).row(0)` の総和です。[AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) の `transition_matrix` と同じ形です。

## API

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `KMPAutomaton<Sigma, Base>(pattern)` | `pattern` の遷移表を作る。要素が $[\mathrm{Base},\mathrm{Base}+\Sigma)$ の外なら `std::out_of_range` | $O((m+1)\Sigma)$ |
| `size()` | 状態数 $m+1$（パターンの長さではない） | $O(1)$ |
| `is_accept(state)` | `state == size() - 1`。完全一致の状態か | $O(1)$ |
| `to(state, index)` | 文字番号 `index`（$0\le$ `index` $<\Sigma$）で進んだ状態 | $O(1)$ |
| `step(state, x)` | 元の文字 `x` で進んだ状態。範囲外の文字は状態 $0$ | $O(1)$ |
| `transition_matrix<T = long long>(avoid = true)` | 遷移の本数を数えた行列 | $O(m^2+m\Sigma)$ |

`Sigma` は正の整数です。状態 $v$ は $0\le v<$ `size()` です。

## step と to の違い

| | `to(state, index)` | `step(state, x)` |
| --- | --- | --- |
| 文字の渡し方 | 変換済みの文字番号 `index`（$x-\mathrm{Base}$） | 元の文字 `x`（`char` や整数） |
| 範囲外の文字 | `assert` だけ。`NDEBUG` では未定義動作 | 状態 $0$ に戻る |
| 向く場面 | $\Sigma$ 個の文字を番号で回す DP | 文字列や数列をそのまま流す |

`Base` が $0$ 以上のとき、`char` は符号なしバイト（$0$〜$255$）として扱うので、`KMPAutomaton<256>` は任意のバイト列を扱えます。`Base` が負のときは入力の型の値をそのまま使い、符号なし整数の $2^{31}$ 以上の値は範囲外です。

## 完全一致後の遷移

受理状態 $m$ にも遷移の行があります。$m\ge1$ のとき、その行は長さ $m$ の失敗先（最長の真の境界の長さ）の行と同じです。そのため、一致した直後に状態を $0$ へ戻す必要はなく、重なった一致を続けて数えられます。上の表では、状態 $3$ の行は状態 $1$ の行と同じです。`aba` の完成直後に `b` を読むと状態 $2$ に進み、次の `a` でもう一度状態 $3$ に着きます。

同じ文字の繰り返し（`aaa` など）では、長さ $i$ の失敗先が $i-1$ なので、状態 $i$ の行は、同じ構築中に更新済みの状態 $i-1$ の行から作られます。この場合も受理状態 $m$ は、文字 `a` で状態 $m$ のままです。

空パターン（$m=0$）だけは例外で、受理状態が状態 $0$ です。複製元がないので、行はゼロ初期化のまま、どの文字でも状態 $0$ へ進みます。

[MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `KMP::step` との違いは次のとおりです。

| | `KMP::step` | `KMPAutomaton::step` |
| --- | --- | --- |
| 空間 | $O(m)$ | $O((m+1)\Sigma)$ |
| 文字種 | `==` で比較できれば何でもよい | 固定の整数の範囲 |
| 時間 | 連続して呼ぶと償却 $O(1)$。単発の最悪は $O(m)$ | 常に $O(1)$ |
| 遷移表を取り出す | できない | `to`、`transition_matrix` |

## transition_matrix

`a[v][u]` は、状態 $v$ から文字 $\Sigma$ 種類のうちいくつで状態 $u$ へ進むかを数えます。`T` は `T(0)`、`T(1)`、`+=` が使える型です。

| `avoid` | 大きさ | 内容 |
| --- | --- | --- |
| `true`（既定） | $m\times m$ | 受理状態を除く。受理状態へ進む遷移も数えない。パターンを含まない列を数える用途 |
| `false` | $(m+1)\times(m+1)$ | 受理状態を含め、すべての遷移を数える |

`aba` で `avoid = false` にすると $4\times4$ になり、受理状態の行は状態 $1$ の行と同じ `0 1 1 0` です。

行列は $O(m^2)$ の領域を使うので、$m$ が数百程度までの場合向けです。`avoid = true` のとき、各行の総和は $\Sigma$ 以下で、受理状態へ進む遷移がある行は $\Sigma$ より小さくなります。

## 空パターン

空のパターンでは `size() == 1` で、状態 $0$ が受理状態です。`is_accept(0)` は真で、`step` も `to` も常に $0$ を返します。`transition_matrix()`（`avoid = true`）は $0\times0$ の空行列です。どの列も空のパターンを含むので、パターンを含まない列の個数は $0$ です。上の DP では `dp[0]` に触れず、答えを $0$ とします。`transition_matrix(false)` は $1\times1$ で、値は $\Sigma$ です。

## 前提と注意点

- パターンの要素が範囲外だと、コンストラクタが `std::out_of_range` を投げます。本文の範囲外の文字は、`step` が状態 $0$ を返します。
- パターンの長さが `INT_MAX` 以上だと、コンストラクタが `std::length_error` を投げます。
- `to` の `state` と `index` の範囲外は `assert` だけで検査し、`NDEBUG` では未定義動作です。
- 遷移表は $(m+1)\Sigma$ 個の `int`（約 $4(m+1)\Sigma$ バイト）です。$\Sigma$ や $m$ が大きいときは `KMP` を使います。
- `char` の符号は環境で変わりますが、`Base` が $0$ 以上のときは符号なしバイトとして扱うので、結果は変わりません。

## 計算量

構築は時間・空間とも $O((m+1)\Sigma)$ です。MP 関数の一時表は作らないので、遷移表以外の追加領域は $O(1)$ です。`step`、`to`、`is_accept` は $O(1)$ です。`transition_matrix` は $O(m^2+m\Sigma)$ の時間と $O(m^2)$ の空間を使います。

## アルゴリズム

状態 $0$ の行は、すべての遷移が状態 $0$ のゼロ初期化から始めます。$i=0,1,\dots,m-1$ の順に、次を行います。$c$ を `pattern[i]` の文字番号とします。

1. $i\ge1$ なら、長さ $i$ の失敗先 $f$ を、遷移表から $f \leftarrow \mathrm{next}[f][c]$ と進めて、長さ $i+1$ の失敗先にします。$\mathrm{next}[f][c]$ は、自分の行を上書きする前の値を読みます。$i=0$ のときは、長さ $1$ の失敗先が常に $0$ なので、$f=0$ のままです。
2. $\mathrm{next}[i][c] = i+1$ を書き込みます。
3. 状態 $f$ の行を複製して、状態 $i+1$ の行にします。

失敗先は MP 関数の表を先に作って引くのではなく、構築中の遷移表から逐次求めます。$f\le i$ なので、読む行は常に作成済みです。$f=i$ になる反復文字では、手順 2 で更新した行が複製されます。受理状態 $m$ の行は、最後の手順 3 で作られます。空パターンでは繰り返しがなく、状態 $0$ の行がそのまま受理状態の行です。

各行の複製が $O(\Sigma)$ で、行は $m+1$ 本なので、全体で $O((m+1)\Sigma)$ です。`tests/perf_KMPAutomaton.cpp` の `--parts` は、従来の MP 表を使う構築と行の構築を分けて計測するためのものです。

## Verify

- [`tests/verify/mp/abc150_b.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/abc150_b.test.cpp.html): [AtCoder ABC150 B](https://atcoder.jp/contests/abc150/tasks/abc150_b)。`KMPAutomaton<26, 'A'> aut("ABC")` で $S$ を 1 文字ずつ読み、受理状態に入った回数を出力します。

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。回帰テスト `tests/mp_tree.cpp` は、全遷移と `transition_matrix` を、定義どおりの愚直な計算と比較します。入力は、長さ $9$ までの二値列の全列挙、乱択の三値列、`Base` が負の整数列、`'\0'` や $255$ を含むバイト列、範囲外の文字です。

[`tests/perf_KMPAutomaton.cpp`](https://mkr33m.github.io/mkreem_library/tests/perf_KMPAutomaton.cpp.html) は、$\Sigma=1,2,26,256$ と長さ $0$〜$32$ のパターンで、全遷移を「接頭辞に 1 文字足した列の末尾を、長い接頭辞から順に直接照合する」愚直な計算と比較します。範囲外の文字、`Base` が負の列、長すぎる入力の `std::length_error` も確認します。引数付きで実行すると、$\Sigma=2,26,256$ のランダム、周期、単一文字のパターンで構築時間を計測できます。
