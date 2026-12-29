#include "homophones.h"

#include <algorithm>
#include <charconv>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr size_t kMaxReading = 10;     // 1語の読みの最大文字数
constexpr size_t kMaxCandidates = 8;   // 返す候補の数
constexpr int kLearned = 1000;         // 選んだことのある語の点数。JMdict の点数より大きい
constexpr size_t kMaxPerSegment = 3;   // 漢字が2か所以上あるときの、1か所あたりの数

struct Char {
    size_t offset;
    char32_t code;
};

std::vector<Char> decode(std::string_view s) {
    std::vector<Char> out;
    for (size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        char32_t code = n == 1 ? c : c & (0x7F >> n);
        for (size_t k = 1; k < n && i + k < s.size(); ++k) {
            code = code << 6 | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        }
        out.push_back({i, code});
        i += n;
    }
    return out;
}

char32_t toHiragana(char32_t c) { return c >= 0x30A1 && c <= 0x30F6 ? c - 0x60 : c; }

bool isKanji(char32_t c) {
    return (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF) ||
           (c >= 0xF900 && c <= 0xFAFF) || c >= 0x20000 || c == U'々';
}

// 活用しない語の後に続いてよいか。
bool followsNoun(std::string_view rest) {
    if (rest.empty() || static_cast<unsigned char>(rest[0]) < 0x80) {
        return true;
    }
    static constexpr std::string_view followers[] = {
        "は", "が", "を", "に", "で", "と", "も", "の", "へ", "や", "から", "かも",
        "かな", "か、", "か？", "な", "だ",
        "まで", "より", "する", "した", "して", "しま", "しな", "され", "させ",
        "ばかり", "など", "だけ", "しか", "、", "。", "？", "！", "（", "）"};
    return rest == "か" || std::any_of(std::begin(followers), std::end(followers),
                       [&](std::string_view f) { return rest.starts_with(f); });
}

// 先頭の濁音を清音に戻す。濁音で始まらなければ空。
std::string withoutRendaku(std::string_view word) {
    static constexpr std::string_view voiced = "がぎぐげござじずぜぞだぢづでどばびぶべぼ";
    static constexpr std::string_view plain = "かきくけこさしすせそたちつてとはひふへほ";
    constexpr size_t kana = 3; // ひらがな1文字のバイト数
    for (size_t i = 0; i < voiced.size(); i += kana) {
        if (word.starts_with(voiced.substr(i, kana))) {
            return std::string(plain.substr(i, kana)).append(word.substr(kana));
        }
    }
    return {};
}

// 名詞の後には来ない、動詞の続きか ("直して" を "直衣て" にしない)。
bool followsVerbOnly(std::string_view rest) {
    static constexpr std::string_view endings[] = {
        "てくだ", "ておい", "ており", "ている", "ています", "てる", "てた", "てほし", "てもら", "ても", "ては",
        "ます", "ました", "ません", "ましょ", "たい", "たく"};
    return rest == "て" || rest == "た" ||
           std::any_of(std::begin(endings), std::end(endings),
                       [&](std::string_view e) { return rest.starts_with(e); });
}

bool follows(char kind, std::string_view rest) {
    if (kind == '-') {
        return followsNoun(rest);
    }
    std::string_view next;
    switch (kind) {
    case '1': next = "るれろよたてなまらさちそつやに"; break;
    case 'a': next = "いくかけさそみげ"; break;
    case 'k': next = "かきくけこい"; break;
    case 'i': next = "かきくけこっ"; break;
    case 'g': next = "がぎぐげごい"; break;
    case 's': next = "さしすせそ"; break;
    case 't': next = "たちつてとっ"; break;
    case 'n': next = "なにぬねのん"; break;
    case 'b': next = "ばびぶべぼん"; break;
    case 'm': next = "まみむめもん"; break;
    case 'r': next = "らりるれろっ"; break;
    case 'u': next = "わいうえおっ"; break;
    default: return false;
    }
    constexpr size_t kana = 3; // ひらがな1文字のバイト数
    if (rest.size() < kana) {
        return false;
    }
    for (size_t i = 0; i < next.size(); i += kana) {
        if (rest.substr(0, kana) == next.substr(i, kana)) {
            return true;
        }
    }
    return false;
}

