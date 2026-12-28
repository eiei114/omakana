#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// 語 (読み・活用・表記) ごとの、選んだ順。
using WordRanks = std::unordered_map<std::string, int>;

// 同音語の表 (data/homophones.tsv)。変換結果の漢字を、同じ読みの別の漢字に差し替える。
class Homophones {
public:
    Homophones() = default;
    ~Homophones();
    Homophones(const Homophones &) = delete;
    Homophones &operator=(const Homophones &) = delete;

    bool load(const std::string &path);
    // reading はひらがな (英数字を含んでよい)、converted はその変換結果。
    // 選んだことのある語、よく使う語の順に返す。
    std::vector<std::string> alternatives(const std::string &reading,
                                          const std::string &converted,
                                          const WordRanks &learned = {}) const;
    // converted に含まれる漢字の語。WordRanks のキーになる。
    std::vector<std::string> words(const std::string &reading,
                                   const std::string &converted) const;

    // ひらがなの読みが、よくある単語の並びとしてどれだけ自然か。小さいほど自然。
    // 単語にならない文字があれば known を false にする。
    int readingCost(const std::string &reading, bool &known) const;

private:
    struct Entry {
        char kind; // scripts/build_homophones.py の「活用」
        std::string_view surface;
        int points;
    };
    std::vector<Entry> lookup(std::string_view reading) const;

    const char *data_ = nullptr;
    size_t size_ = 0;
};
