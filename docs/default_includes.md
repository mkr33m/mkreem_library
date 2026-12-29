---
title: 常用ライブラリの一括インクルード
documentation_of: //default_includes.hpp
---

## 概要

`default_includes.hpp` は、どの問題でも使う `Others/Debug.hpp`、`Others/Input.hpp`、`Others/macros.hpp` の3件だけをまとめてインクルードします。
UnionFind や RollingHash などそれ以外のライブラリは、必要な問題ごとに各ヘッダーを直接 `#include` してください。
全ライブラリの一括インクルード・コンパイル検証には `all_includes.hpp` を使います。`default_includes.hpp` はこのファイルを読みません。
ただし、`gen.py` が生成する `all_includes.hpp` は、入力方式を切り替える `Others/FastInput.hpp` を含めません。
高速な入力が必要なときは、[FastInput](https://mkr33m.github.io/mkreem_library/Others/FastInput.hpp.html) の `#include "Others/FastInput.hpp"` を、`default_includes.hpp` より先に書いてください（`FastInput.hpp` だけで入力マクロも使えるため、`default_includes.hpp` は不要です）。

## 使用例

頂点数 $N$ と辺数 $M$、続いて $M$ 本の辺を読み、UnionFind で連結成分を調べる例です。
`UnionFind` は `default_includes.hpp` に含まれないため、`DataStructure/UnionFind.hpp` を明示的にインクルードします。

```cpp
#include "default_includes.hpp"
#include "DataStructure/UnionFind.hpp"
using namespace std;

int main() {
    INT(n, m);
    VI2_(a, b, int, m);  // m 本の辺 (a[i], b[i])
    UnionFind uf(n);
    rep(i, 0, m) uf.unite(a[i], b[i]);
    cout << uf.size(0) << '\n';
    cout << uf.same(0, 2) << ' ' << uf.same(2, 3) << '\n';
}
```

入力:

```
5 3
0 1
1 2
3 4
```

出力:

```
3
1 0
```

頂点 $0$ を含む連結成分の大きさは $3$ です。頂点 $0$ と $2$ は同じ成分、$2$ と $3$ は別の成分です。

## 128 bit 整数の入出力

`Others/Input.hpp` は内部で `Others/INT128.hpp` を読み込みます。`INT128.hpp` を直接登録していなくても、`default_includes.hpp` や `Input.hpp` だけで符号付き 128 bit 整数（`__int128_t`）を `input::read` で読み、`cout` で書けます。
詳しくは [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) を参照してください。

## 提出用ファイルの生成

インクルードパスにライブラリのルートを指定すると、たとえば次のコマンドで単一の提出用ソースを生成できます。

```bash
oj-bundle -I /path/to/mkreem_library main.cpp > bundled.cpp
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

`default_libraries.txt` の初期登録は次の3件だけです。

| 用途 | 登録済みライブラリ |
| --- | --- |
| 基本機能 | `Others/Debug.hpp`, `Others/Input.hpp`, `Others/macros.hpp` |

表は明示的に登録されたライブラリです。各ヘッダー内でインクルードしている依存ライブラリ（`Input.hpp` が読む `INT128.hpp` など）も展開されます。
その他のライブラリは各問題で直接インクルードするか、`gen.py add` で常用リストに追加してください。
`tests/default_includes_optional.cpp` は、UnionFind、RollingHash、Matrix などを個別にインクルードして併用できることを確認しています。
