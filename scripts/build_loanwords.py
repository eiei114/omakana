#!/usr/bin/env python3
"""Build a compact katakana -> English candidate table from JMdict.

Input: JMdict_e.gz (EDRDG, https://www.edrdg.org/pub/Nihongo/JMdict_e.gz)
Output: TSV, one katakana reading per line: reading<TAB>word1<TAB>word2
"""
import gzip
import re
import sys
import xml.etree.ElementTree as ET

SRC = sys.argv[1] if len(sys.argv) > 1 else "data/JMdict_e.gz"
OUT = sys.argv[2] if len(sys.argv) > 2 else "data/loanwords.tsv"

KATA_RE = re.compile(r"^[\u30a0-\u30ff\u30fc\u30fb]+$")
WORD_RE = re.compile(r"^[a-z][a-z0-9_-]{1,24}$")
XML_LANG = "{http://www.w3.org/XML/1998/namespace}lang"


def gloss_words(text):
    text = re.sub(r"\([^)]*\)", "", text)
    for chunk in re.split(r"[;,]", text):
        word = chunk.strip().lower()
        word = "".join(ch for ch in word if 32 <= ord(ch) < 127).strip()
        if WORD_RE.match(word):
            yield word


mapping = {}
for event, elem in ET.iterparse(gzip.open(SRC), events=("end",)):
    if elem.tag != "entry":
        continue
    has_kanji = bool(elem.findall("k_ele/keb"))
    readings = [r.text or "" for r in elem.findall("r_ele/reb")]
    if has_kanji or not readings:
        elem.clear()
        continue
    katakana = [r for r in readings if KATA_RE.match(r) and len(r) >= 2]
    if not katakana:
        elem.clear()
        continue

    words = []
    for src in elem.findall("sense/lsource"):
        if src.get(XML_LANG) == "eng" and src.text:
            w = src.text.strip().lower()
            if WORD_RE.match(w):
                words.append(w)
    for gloss in elem.findall("sense/gloss"):
        if gloss.get(XML_LANG) not in (None, "eng"):
            continue
        words.extend(gloss_words(gloss.text or ""))

    # Stable dedupe, then prefer shorter words (app over application,
    # anime over animation, commit over committing).
    unique = list(dict.fromkeys(words))
    unique.sort(key=lambda w: (len(w), words.index(w)))
    if not unique:
        elem.clear()
        continue
    for r in katakana:
        mapping.setdefault(r, unique[:2])
    elem.clear()

with open(OUT, "w", encoding="utf-8") as f:
    for k in sorted(mapping):
        f.write("\t".join([k, *mapping[k]]) + "\n")
print("entries", len(mapping), "out", OUT)
for k in ["イシュー", "アプリ", "コード", "ファイル", "デバッグ", "コミット", "アニメ", "バイト", "プリーズ"]:
    print(k, "=>", mapping.get(k))
