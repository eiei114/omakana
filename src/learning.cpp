#include "learning.h"

#include <algorithm>

void Learning::learn(const Homophones &homophones, const std::string &reading,
                     const std::string &first, const std::string &chosen) {
    if (reading.empty() || chosen.empty() || chosen == first) {
        return;
    }
    chosen_[reading] = chosen;
    // 先頭の候補と違う語だけを覚える。
    const auto before = homophones.words(reading, first);
    ++clock_;
    for (const auto &word : homophones.words(reading, chosen)) {
        if (std::find(before.begin(), before.end(), word) == before.end()) {
            words_[word] = clock_;
        }
    }
}

std::string Learning::chosen(const std::string &reading) const {
    const auto it = chosen_.find(reading);
    return it == chosen_.end() ? std::string() : it->second;
}