std::string wordKey(std::string_view reading, char kind, std::string_view surface) {
    std::string key(reading);
    key.push_back('\t');
    key.push_back(kind);
    key.push_back('\t');
    key.append(surface);
    return key;
}

// かなで書く語と助詞・助動詞。表は漢字のある語しか持たない。
constexpr std::string_view kKanaWords[] = {
    "は", "が", "を", "に", "で", "と", "も", "の", "へ", "や", "か", "な", "ね", "よ", "ば", "て",
    "た", "だ", "し", "から", "まで", "より", "って", "ので", "のに", "けど", "でも", "には", "では",
    "とは", "など", "だけ", "しか", "ほど", "くらい", "ぐらい", "ながら", "たり", "だり", "なら", "たら",
    "する", "した", "して", "しない", "します", "しました", "しません", "しよう", "すれば", "せず", "したい",
    "される", "された", "されて", "させる", "させて", "できる", "できた", "できて", "できない", "できます",
    "です", "でした", "でしょう", "だった", "だろう", "ます", "ました", "ません", "ましょう", "まして",
    "ない", "なかった", "なくて", "なく", "なければ", "たい", "たく", "れる", "られる", "られ", "れて",
    "いる", "いた", "いて", "います", "いない", "ある", "あった", "あって", "あり", "あります", "ありがとう",
    "てる", "てた", "てて", "といて", "ておいて", "とく", "なる", "なった", "なって", "なり", "なります",
    "ください", "てください", "してください", "てき", "てきな", "てきに", "ほしい", "もらう", "もらって", "くれる", "くれて", "みて", "みたい", "ような", "ように",
    "よう", "そう", "こう", "どう", "ああ", "これ", "それ", "あれ", "どれ", "この", "その", "あの", "どの",
    "ここ", "そこ", "あそこ", "どこ", "こういう", "そういう", "どういう", "という", "こと", "もの", "とき",
    "ところ", "ため", "まま", "また", "まだ", "もう", "もっと", "とても", "すごく", "ちょっと", "たぶん",
    "やっぱり", "やはり", "だから", "しかし", "そして", "あと", "なんか", "なんで", "なに", "いい", "よく",
    "よかった", "わかった", "わかる", "わからない", "すべて", "ちゃんと", "うまく", "かも", "かな", "とか",
    "ってる", "ってた", "っている", "っていた", "ってます", "っておいて", "っといて", "っとく", "った", "ったら", "ったり",
    "んでる", "んでいる", "んでおいて", "んだら", "てくる", "てきた", "てきて", "てこない", "てこなくて", "てくれ", "てしまう", "てしまった", "ていい", "てもいい",
    "といい", "どういった", "こういった", "そういった", "っぽい", "っぽく", "っけ", "いいよ",
    "おはよう", "こんにちは", "こんばんは", "おねがい", "すみません", "ごめん", "よろしく", "んです", "んだ"};

} // namespace

Homophones::~Homophones() {
    if (data_) {
        munmap(const_cast<char *>(data_), size_);
    }
}

bool Homophones::load(const std::string &path) {
    const int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    struct stat st = {};
    if (fd < 0 || fstat(fd, &st) != 0 || st.st_size <= 0) {
        if (fd >= 0) {
            close(fd);
        }
        return false;
    }
    void *map = mmap(nullptr, static_cast<size_t>(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED) {
        return false;
    }
    data_ = static_cast<const char *>(map);
    size_ = static_cast<size_t>(st.st_size);
    return true;
}

std::vector<Homophones::Entry> Homophones::lookup(std::string_view reading) const {
    const std::string_view all(data_, size_);
    const auto lineEnd = [&](size_t at) { return std::min(all.find('\n', at), size_); };
    // reading 以上の読みを持つ最初の行を探す。low と high は常に行頭。
    size_t low = 0;
    size_t high = size_;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        const size_t newline = mid == 0 ? std::string_view::npos : all.rfind('\n', mid - 1);
        mid = newline == std::string_view::npos || newline < low ? low : newline + 1;
        const std::string_view line = all.substr(mid, lineEnd(mid) - mid);
        if (line.substr(0, line.find('\t')) < reading) {
            low = std::min(lineEnd(mid) + 1, size_);
        } else {
            high = mid;
        }
    }
    std::vector<Entry> out;
    while (low < size_) {
        const size_t end = lineEnd(low);
        const std::string_view line = all.substr(low, end - low);
        low = end + 1;
        const size_t a = line.find('\t');
        const size_t b = a == std::string_view::npos ? a : line.find('\t', a + 1);
        const size_t c = b == std::string_view::npos ? b : line.find('\t', b + 1);
        if (c == std::string_view::npos || b != a + 2 || line.substr(0, a) != reading) {
            break;
        }
        int points = 0;
        std::from_chars(line.data() + c + 1, line.data() + line.size(), points);
        out.push_back({line[a + 1], line.substr(b + 1, c - b - 1), points});
    }
    return out;
}

