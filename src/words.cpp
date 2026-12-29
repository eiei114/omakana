#include "words.h"

#include <fstream>
#include <system_error>

void UserWords::refresh() {
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(path_, ec);
    const auto size = ec ? 0 : std::filesystem::file_size(path_, ec);
    if (ec) {
        words_.clear();
        time_ = {};
        size_ = 0;
        return;
    }
    if (time == time_ && size == size_) {
        return;
    }
    time_ = time;
    size_ = size;
    words_.clear();
    std::ifstream in(path_);
    std::string line;
    while (std::getline(in, line)) {
        const size_t tab = line.find('\t');
        if (tab != std::string::npos && tab > 0 && tab + 1 < line.size()) {
            words_[line.substr(0, tab)].push_back(line.substr(tab + 1));
        }
    }
}

std::vector<std::string> UserWords::exact(const std::string &reading) const {
    const auto it = words_.find(reading);
    return it == words_.end() ? std::vector<std::string>() : it->second;
}

UserWords::Match UserWords::find(const std::string &reading, size_t from) const {
    constexpr size_t kLeast = 3 * 3; // かな3文字
    Match best;
    for (const auto &[word, texts] : words_) {
        if (word.size() < kLeast) {
            continue;
        }
        const size_t at = reading.find(word, from);
        if (at != std::string::npos &&
            (best.text.empty() || at < best.at || (at == best.at && word.size() > best.length))) {
            best = {at, word.size(), texts.front()};
        }
    }
    return best;
}
