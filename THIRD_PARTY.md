# 第三者の著作物

このリポジトリのコードは MIT License ([LICENSE](LICENSE)) です。
次のものは MIT License の対象ではありません。

## JMdict

対象: `data/loanwords.tsv`、`data/english_words.txt`、`data/homophones.tsv`、`tests/golden.tsv`

This package uses the [JMdict/EDICT](https://www.edrdg.org/wiki/index.php/JMdict-EDICT_Dictionary_Project)
dictionary files. These files are the property of the
[Electronic Dictionary Research and Development Group](https://www.edrdg.org/), and are used in
conformance with the Group's [licence](https://www.edrdg.org/edrdg/licence.html).

- ライセンス: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)
- 変更点: 2026-12-28 に取得した JMdict_e から、`scripts/` の `build_loanwords.py`、
  `build_english_words.py`、`build_homophones.py` などで読み・表記・英訳・頻度の
  情報を抜き出し、並べ替えた。`tests/golden.tsv` は、その読みを下のモデルで変換した結果。
- 上のファイルも CC BY-SA 4.0 で配布します。

## zenz-v3.5-xsmall

対象: `model.gguf`（リポジトリには含まず、パッケージのビルド時に取得する）、その出力である `tests/golden.tsv`

- 配布元: [Miwa-Keita/zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall)
- ライセンス: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)
- 変更点: なし。[GGUF 版](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall-gguf)の Q8_0 をそのまま使う。

## llama.cpp / ggml

`engine/` の推論エンジンは、同じ結果になるように [llama.cpp](https://github.com/ggml-org/llama.cpp) と、その派生の
[azooKey/llama.cpp](https://github.com/azooKey/llama.cpp) にある ggml の計算手順を再現しています。
llama.cpp そのものは使っていません。

```
MIT License

Copyright (c) 2023-2024 The ggml authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
