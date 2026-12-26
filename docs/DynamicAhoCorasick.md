---
title: DynamicAhoCorasick
documentation_of: //String/DynamicAhoCorasick.hpp
---

## 概要

文字列パターンの追加と削除を繰り返しながら、本文に現れる有効なパターンの出現数を答えます。重複する文字列も別々に数えます。`add`、`erase`、`count`、`contains`、`compact` を使います。

内部では、追加したパターンの辞書と削除したパターンの辞書を、それぞれ二進カウンタ状に複数の [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) に分けて持ちます。答えは追加側の出現数の合計から削除側の合計を引いたものです。

## 使用例

```cpp
#include <iostream>
#include "String/DynamicAhoCorasick.hpp"

int main() {
    DynamicAhoCorasick<26, 'a'> dict;
    int a = dict.add("ab");  // ID 0
    dict.add("b");           // ID 1
    std::cout << dict.count("abab") << '\n';
    dict.erase(a);
    std::cout << dict.count("abab") << '\n';
    std::cout << dict.erase(a) << '\n';
    dict.compact();
    int c = dict.add("a");   // ID 2
    std::cout << c << ' ' << dict.count("abab") << '\n';
}
```

結果です。

```text
4
2
0
2 4
```

## 操作

```cpp
template<int siz, int base>
class DynamicAhoCorasick;
```

文字は `char` を `AhoCorasick<siz, base>` の既定の変換で扱います。`base` が $0$ 以上なら符号なしバイトとして $x-\mathrm{base}$ が $[0,\mathrm{siz})$ に入る必要があります。パターンと本文は `std::string_view` で渡します。パターンに範囲外の文字があると `add` が例外を投げますが、`count` と `contains` に渡す本文の範囲外の文字はどのパターンにも一致せず、そこで照合が途切れるだけで例外にはなりません。空パターンと空テキストも扱えるよう、文字列の長さには $+1$ を加えて数えます。$T$ を `add` と `erase` で処理した文字列の長さ $+1$ の合計、$\sigma=\mathrm{siz}$ とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `add(s)` | `s` を追加し、ID を返す。ID は $0$ から順に振り、削除や `compact` の後も再利用しない。範囲外の文字は `std::out_of_range`（何も追加しない）。空文字列も可 | 償却 $O(\sigma(\lvert s\rvert+1)\log(T+2))$ 程度 |
| `erase(id)` | 有効な `id` を削除して `true`。範囲外、負、削除済みは `false` で何もしない | `add` と同程度 |
| `count(s)` | 有効なパターンの出現数の合計（重複も別に数える）。`long long` | $O((\lvert s\rvert+1)\log(T+2))$ |
| `contains(s)` | `count(s) != 0` | $O((\lvert s\rvert+1)\log(T+2))$ |
| `is_active(id)` | `id` が追加済みで未削除か | $O(1)$ |
| `size()` | 有効なパターンの個数 | $O(1)$ |
| `compact()` | 削除した分の辞書と文字列を解放して再構築する。ID は変わらない | 下記 |

`compact()` の時間は、全 ID の走査と古い辞書の破棄を含めて上界 $O(T+\sigma U\log(U+2))$ です。ここでは $T$ を呼ぶまでに `add` と `erase` で処理した長さ $+1$ の合計、$U$ を有効なパターンの長さ $+1$ の合計とします。

空文字列は長さ $N$ の本文で $N+1$ 回数えられます。有効なパターンがなければ `count` は $0$ です。同じ文字列を複数回追加した場合、`erase` で ID を指定して 1 件ずつ削除します。

## 構成と計算量

`add` したパターンは、$\lvert s\rvert+1$ の対数の階層に新しい 1 件の辞書として置かれます。同じ階層に既存の辞書があれば、全パターンを合わせて作り直し、次の階層に繰り上げます。階層を決めるのは文字列の個数ではなく長さ $+1$ の合計 $\sum(\lvert s\rvert+1)$ なので、長い文字列でも再構築の回数が抑えられます。1 つの文字列が作り直される回数は $O(\log(T+2))$ で、各回の費用は含まれる文字列の長さ $+1$ の合計に $\sigma$ を掛けたものです。`erase` は削除する文字列を削除側の辞書に同じ手順で加えます。

`count` は両側の各階層の辞書を本文で走査するので $O((\lvert s\rvert+1)\log(T+2))$ 時間です。階層数は両側とも $O(\log(T+2))$ です。

### 履歴の空間と compact

`erase` は追加側の辞書から文字列を取り除かず、削除側にも同じ文字列を加えます。そのため `compact()` を呼ぶまで、追加と削除の履歴全体の文字列に比例する領域 $O(\sigma T)$ を使い、`count` の費用も増えたままです。削除が多いときは適度に `compact()` を呼びます。

`compact()` は削除済みの文字列を解放し、有効なパターンだけで追加側の辞書を作り直します。削除側は空になります。`compact()` の前後で ID は変わらず、削除済みの ID は無効のまま再利用されません。ID ごとの小さな記録（有効フラグなど）は残ります。

## Verify

ABC091 B の公開サンプルで、パターンの追加と削除、`count` を使って検証しています。提出が AC になることを確認したものではありません。英小文字の次の文字 `{` を両端に付けて完全一致に限定するために `DynamicAhoCorasick<27, 'a'>` を使っています。
