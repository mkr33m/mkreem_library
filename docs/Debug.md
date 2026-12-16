---
title: Debug
documentation_of: //Others/Debug.hpp
---

## 概要

変数名と値をまとめて出力します。`#define LOCAL` をヘッダーより前に置くと `debug(...)` が有効になり、配列や組も読める形で表示できます。

## 使用例

```cpp
#define LOCAL
#include "Others/Debug.hpp"

int x = 7;
std::vector<int> xs{2, 4};
debug(x, xs);  // x, xs = 7, [2, 4]
```

## 仕様

```cpp
inline void Initialize_DebugOutput();
#define debug(...)
```

`debug(...)` は引数の式を文字列化し、`式 = 値` の形式で一行出力します。`LOCAL` が未定義なら引数を評価しません。既定の出力先は `std::cout` です。`Initialize_DebugOutput()` は作業ディレクトリの `debug.txt` を開き、公開されている `debug_out` を `debug_outfile` に切り替えます。ファイルを開けたかは確認しないため、ファイル出力を使う場合は呼び出し側で一度だけ初期化して状態を確認してください。

## 出力関数

`LOCAL` が定義されているとき、以下を名前空間 `debug` から利用できます。

```cpp
template <typename T>
void debug_print(const T& t);
template <typename T, typename... Args>
void debug_print(const T& t, const Args&... args);
template <typename T1, typename T2>
void debug_print(const std::pair<T1, T2>& p);
template <typename Tuple, std::size_t... Is>
void print_tuple(const Tuple& t, std::index_sequence<Is...>);
template <typename... Args>
void debug_print(const std::tuple<Args...>& t);
template <typename Key, typename Value>
void debug_print(const std::map<Key, Value>& m);
template <typename T>
void debug_print(const std::set<T>& s);
template <typename T>
void debug_print(const std::vector<T>& vec);
template <typename T>
void debug_print(const std::vector<std::vector<T>>& vec);
```

- 汎用版は `operator<<` を使います。可変引数版は各値をカンマ区切りで出力します。`pair` と `tuple` の版は中括弧で囲み、`print_tuple` は指定した添字の要素をカンマ区切りで出力します。
- `map` は反復順に各要素を `{key, value}` の形で、カンマと改行で区切って中括弧内に出力します。`set` は反復順に中括弧内へ出力しますが、要素は `operator<<` で直接出力するため、`set<pair<...>>` のように `operator<<` を持たない要素型は使えません。
- `vector` は添字順で角括弧内に出力します。要素が算術型（`bool`、`char` を含む）でなければ、各要素の前後で改行します。二次元ベクトルは各行を二つの空白に続けて出力し、行の間にカンマは付けません。要素が算術型なら各行は `  [a, b]` の一行になります。非算術型の要素では、各行が一次元版の規則で改行されます。
- `pair`、`tuple`、`map`、`vector` は入れ子にできます。

```cpp
std::vector<std::vector<int>> g{ {1, 2}, {3} };
debug(g);
// g = [
//   [1, 2]
//   [3]
// ]
```

`__int128_t` などの `operator<<` を自作した型を出力するときは、その定義を `Debug.hpp` より前に置いてください（[INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) を先にインクルードします）。出力は既定で標準出力に混ざるため、提出前に `LOCAL` を外してください。

出力時間は各要素のストリーム出力と書き込む文字数に依存します。可変引数とコンテナの入れ子は、その深さに応じた呼び出しを行います。
