#pragma once

#include <string>
#include <unordered_map>

#include "homophones.h"

// 先頭以外の候補を選んだことを覚える。保存は入力履歴 (history.h) に任せ、起動時に読み直す。
// 履歴を残さない設定では、再起動まで覚えている。
class Learning {
public:
    // reading の変換で、先頭の first ではなく chosen を選んだ。
    void learn(const Homophones &homophones, const std::string &reading,
               const std::string &first, const std::string &chosen);
    // 同じ読みで最後に選んだ候補。なければ空。
    std::string chosen(const std::string &reading) const;
    // 語ごとの選んだ順。大きいほど最近。
    const WordRanks &words() const { return words_; }

private:
    std::unordered_map<std::string, std::string> chosen_;
    WordRanks words_;
    int clock_ = 0;
};