const std::vector<Homophones::Entry> &Homophones::cachedLookup(std::string_view reading) const {
    std::string key(reading);
    if (const auto it = cache_.find(key); it != cache_.end()) {
        return it->second;
    }
    if (cache_.size() >= 8192) {
        cache_.clear();
    }
    auto entries = lookup(reading);
    if (const auto it = kanaWords_.find(key); it != kanaWords_.end()) {
        entries.push_back({'x', *it, 0});
    }
    return cache_.emplace(std::move(key), std::move(entries)).first->second;
}

size_t Homophones::mismatch(const std::string &reading, const std::string &converted,
                            const std::string *original) const {
    constexpr size_t npos = std::string::npos;
    const std::string_view r(reading);
    const std::string_view text(converted);
    const auto rc = decode(r);
    const auto tc = decode(text);
    const auto offset = [&](size_t i) { return i < rc.size() ? rc[i].offset : r.size(); };
    const auto same = [](char32_t a, char32_t b) { return toHiragana(a) == toHiragana(b); };
    if (!data_ || std::any_of(tc.begin(), tc.end(), [&](const Char &c) {
            const bool kana = c.code >= 0x3041 && c.code <= 0x30FC;
            return !kana && !isKanji(c.code) &&
                   std::none_of(rc.begin(), rc.end(), [&](const Char &x) { return x.code == c.code; });
        })) {
        return original ? 0 : npos;
    }
    // reach[j]: 変換結果を j 文字読んだとき、読みを何文字使えるか。
    std::vector<std::vector<bool>> reach(tc.size() + 1, std::vector<bool>(rc.size() + 1));
    reach[0][0] = true;
    size_t furthest = 0;
    for (size_t j = 0; j < tc.size(); ++j) {
        for (size_t i = 0; i < rc.size(); ++i) {
            if (!reach[j][i]) {
                continue;
            }
            furthest = std::max(furthest, i);
            if (same(tc[j].code, rc[i].code)) {
                reach[j + 1][i + 1] = true;
                continue;
            }
            if (!isKanji(tc[j].code)) {
                continue;
            }
            for (size_t n = 1; n <= std::min(kMaxReading, rc.size() - i); ++n) {
                const std::string_view word = r.substr(offset(i), offset(i + n) - offset(i));
                const auto accept = [&](const std::vector<Entry> &entries) {
                    for (const Entry &e : entries) {
                        if (e.kind == 'x' || !text.substr(tc[j].offset).starts_with(e.surface)) {
                            continue;
                        }
                        const size_t width = decode(e.surface).size();
                        if (original && e.kind == '-' && width == 1 &&
                            original->find(e.surface) == std::string::npos) {
                            continue;
                        }
                        reach[j + width][i + n] = true;
                    }
                };
                accept(cachedLookup(word));
                // 連濁 (「アナログ時計」の「どけい」)
                if (const std::string plain = i > 0 ? withoutRendaku(word) : std::string();
                    !plain.empty()) {
                    accept(cachedLookup(plain));
                }
            }
        }
    }
    return reach[tc.size()][rc.size()] ? npos : offset(furthest);
}

