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
