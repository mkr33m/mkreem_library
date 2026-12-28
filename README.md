# mkreem's_library
うおーーーーーー

[![GitHub Pages](https://img.shields.io/static/v1?label=GitHub+Pages&message=+&color=brightgreen&logo=github)](https://mkr33m.github.io/mkreem_library/)

## 常用ライブラリ

提出用の `default_includes.hpp` には `Input.hpp`、`Debug.hpp`、`macros.hpp` の3件だけを登録しています。
ほかのライブラリは、使う問題で個別にインクルードしてください。

```cpp
#include "default_includes.hpp"
#include "DataStructure/UnionFind.hpp"  // UnionFind を使う場合
```

`Input.hpp` は128ビット整数の入出力用に `INT128.hpp` を内部で読み込みます。

- `python3 gen.py add RollingHash`：常用ライブラリに追加
- `python3 gen.py remove RollingHash`：常用ライブラリから解除
- `python3 gen.py list`：登録一覧
- `python3 gen.py search Doubling`：ライブラリの検索
- `python3 gen.py`：一括インクルードヘッダーを再生成

`all_includes.hpp` は全ライブラリをまとめてコンパイルする検証に使います。
詳しくは [常用ライブラリの使い方](docs/default_includes.md) を参照してください。

## ACL との比較

提出用ヘッダー、使用例、Verify はこのリポジトリだけでビルドできます。
以前のコードが直接 `<atcoder/...>` を読み込んでいる場合は、自前の型に置き換えるか、別途 ACL のインクルードパスを指定してください。

CI は ACL と照合する回帰テストに限り、[ACL v1.6](https://github.com/atcoder/ac-library/tree/864245a00b00dd008d1abfdc239618fdb7d139da) を一時ディレクトリに取得します。
同じ版で性能比較を行うには、リポジトリのルートで次のように実行します。旧版の型を使う `benchmark_matrix_tuning.py` にもこの環境変数を渡せます。

```sh
tmp=$(mktemp -d)
ACL_INCLUDE_DIR=$(bash tools/fetch_acl.sh "$tmp")
export ACL_INCLUDE_DIR
g++ -std=c++17 -O3 -DNDEBUG -I. -I"$ACL_INCLUDE_DIR" benchmarks/convolution.cpp -o "$tmp/bench"
"$tmp/bench"
```
