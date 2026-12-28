#!/usr/bin/env python3
"""JMdict の英語訳から英単語の一覧を作る。英単語とローマ字の区切りの判定に使う。

  python3 scripts/build_english_words.py data/JMdict_e.gz data/english_words.txt
"""
import gzip
import re
import sys
from collections import Counter


def main():
    source, target = sys.argv[1:3]
    counts = Counter()
    with gzip.open(source, "rt", encoding="utf-8") as f:
        for line in f:
            if gloss := re.search(r"<gloss[^>]*>(.*?)</gloss>", line):
                text = re.sub(r"&[^;]+;", " ", gloss[1]).lower()
                counts.update(set(re.findall(r"(?<![\w'-])[a-z]{4,}(?![\w'-])", text)))
    # 1回しか出ない語は、ローマ字の固有名詞や誤記が多いので除く。
    words = sorted(w for w, n in counts.items() if n >= 2)
    with open(target, "w", encoding="ascii") as f:
        f.write("\n".join(words) + "\n")
    print(f"{len(words)} words")


if __name__ == "__main__":
    main()