std::vector<std::string> Homophones::alternatives(const std::string &reading,
                                                  const std::string &converted,
                                                  const WordRanks &learned) const {
    if (!data_ || reading.empty() || converted.empty()) {
        return {};
    }
    const std::string_view r(reading);
    const std::string_view text(converted);
    const auto rc = decode(r);
    const auto tc = decode(text);
    const auto offset = [&](size_t i) { return i < rc.size() ? rc[i].offset : r.size(); };

    const auto points = [&](std::string_view word, const Entry &e) {
        const auto it = learned.find(wordKey(word, e.kind, e.surface));
        return it == learned.end() ? e.points : kLearned + it->second;
    };

    struct Choice {
        int points;
        std::string text;
    };
    std::vector<std::vector<Choice>> segments;

    // 読みと変換結果を左から突き合わせ、漢字の語ごとに同じ読みの語を集める。
    size_t i = 0;
    size_t j = 0;
    while (i < rc.size() && j < tc.size()) {
        if (toHiragana(tc[j].code) == rc[i].code) {
            ++i;
            ++j;
            continue;
        }
        if (!isKanji(tc[j].code)) {
            break;
        }
        const size_t from = tc[j].offset;
        bool matched = false;
        for (size_t n = std::min(kMaxReading, rc.size() - i); n >= 1 && !matched; --n) {
            const std::string_view rest = r.substr(offset(i + n));
            const std::string_view word = r.substr(offset(i), offset(i + n) - offset(i));
            const auto entries = lookup(word);
            const auto current = std::find_if(entries.begin(), entries.end(), [&](const Entry &e) {
                return text.substr(from).starts_with(e.surface) &&
                       (e.kind == '-' || follows(e.kind, rest));
            });
            if (current == entries.end()) {
                continue;
            }
            matched = true;
            const std::string_view tail = text.substr(from + current->surface.size());
            std::vector<Choice> choices;
            for (const Entry &e : entries) {
                if (e.surface != current->surface &&
                    (follows(e.kind, rest) ||
                     (e.kind == '-' && current->kind == '-' && !followsVerbOnly(rest)))) {
                    std::string s(text.substr(0, from));
                    s.append(e.surface).append(tail);
                    choices.push_back({points(word, e), std::move(s)});
                }
            }
            if (!choices.empty()) {
                segments.push_back(std::move(choices));
            }
            i += n;
            j += decode(current->surface).size();
        }
        if (!matched) {
            break;
        }
    }

    // 漢字にならなかったときは、読みの先頭の語を漢字にする。
    if (segments.empty() &&
        std::none_of(tc.begin(), tc.end(), [](const Char &c) { return isKanji(c.code); })) {
        std::vector<Choice> choices;
        for (size_t n = std::min(kMaxReading, rc.size()); n >= 2; --n) {
            const std::string_view rest = r.substr(offset(n));
            const std::string_view word = r.substr(0, offset(n));
            for (const Entry &e : lookup(word)) {
                // 全体が1語になるものを優先し、短い名詞は、よく使うものに限る。
                const bool whole = rest.empty();
                const int score = points(word, e);
                if (follows(e.kind, rest) &&
                    (whole || (e.kind == '-' ? score >= 30 : score > 0))) {
                    choices.push_back({score + (whole ? 20 : 0),
                                       std::string(e.surface).append(rest)});
                }
            }
        }
        if (!choices.empty()) {
            segments.push_back(std::move(choices));
        }
    }

    std::vector<Choice> all;
    for (auto &choices : segments) {
        std::stable_sort(choices.begin(), choices.end(),
                         [](const Choice &a, const Choice &b) { return a.points > b.points; });
        // よく使う語が十分あれば、まれな語は出さない。
        const bool enough = choices.size() > 3 && choices[3].points > 0;
        size_t taken = 0;
        for (auto &choice : choices) {
            if ((segments.size() > 1 && taken >= kMaxPerSegment) ||
                (choice.points == 0 && (enough || segments.size() > 1))) {
                break;
            }
            all.push_back(std::move(choice));
            ++taken;
        }
    }
    std::stable_sort(all.begin(), all.end(),
                     [](const Choice &a, const Choice &b) { return a.points > b.points; });
    std::vector<std::string> out;
    for (auto &choice : all) {
        if (out.size() < kMaxCandidates && choice.text != converted &&
            std::find(out.begin(), out.end(), choice.text) == out.end()) {
            out.push_back(std::move(choice.text));
        }
    }
    return out;
}

