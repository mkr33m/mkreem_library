---
title: 常用ライブラリの一括インクルード
documentation_of: //default_includes.hpp
---

## 概要

普段のコンテストでは `default_includes.hpp` を使うと、登録した常用ライブラリだけをまとめてインクルードできます。
必要に応じて RollingHash や Matrix などの個別ヘッダーを追加してください。
全ライブラリの一括インクルード・コンパイル検証には従来どおり `all_includes.hpp` を使えます。

## 使用例

```cpp
#include <bits/stdc++.h>
#include "default_includes.hpp"
#include "String/RollingHash.hpp"
using namespace std;

int main() {
    UnionFind uf(3);  // 常用ライブラリ
    uf.merge(0, 1);
    cout << uf.same(0, 1) << '\n';  // 1

    RollingHash rh("abcabc");  // 個別に追加したライブラリ
    cout << (rh.get(0, 3) == rh.get(3, 6)) << '\n';  // 1
}
```

インクルードパスにライブラリのルートを指定すると、たとえば次のコマンドで単一の提出用ソースを生成できます。

```bash
oj-bundle -I /path/to/mkreem_library -I /path/to/mkreem_library/ac-library main.cpp > bundled.cpp
```

既存の bundle コマンドを使う場合も、テンプレートの `all_includes.hpp` を `default_includes.hpp` に置き換えれば同じ方針で利用できます。ただし、実際の展開方法は使用する bundler の設定に従います。

## 登録・解除

次のコマンドはライブラリのルートで実行します。別のディレクトリからでも、`gen.py` のパスを指定すれば動作します。

| コマンド | 動作 |
| --- | --- |
| `python3 gen.py add RollingHash` | 常用ライブラリに追加 |
| `python3 gen.py remove RollingHash` | 常用ライブラリから解除 |
| `python3 gen.py list` | 常用ライブラリのパスを一覧表示 |
| `python3 gen.py search Doubling` | 利用可能なヘッダーを部分一致・大文字小文字を区別せず検索 |
| `python3 gen.py` | 両方の一括インクルードヘッダーを再生成 |
| `python3 gen.py check` | ファイルを変更せず、生成結果が最新であることを検査 |

登録・解除の際はヘッダー名（拡張子の有無は任意）またはライブラリルートからの相対パスを指定します。同名のヘッダーが複数ある場合は、`String/RollingHash.hpp` のようにパスで指定します。
登録・解除は複数の名前を一度に指定でき、同じ登録・解除を繰り返しても重複しません。
登録先は `default_libraries.txt` です。ヘッダー名の変更や削除の際はこのファイルも更新してください。
生成されたヘッダーを直接編集する必要はありません。

## 初期設定

| 用途 | 登録済みライブラリ |
| --- | --- |
| 基本機能 | macros, Input, Ops, INT128, Debug |
| 数学・探索 | math, bisect |
| データ構造 | UnionFind, Segtree |
| グラフ・グリッド | Graph, Tree, Grid |

表は明示的に登録されたライブラリです。各ヘッダー内でインクルードしている依存ライブラリも展開されます。
その他のライブラリは個別にインクルードするか、常用リストに追加してください。
