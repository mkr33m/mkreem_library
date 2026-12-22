---
title: RollbackMP
documentation_of: //String/RollbackMP.hpp
---

## 概要

[OnlineMP](https://mkr33m.github.io/mkreem_library/String/OnlineMP.hpp.html) と同じく、末尾への追加に合わせて失敗表、最長の真の border、border の個数、最小周期、反復回数を保ちます。さらに、末尾の削除 `pop_back()` と、記録した長さへの巻き戻し `rollback(mark)` ができます。木を DFS しながら「頂点に入るときに追加し、出るときに戻す」使い方や、一致した部分を消して続きから処理する問題（ABC328 D）に向きます。

文字は固定の小さな範囲 $[\mathrm{Base},\mathrm{Base}+\Sigma)$ の整数に限ります。状態ごとに $\Sigma$ 個の遷移を持つので、空間は $O(n\Sigma)$ です。

| 状況 | 使うもの |
| --- | --- |
| 追加だけ、または文字種が大きい | [OnlineMP](https://mkr33m.github.io/mkreem_library/String/OnlineMP.hpp.html)（追加は償却 $O(1)$、文字種の制限なし） |
| 末尾の削除や巻き戻しがあり、文字種が小さく固定 | `RollbackMP`（追加は $O(\Sigma)$、削除は $O(1)$） |
| 固定パターンに本文を流して一致を数える | [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `KMP::matcher()` |

`#include "String/RollbackMP.hpp"` で使えます。

```cpp
template<int Sigma, int Base = 0, class T = char>
class RollbackMP;
```

- `Sigma`: 文字種の数（正の整数）。文字 `x` は $\mathrm{Base}\le x<\mathrm{Base}+\Sigma$ の整数値です。
- `Base`: 最小の文字の値。`Base` が $0$ 以上のとき、`char` は符号なしバイト（$0$〜$255$）として扱うので、`RollbackMP<256>` は任意のバイト列を受け取れます。`Base` が負のときは入力の型の値をそのまま使い、符号なし整数の $2^{31}$ 以上の値は範囲外です。
- `T`: `value_type` になる整数型で、既定は `char` です。`push_back(x)` は引数の型のまま範囲を検査するので、通常は指定しません。

型引数の推論はないので、`RollbackMP<2, 'a'> mp;` のように `Sigma` と `Base` を書きます。

## 使用例

### 基本操作

```cpp
#include <iostream>
#include <stdexcept>
#include "String/RollbackMP.hpp"

int main() {
    RollbackMP<2, 'a'> t;               // 文字は 'a' と 'b'
    t.append("abab");
    const int mark = t.snapshot();      // 履歴上の長さ 4
    t.append("ab");                     // "ababab"
    std::cout << t.longest_border() << ' ' << t.size() << '\n';
    t.rollback(mark);                   // "abab" に戻る
    std::cout << t.longest_border() << ' ' << t.size() << '\n';
    t.pop_back();                       // "aba"
    std::cout << t.longest_border() << ' ' << t.size() << '\n';
    try {
        t.push_back('c');               // 'a' と 'b' の外
    } catch (const std::out_of_range&) {
        std::cout << "out of range\n";
    }
}
```

結果です。

```text
4 6
2 4
1 3
out of range
```

### ABC328 D: 一致を消して続ける

文字列 $S$ から、左端の `ABC` を取り除くことを、`ABC` がなくなるまで繰り返します。パターン `ABC` の後ろに、本文に現れない区切り `@` を置いて始めます。区切りがあるので、最長の真の border が $3$ になるのは、末尾が `ABC` のときだけです。そのたびに末尾の $3$ 文字を巻き戻します。`Base = '@'`、`Sigma = 4` で `@`、`A`、`B`、`C` を扱います。

```cpp
#include <iostream>
#include <string>
#include "String/RollbackMP.hpp"

int main() {
    const std::string s = "BAABCBCCABCAC";
    std::string result;
    RollbackMP<4, '@'> mp("ABC@");
    mp.reserve(int(s.size()) + 4);
    for (char c : s) {
        result.push_back(c);
        if (mp.push_back(c) == 3) {
            mp.rollback(mp.snapshot() - 3);
            result.resize(result.size() - 3);
        }
    }
    std::cout << result << '\n';
}
```

結果です。

```text
BCAC
```

## API

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `RollbackMP()` | 空の列 | $O(1)$ |
| `RollbackMP(s)` | 列 `s` を順に追加した状態で作る。範囲外の要素があれば `std::out_of_range` | $O(\lvert s\rvert\Sigma)$ |
| `push_back(x)` | 末尾に `x` を追加し、追加後の最長の真の border の長さを返す。`x` が範囲外なら `std::out_of_range` で、列は変わらない | 償却 $O(\Sigma)$。`reserve` 済みなら最悪でも $O(\Sigma)$ |
| `append(s)`、`append(first, last)` | 順に `push_back` する。途中で例外が出ても、それまでに追加した分は残る | 個数 $\times\,O(\Sigma)$ |
| `pop_back()` | 末尾を 1 つ削除する。空なら `std::out_of_range` | $O(1)$ |
| `snapshot()` | 今の長さ（`size()` と同じ値）。巻き戻しの目印になる | $O(1)$ |
| `rollback(mark)` | 長さが `mark` になるまで末尾を削除する。$0\le$ `mark` $\le$ `size()` でなければ `std::out_of_range` | 削除する要素数 |
| `clear()` | `rollback(0)`。確保した容量は残る | 削除する要素数 |
| `reserve(n)` | 長さ $n$ 分の領域を確保。$n<0$ または `INT_MAX` なら `std::length_error` | $O(n\Sigma)$ |
| `size()`、`empty()`、`fail()`、`longest_border()`、`border_count()`、`min_period()`、`repeat_count()`、`is_primitive()` | [OnlineMP](https://mkr33m.github.io/mkreem_library/String/OnlineMP.hpp.html) と同じ意味 | $O(1)$ |

## snapshot と巻き戻し

- `snapshot()` が返すのは今の長さだけで、状態のコピーではありません。`rollback(mark)` は、今の列の先頭 `mark` 要素だけを残します。
- `mark` より短い長さまで戻してから別の文字を追加すると、列が変わります。そのとき古い `mark` は、新しい列の同じ長さを指すだけです。切り捨てた枝は復元できません。今の `size()` を超える `mark` は `std::out_of_range` です。
- DFS では、頂点に入るときに `mark = snapshot()` を取り、子を処理し終えたら `rollback(mark)` します。同じ履歴の祖先にしか戻りません。

## 前提と注意点

- 文字は入力の型のまま範囲を検査します。`Base` が非負のとき、`int` の $-1$ や $\mathrm{Base}+\Sigma$ 以上の値は範囲外です。`char` は符号なしバイトとして扱います。
- 長さは `INT_MAX - 1` までです。超える追加は `std::length_error` です。
- `fail()` が返すベクター本体への参照は、追加、削除、巻き戻しの後も有効です。無効になり得るのは、その要素への参照、ポインタ、イテレータです。
- 空の列では `size() == 0`、`fail() == {-1}` で、`longest_border()`、`border_count()`、`min_period()`、`repeat_count()` は $0$、`is_primitive()` は偽です。空の列への `pop_back()` は `std::out_of_range`、`rollback(0)` と `clear()` は何もしません。
- 遷移表の大きさは $4n\Sigma$ バイト程度です。$n=10^6$、$\Sigma=26$ なら約 104 MB になるので、文字種が大きいときは使えません。
- パターンの一致を検出するには、`ABC@` のようにパターン $P$ の後へ区切りを置いて始め、続けて本文を追加し、`push_back` が $\lvert P\rvert$ を返した位置を一致の末尾とします。$P$ は空でなく、区切りは $P$ と本文のどちらにも現れない文字にします。本文に現れないだけでは足りません。$P$ が `@a`、区切りが `@`、本文が `a` のとき、列は `@a@a` となり、一致がないのに末尾で $\lvert P\rvert=2$ が返ります。

## 計算量

| 処理 | 時間 |
| --- | --- |
| 追加 | 償却 $O(\Sigma)$。`reserve(n)` 済みで長さが $n$ を超えなければ最悪でも $O(\Sigma)$ |
| `pop_back` | $O(1)$ |
| `rollback(mark)`、`clear` | 削除する要素数 |
| 問い合わせ | $O(1)$ |
| 空間 | $O(n\Sigma)$ |

失敗リンクだけを持つ実装に削除を足すと、`a` を $n$ 個積んだ状態で `b` の追加と削除を繰り返すたびに $O(n)$ かかります。遷移表を持つ `RollbackMP` は、そのような繰り返しでも 1 回の追加が $O(\Sigma)$ で済みます。

## アルゴリズム

文字 $x$ を長さ $n$ の列に追加するとき、状態 $n$ の遷移の行は、$n\ge1$ なら失敗リンク先 `fail[n]` の行の複製から、$n=0$ ならすべて $0$ の行から始め（`fail[0] = -1` には行がありません）、$x$ の列だけ $n+1$ を書き込んで作ります。書き込む前の $x$ の列の値が、新しい列の最長の真の border です。行は列の長さごとに積まれるので、末尾の削除は行を 1 つ捨てるだけです。

## Verify

- [`tests/verify/mp/abc328_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/abc328_d.test.cpp.html): [AtCoder ABC328 D](https://atcoder.jp/contests/abc328/tasks/abc328_d)。上の使用例と同じ方法で、`ABC` を見つけるたびに巻き戻します。

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。回帰テスト `tests/mp_online.cpp` は、失敗表、border の個数、最小周期、反復回数を愚直な計算と比較します。入力は、長さ $10$ までの二値列の全列挙、乱択の追加・削除・巻き戻しの列、`Base` が負の文字種、範囲外の文字による例外です。`a` を $10^5$ 個積んだ状態で `b` の追加と削除を繰り返す入力も含みます。
