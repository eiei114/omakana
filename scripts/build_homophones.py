#!/usr/bin/env python3
"""JMdict から同音語の表を作る。漢字の候補を複数出すために使う。

  python3 scripts/build_homophones.py data/JMdict_e.gz data/homophones.tsv

1行は「読み TAB 活用 TAB 表記 TAB 点数」。読みのバイト順、点数の高い順に並ぶ
(IME は mmap して二分探索する)。活用のある語は語幹も入れる。
活用: - = 活用なし、1 = 一段、a = 形容詞、k g s t n b m r u = 五段の行、i = 行く、
      x = かなで書く語 (候補には出さず、打ち間違いを直すときに使う)
"""
import gzip
import os
import re
import sys

GODAN = {"v5k": "k", "v5g": "g", "v5s": "s", "v5t": "t", "v5n": "n", "v5b": "b",
         "v5m": "m", "v5r": "r", "v5u": "u", "v5k-s": "i"}
HIDDEN = {"&sK;", "&rK;", "&oK;", "&iK;"}
HIDDEN_READING = {"&sk;", "&rk;", "&ok;", "&ik;"}
OLD = {"&arch;", "&obs;", "&rare;"}


def hiragana(s):
    return "".join(chr(ord(c) - 0x60) if "ァ" <= c <= "ヶ" else c for c in s)


def score(tags):
    n = 0
    for tag in tags:
        if tag.startswith("nf"):
            n += 60 - int(tag[2:])
        else:
            n += {"ichi1": 30, "news1": 10, "spec1": 25, "spec2": 10, "ichi2": 5}.get(tag, 0)
    return n


def main():
    source, target = sys.argv[1:3]
    text = gzip.open(source, "rt", encoding="utf-8").read()
    best = {}

    def add(reading, kind, surface, points):
        key = (reading, kind, surface)
        best[key] = max(points, best.get(key, 0))

    for entry in re.findall(r"<entry>(.*?)</entry>", text, re.S):
        pos = {p.strip("&;") for p in re.findall(r"<pos>(.*?)</pos>", entry)}
        if pos == {"exp"}:
            continue
        senses = re.findall(r"<sense>(.*?)</sense>", entry, re.S)
        old = all(OLD & set(re.findall(r"<misc>(.*?)</misc>", s)) for s in senses)
        kanji = []
        for block in re.findall(r"<k_ele>(.*?)</k_ele>", entry, re.S):
            if not HIDDEN & set(re.findall(r"<ke_inf>(.*?)</ke_inf>", block)):
                kanji.append((re.search(r"<keb>(.*?)</keb>", block)[1],
                              score(re.findall(r"<ke_pri>(.*?)</ke_pri>", block))))
        readings = re.findall(r"<r_ele>(.*?)</r_ele>", entry, re.S)
        for index, block in enumerate(readings):
            if "<re_nokanji" in block or HIDDEN_READING & set(re.findall(r"<re_inf>(.*?)</re_inf>", block)):
                continue
            reading = hiragana(re.search(r"<reb>(.*?)</reb>", block)[1])
            only = re.findall(r"<re_restr>(.*?)</re_restr>", block)
            common = "<re_pri>" in block
            points = score(re.findall(r"<re_pri>(.*?)</re_pri>", block))
            if (not kanji or "&uk;" in entry) and len(reading) >= 2 and (points or not old and len(reading) >= 4):
                add(reading, "x", reading, points)
            for surface, points in kanji:
                if (only and surface not in only) or re.search(r"[\s&]", surface):
                    continue
                if not common:
                    points = min(points, 3 if index else 5)
                # 使われない語と、長くて同音語になりにくい語は除く。
                if not points and (old or len(reading) > 6):
                    continue
                add(reading, "-", surface, points)
                if len(reading) < 2 or surface[-1] != reading[-1]:
                    continue
                kinds = {GODAN[p] for p in pos & GODAN.keys()}
                if "v1" in pos:
                    kinds.add("1")
                if "adj-i" in pos:
                    kinds.add("a")
                for kind in kinds:
                    add(reading[:-1], kind, surface[:-1], points)

    rows = sorted(best.items(), key=lambda kv: (kv[0][0].encode(), -kv[1], kv[0][2], kv[0][1]))
    # 使用中の IME が mmap しているので、上書きせず置き換える。
    temporary = target + ".tmp"
    with open(temporary, "w", encoding="utf-8") as f:
        for (reading, kind, surface), points in rows:
            f.write(f"{reading}\t{kind}\t{surface}\t{points}\n")
    os.replace(temporary, target)
    print(f"{len(rows)} rows")


if __name__ == "__main__":
    main()
