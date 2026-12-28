#pragma once

#include <string>
#include <vector>

// 入力履歴の1件。あとで変換の悪かった入力を探して直すために残す。
struct HistoryEntry {
    std::string event;                   // commit / cancel / cancel_convert
    std::string raw;                     // 打ったままのキー列
    std::string text;                    // 確定した文字列 (取り消しでは空)
    std::vector<std::string> candidates; // 変換していなければ空
    int selected = -1;                   // 選んだ候補の番号。変換していなければ -1
    unsigned backspaces = 0;             // 直前の確定のあとに押された Backspace の回数
    std::string app;
};

// ~/.local/state/omakana/history-YYYY-MM.jsonl に1行追記する (本人だけが読める)。
// 打った内容が残るので、初めは止まっている。同じフォルダに `enabled` ファイルを置くか、
// OMAKANA_HISTORY=1 で始まる (=0 で必ず止まる)。
// 失敗しても入力は止めない。
void appendHistory(const HistoryEntry &entry);
// 履歴を残す設定か。
bool historyEnabled();
// 先頭以外の候補を選んだ確定だけを、古い順に読む。
std::vector<HistoryEntry> loadChoices();
