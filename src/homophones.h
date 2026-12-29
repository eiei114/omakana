#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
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
    // boundaries には、その並びの単語の切れ目 (バイト位置) を入れる。
    int readingCost(const std::string &reading, bool &known,
                    std::vector<size_t> *boundaries = nullptr) const;

    // converted を reading のとおりに読めるか。読めないところの reading のバイト位置を返し、
    // 最後まで読めれば npos。読みを調べられない文字 (英字や記号への変換) があるときも npos。
    // original を渡すと、そこにない漢字1字の名詞 (「聖徳」に対する「賞」「特」など) は
    // 当て字とみなし、読めないことにする。読みを調べられない文字があるときも同じ。
    size_t mismatch(const std::string &reading, const std::string &converted,
                    const std::string *original = nullptr) const;

    // かなで書く語 (ひらがなの読み) を加える。
    void addKanaWord(std::string reading) { kanaWords_.insert(std::move(reading)); }

private:
    struct Entry {
        char kind; // scripts/build_homophones.py の「活用」
        std::string_view surface;
        int points;
    };
    std::vector<Entry> lookup(std::string_view reading) const;
    const std::vector<Entry> &cachedLookup(std::string_view reading) const;

    const char *data_ = nullptr;
    size_t size_ = 0;
    std::unordered_set<std::string> kanaWords_;
    mutable std::unordered_map<std::string, std::vector<Entry>> cache_;
};