std::vector<std::string> Homophones::words(const std::string &reading,
                                           const std::string &converted) const {
    std::vector<std::string> out;
    if (!data_) {
        return out;
    }
    const std::string_view r(reading);
    const std::string_view text(converted);
    const auto rc = decode(r);
    const auto tc = decode(text);
    const auto offset = [&](size_t i) { return i < rc.size() ? rc[i].offset : r.size(); };
    size_t i = 0;
    size_t j = 0;
    while (i < rc.size() && j < tc.size()) {
        if (toHiragana(tc[j].code) == rc[i].code) {
            ++i;
            ++j;
            continue;
        }
        if (!isKanji(tc[j].code)) {
            break;
        }
        // 「帰る」を選んだら「帰った」にも効くよう、短い読みの語幹も集める。
        size_t length = 0;
        size_t width = 0;
        for (size_t n = std::min(kMaxReading, rc.size() - i); n >= 1; --n) {
            const std::string_view word = r.substr(offset(i), offset(i + n) - offset(i));
            for (const Entry &e : lookup(word)) {
                if (!text.substr(tc[j].offset).starts_with(e.surface) ||
                    (e.kind != '-' && !follows(e.kind, r.substr(offset(i + n))))) {
                    continue;
                }
                if (!length) {
                    length = n;
                    width = decode(e.surface).size();
                }
                out.push_back(wordKey(word, e.kind, e.surface));
            }
        }
        if (!length) {
            break;
        }
        i += length;
        j += width;
    }
    return out;
}

int Homophones::readingCost(const std::string &reading, bool &known,
                            std::vector<size_t> *boundaries) const {
    constexpr int kWord = 40;     // 1語ごと。語数が少ないほど自然
    constexpr int kUnknown = 150; // 単語にならない1文字
    const std::string_view r(reading);
    const auto rc = decode(r);
    const auto offset = [&](size_t i) { return i < rc.size() ? rc[i].offset : r.size(); };
    struct Best {
        int cost = -1;
        bool known = true;
        size_t from = 0;
    };
    std::vector<Best> best(rc.size() + 1);
    best[0].cost = 0;
    size_t at = 0;
    const auto reach = [&](size_t to, int cost, bool ok) {
        if (best[to].cost < 0 || cost < best[to].cost) {
            best[to] = {cost, ok, at};
        }
    };
    for (size_t i = 0; i < rc.size(); ++i) {
        const Best from = best[i];
        at = i;
        if (from.cost < 0) {
            continue;
        }
        const bool kana = rc[i].code >= 0x3041 && rc[i].code <= 0x30FC;
        reach(i + 1, from.cost + (kana ? kUnknown : 0), from.known && !kana);
        for (size_t n = 1; kana && n <= std::min(kMaxReading, rc.size() - i); ++n) {
            const std::string_view word = r.substr(offset(i), offset(i + n) - offset(i));
            const std::string_view rest = r.substr(offset(i + n));
            if (std::find(std::begin(kKanaWords), std::end(kKanaWords), word) != std::end(kKanaWords)) {
                reach(i + n, from.cost + kWord - 5 * static_cast<int>(std::min<size_t>(n, 4)), from.known);
            }
            // 1文字の漢字語は何にでも当てはまるので、活用の語幹だけを認める。
            int points = -1;
            for (const Entry &e : cachedLookup(word)) {
                if (e.kind == '-' || e.kind == 'x' ? n >= 2 : follows(e.kind, rest)) {
                    points = std::max(points, e.points);
                }
            }
            if (points >= 0) {
                const int rare = points == 0 ? 60 : (100 - std::min(points, 100)) / 3;
                reach(i + n, from.cost + kWord + rare + (n == 1 ? 25 : 0), from.known);
            }
        }
    }
    if (boundaries) {
        boundaries->clear();
        for (size_t i = best.back().from; i > 0; i = best[i].from) {
            boundaries->insert(boundaries->begin(), offset(i));
        }
    }
    known = best.back().known;
    return best.back().cost;
}
