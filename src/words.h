#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// 利用者の辞書 (~/.local/share/omakana/words.tsv)。1行に「読み<TAB>表記」。
// 書くのは scripts/omakana で、ここでは読むだけ。
class UserWords {
public:
    struct Match {
        size_t at = 0; // 読みのバイト位置
        size_t length = 0;
        std::string text; // 空なら見つからなかった
    };

    void setPath(std::string path) { path_ = std::move(path); }
    // ファイルが変わっていれば読み直す。再起動しなくても、加えた語を次の変換から使う。
    void refresh();
    // 読みがそのまま語になっているときの表記。加えた順。
    std::vector<std::string> exact(const std::string &reading) const;
    // reading の from より後に含まれる、最も左の、その中で最も長い語。
    // 短い語はほかの言葉の一部と重なりやすいので探さない。
    Match find(const std::string &reading, size_t from) const;

private:
    std::string path_;
    std::filesystem::file_time_type time_{};
    std::uintmax_t size_ = 0;
    std::unordered_map<std::string, std::vector<std::string>> words_;
};
