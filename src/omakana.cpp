#include "omakana.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <fcitx-utils/capabilityflags.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/log.h>
#include <fcitx-utils/utf8.h>
#include <fcitx/candidatelist.h>
#include <fcitx/event.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/inputmethodentry.h>
#include <fcitx/inputpanel.h>
#include <fcitx/text.h>
#include <fcitx/userinterface.h>

#include "history.h"
#include "core-api.h"

namespace fcitx {

namespace {

const KeyList &selectionKeys() {
    static const KeyList keys{
        Key(FcitxKey_1), Key(FcitxKey_2), Key(FcitxKey_3), Key(FcitxKey_4),
        Key(FcitxKey_5), Key(FcitxKey_6), Key(FcitxKey_7), Key(FcitxKey_8),
        Key(FcitxKey_9), Key(FcitxKey_0)};
    return keys;
}

std::string existingPath(const std::string &path) {
    std::error_code ec;
    if (!path.empty() && std::filesystem::exists(path, ec)) {
        return path;
    }
    return {};
}

// ~/.local/share/omakana の中のパス。ファイルがなくても返す。
std::string userDataPath(const std::string &name) {
    if (const char *data = std::getenv("XDG_DATA_HOME"); data && *data == '/') {
        return std::string(data) + "/omakana/" + name;
    }
    const char *home = std::getenv("HOME");
    return home && *home ? std::string(home) + "/.local/share/omakana/" + name : std::string();
}

// 環境変数、~/.local/share/omakana、インストール先の順に探す。
std::string resolveDataPath(const char *variable, const std::string &name) {
    if (const char *env = std::getenv(variable); env && *env) {
        return env;
    }
    if (auto p = existingPath(userDataPath(name)); !p.empty()) {
        return p;
    }
    return existingPath(std::string(OMAKANA_DATADIR "/") + name);
}

std::unordered_map<std::string, std::vector<std::string>>
loadLoanwords(const std::string &path) {
    std::unordered_map<std::string, std::vector<std::string>> result;
    std::ifstream in(path);
    if (!in) {
        return result;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::vector<std::string> fields;
        size_t start = 0;
        while (true) {
            const size_t tab = line.find('\t', start);
            if (tab == std::string::npos) {
                fields.push_back(line.substr(start));
                break;
            }
            fields.push_back(line.substr(start, tab - start));
            start = tab + 1;
        }
        if (fields.size() < 2) {
            continue;
        }
        std::vector<std::string> words;
        for (size_t i = 1; i < fields.size(); ++i) {
            if (!fields[i].empty()) {
                words.push_back(fields[i]);
            }
        }
        if (!words.empty()) {
            result.emplace(std::move(fields[0]), std::move(words));
        }
    }
    return result;
}

void addUnique(std::vector<std::string> &out, const std::string &s) {
    if (s.empty()) {
        return;
    }
    for (const auto &e : out) {
        if (e == s) {
            return;
        }
    }
    out.push_back(s);
}

char asciiLetter(KeySym sym) {
    if (sym >= 0x61 && sym <= 0x7a) {
        return static_cast<char>(sym);
    }
    if (sym >= 0x41 && sym <= 0x5a) {
        return static_cast<char>(sym - 0x41 + 0x61);
    }
    return 0;
}

char asciiDigit(KeySym sym) {
    if (sym >= FcitxKey_0 && sym <= FcitxKey_9) {
        return static_cast<char>('0' + (sym - FcitxKey_0));
    }
    if (sym >= FcitxKey_KP_0 && sym <= FcitxKey_KP_9) {
        return static_cast<char>('0' + (sym - FcitxKey_KP_0));
    }
    return 0;
}

char punctuationChar(KeySym sym) {
    switch (sym) {
    case FcitxKey_minus:
        return '-';
    case FcitxKey_period:
        return '.';
    case FcitxKey_comma:
        return ',';
    case FcitxKey_question:
        return '?';
    case FcitxKey_exclam:
        return '!';
    default:
        return 0;
    }
}

// 入力中だけ受け取る記号。入力中でなければアプリに直接渡る。
char asciiSymbol(KeySym sym) {
    if (sym > 0x20 && sym < 0x7f && !std::isalnum(static_cast<int>(sym))) {
        return static_cast<char>(sym);
    }
    return 0;
}

// 日本語の直後に打ったときの句読点。
std::string_view widePunctuation(KeySym sym) {
    switch (sym) {
    case FcitxKey_period:
        return "。";
    case FcitxKey_comma:
        return "、";
    case FcitxKey_question:
        return "？";
    case FcitxKey_exclam:
        return "！";
    default:
        return {};
    }
}

std::string coreRomajiConvert(const std::string &raw, bool flush) {
    if (raw.empty()) {
        return {};
    }
    std::vector<uint8_t> out(raw.size() * 8 + 256);
    const int n = omakana_romaji_convert(
        reinterpret_cast<const uint8_t *>(raw.data()), raw.size(), out.data(),
        out.size(), flush ? 1 : 0);
    if (n < 0) {
        return {};
    }
    return std::string(reinterpret_cast<const char *>(out.data()),
                       static_cast<size_t>(n));
}

std::string coreRomajiDisplay(const std::string &raw) {
    if (raw.empty()) {
        return {};
    }
    std::vector<uint8_t> out(raw.size() * 8 + 256);
    const int n = omakana_romaji_display(
        reinterpret_cast<const uint8_t *>(raw.data()), raw.size(), out.data(),
        out.size());
    if (n < 0) {
        return {};
    }
    return std::string(reinterpret_cast<const char *>(out.data()),
                       static_cast<size_t>(n));
}

std::string coreHiraToKata(const std::string &hira) {
    if (hira.empty()) {
        return {};
    }
    std::vector<uint8_t> out(hira.size() * 2 + 64);
    const int n = omakana_hira_to_kata(
        reinterpret_cast<const uint8_t *>(hira.data()), hira.size(), out.data(),
        out.size());
    if (n < 0) {
        return {};
    }
    return std::string(reinterpret_cast<const char *>(out.data()),
                       static_cast<size_t>(n));
}

// カタカナをひらがなにする。どちらも UTF-8 で3バイト。
std::string kataToHira(const std::string &kata) {
    std::string out;
    for (size_t i = 0; i < kata.size();) {
        const auto byte = [&](size_t k) { return static_cast<unsigned char>(kata[i + k]); };
        if (byte(0) == 0xE3 && i + 2 < kata.size()) {
            unsigned code = (byte(0) & 0x0Fu) << 12 | (byte(1) & 0x3Fu) << 6 | (byte(2) & 0x3Fu);
            if (code >= 0x30A1 && code <= 0x30F6) {
                code -= 0x60;
            }
            out.push_back(static_cast<char>(0xE0 | code >> 12));
            out.push_back(static_cast<char>(0x80 | (code >> 6 & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
            i += 3;
        } else {
            out.push_back(kata[i++]);
        }
    }
    return out;
}

// 打ち間違いを直した案。(直し方の点数, 案) の組を返す。
std::vector<std::pair<int, std::string>> coreTypoFixes(const std::string &raw) {
    std::vector<uint8_t> buffer(raw.size() * raw.size() * 64 + 4096);
    const int n = omakana_typo_fixes(
        reinterpret_cast<const uint8_t *>(raw.data()), raw.size(), buffer.data(),
        buffer.size());
    std::vector<std::pair<int, std::string>> out;
    if (n <= 0) {
        return out;
    }
    std::istringstream lines(
        std::string(reinterpret_cast<const char *>(buffer.data()), static_cast<size_t>(n)));
    std::string line;
    while (std::getline(lines, line)) {
        if (const size_t tab = line.find('\t'); tab != std::string::npos) {
            out.emplace_back(std::atoi(line.c_str()), line.substr(tab + 1));
        }
    }
    return out;
}

bool corePreviewLatin(const std::string &raw) {
    return omakana_preview_is_latin(
               reinterpret_cast<const uint8_t *>(raw.data()), raw.size()) != 0;
}

bool coreShouldCommitLatin(const std::string &raw) {
    return omakana_should_commit_latin_on_space(
               reinterpret_cast<const uint8_t *>(raw.data()), raw.size()) != 0;
}

bool coreShouldDefaultLatin(const std::string &raw, bool hasLatinContext) {
    return omakana_should_default_latin(
               reinterpret_cast<const uint8_t *>(raw.data()), raw.size(),
               hasLatinContext ? 1 : 0) != 0;
}

constexpr std::string_view kWideOpen = "（";
constexpr std::string_view kWideClose = "）";

bool isAscii(char c) { return static_cast<unsigned char>(c) < 0x80; }

// 変換で変えてはいけない部分 (英単語、数字、記号) があるか。
// 小文字1文字だけなら打ち間違いなので、変換に任せる。
bool hasProtectedText(const std::string &s) {
    size_t run = 0;
    for (const char c : s) {
        run = isAscii(c) ? run + 1 : 0;
        if (run >= 2 || (run == 1 && !(c >= 'a' && c <= 'z'))) {
            return true;
        }
    }
    return s.find(kWideOpen) != std::string::npos ||
           s.find(kWideClose) != std::string::npos;
}

bool hasLetter(const std::string &s) {
    return std::any_of(s.begin(), s.end(), [](char c) {
        return std::isalpha(static_cast<unsigned char>(c)) != 0;
    });
}

// 対応する開きかっこがない全角の閉じかっこを、前に打った開きかっこの幅に合わせる。
std::string matchClosingParen(const std::string &s, bool wideOpen) {
    std::string out;
    int depth = 0;
    for (size_t i = 0; i < s.size();) {
        if (s.compare(i, kWideOpen.size(), kWideOpen) == 0) {
            ++depth;
            out += kWideOpen;
            i += kWideOpen.size();
        } else if (s.compare(i, kWideClose.size(), kWideClose) == 0) {
            if (depth > 0) {
                --depth;
                out += kWideClose;
            } else if (wideOpen) {
                out += kWideClose;
            } else {
                out.push_back(')');
            }
            i += kWideClose.size();
        } else {
            out.push_back(s[i++]);
        }
    }
    return out;
}

// 変換で変えてはいけない部分ごとの区切り。変えてはいけないかどうかと文字列の組を順に返す。
std::vector<std::pair<bool, std::string>> splitLatin(const std::string &s) {
    std::vector<std::pair<bool, std::string>> parts;
    for (size_t i = 0; i < s.size();) {
        const bool paren = s.compare(i, kWideOpen.size(), kWideOpen) == 0 ||
                           s.compare(i, kWideClose.size(), kWideClose) == 0;
        const bool latin = paren || isAscii(s[i]);
        const size_t length = paren ? kWideOpen.size() : 1;
        if (parts.empty() || parts.back().first != latin) {
            parts.emplace_back(latin, std::string());
        }
        parts.back().second.append(s, i, length);
        i += length;
    }
    return parts;
}

std::vector<std::string> latinRuns(const std::string &s) {
    std::vector<std::string> runs;
    for (auto &[latin, text] : splitLatin(s)) {
        if (latin) {
            runs.push_back(std::move(text));
        }
    }
    return runs;
}

// カーソルの直前の文字が日本語 (ASCII 以外) か。アプリが周辺の文字を教えないときは false。
bool followsJapanese(InputContext *ic) {
    const auto &st = ic->surroundingText();
    if (!ic->capabilityFlags().test(CapabilityFlag::SurroundingText) || !st.isValid()) {
        return false;
    }
    const std::string &text = st.text();
    const auto cursor = std::min<size_t>(st.cursor(), utf8::length(text));
    const auto end = utf8::nextNChar(text.begin(), cursor);
    return end != text.begin() && !isAscii(*std::prev(end));
}

bool hasLatinContext(InputContext *ic) {
    if (!ic->capabilityFlags().test(CapabilityFlag::SurroundingText)) {
        return false;
    }
    const auto &st = ic->surroundingText();
    if (!st.isValid()) {
        return false;
    }
    const std::string &text = st.text();
    const unsigned int cursor =
        std::min<unsigned int>(st.cursor(), utf8::length(text));
    auto end = utf8::nextNChar(text.begin(), cursor);
    std::string before(text.begin(), end);
    size_t i = before.size();
    while (i > 0) {
        size_t j = i - 1;
        while (j > 0 &&
               (static_cast<unsigned char>(before[j]) & 0xC0) == 0x80) {
            --j;
        }
        const unsigned char c = static_cast<unsigned char>(before[j]);
        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') {
            i = j;
            continue;
        }
        if (i - j == 3 && c == 0xE3 &&
            static_cast<unsigned char>(before[j + 1]) == 0x80 &&
            static_cast<unsigned char>(before[j + 2]) == 0x80) {
            i = j;
            continue;
        }
        return c < 0x80;
    }
    return false;
}

} // namespace

class OmakanaState : public InputContextProperty {
public:
    OmakanaState(OmakanaEngine *engine, InputContext *ic)
        : engine_(engine), ic_(ic) {}

    void keyEvent(KeyEvent &keyEvent);
    void reset();
    void selectCandidate(int idx);

private:
    void updateUI();
    void startConversion(bool preferLatin);
    std::string currentText();
    void commitCurrent(bool withSpace = false);
    void clearAll();
    void feedChar(char c, bool capsLock = false);
    std::string latinText() const;
    void nextCandidate();
    void prevCandidate();
    void record(const char *event, const std::string &text);
    bool commitPunctuation(KeySym sym);
    bool previewIsLatin() const;
    bool shouldCommitLatinOnSpace() const;
    bool shouldDefaultToLatin() const;

    OmakanaEngine *engine_;
    InputContext *ic_;
    std::string rawInput_; // Caps Lock による大文字は小文字に直してある
    std::string capsMask_; // rawInput_ の各文字を Caps Lock で大文字にしたか ('1' / '0')
    std::vector<std::string> candidates_;
    int selected_ = 0;
    bool converting_ = false;
    // 直前に入った文字。Unknown ならアプリの周辺の文字を見る。
    enum class Last { Unknown, Japanese, Other } last_ = Last::Unknown;
    bool wideParen_ = false;  // 最後に打った開きかっこが全角か
    unsigned backspaces_ = 0; // 直前の確定のあと、アプリに渡した Backspace
};

class OmakanaCandidate : public CandidateWord {
public:
    OmakanaCandidate(OmakanaEngine *engine, int idx, std::string text)
        : engine_(engine), idx_(idx) {
        setText(Text(std::move(text)));
    }

    void select(InputContext *inputContext) const override {
        if (auto *state = engine_->state(inputContext)) {
            state->selectCandidate(idx_);
        }
    }

private:
    OmakanaEngine *engine_;
    int idx_;
};

OmakanaEngine::OmakanaEngine(Instance *instance)
    : instance_(instance),
      factory_([this](InputContext &ic) { return new OmakanaState(this, &ic); }) {
    instance_->inputContextManager().registerProperty("omakanaState", &factory_);

    const std::string path = resolveDataPath("OMAKANA_MODEL", "model.gguf");
    std::string error = "not found";
    if (!path.empty() && zenz_.load(path, &error)) {
        FCITX_INFO() << "omakana: loaded model from " << path;
    } else {
        FCITX_ERROR() << "omakana: cannot load model (" << path << "): " << error
                      << "; only kana and dictionary candidates are available";
    }

    const std::string loanPath = resolveDataPath("OMAKANA_LOANWORDS", "loanwords.tsv");
    if (!loanPath.empty()) {
        loanwords_ = loadLoanwords(loanPath);
        for (const auto &[katakana, words] : loanwords_) {
            homophones_.addKanaWord(kataToHira(katakana));
        }
        FCITX_INFO() << "omakana: loaded " << loanwords_.size()
                     << " katakana->English entries from " << loanPath;
    } else {
        FCITX_INFO() << "omakana: loanwords.tsv not found";
    }

    const std::string homophonePath =
        resolveDataPath("OMAKANA_HOMOPHONES", "homophones.tsv");
    if (homophones_.load(homophonePath)) {
        FCITX_INFO() << "omakana: loaded homophones from " << homophonePath;
    } else {
        FCITX_INFO() << "omakana: homophones.tsv not found";
    }
    userWords_.setPath(userDataPath("words.tsv"));
    const auto choices = loadChoices();
    size_t learned = 0;
    for (const auto &choice : choices) {
        // かなの読みは必ず候補に入る。今の読みがなければ、ローマ字の規則が変わる前の
        // 選択なので使わない。
        const auto &c = choice.candidates;
        if (std::find(c.begin(), c.end(), coreRomajiConvert(choice.raw, true)) != c.end()) {
            learn(choice.raw, c.front(), choice.text);
            ++learned;
        }
    }
    FCITX_INFO() << "omakana: learned from " << learned << " of " << choices.size()
                 << " choices";
}

OmakanaState *OmakanaEngine::state(InputContext *ic) {
    return ic->propertyFor(&factory_);
}

std::string OmakanaEngine::convert(const std::string &katakana) {
    if (!zenz_.loaded()) {
        return {};
    }
    if (const auto it = convertCache_.find(katakana);
        it != convertCache_.end()) {
        return it->second;
    }
    std::string result = zenz_.convert(katakana);
    // モデルは「こんにちは」などに、打っていない句点を付けることがある。
    constexpr std::string_view period = "。";
    if (result.size() > period.size() && result.ends_with(period) &&
        !katakana.ends_with(period)) {
        result.resize(result.size() - period.size());
    }
    if (convertCache_.size() >= 1024) {
        convertCache_.clear();
    }
    convertCache_.emplace(katakana, result);
    return result;
}

std::string OmakanaEngine::convertReading(const std::string &hiragana,
                                          std::string *misread) {
    constexpr size_t kMaxSplits = 4;
    const auto convertPart = [this](const std::string &reading) {
        const std::string katakana = coreHiraToKata(reading);
        return hasProtectedText(reading) ? convertMixed(katakana) : convert(katakana);
    };
    const std::string whole = convertPart(hiragana);
    const size_t wrong = homophones_.mismatch(hiragana, whole);
    if (whole.empty() || wrong == std::string::npos) {
        return whole;
    }
    if (misread) {
        *misread = whole;
    }
    // モデルが読みを取り違えたところ (「決して」と読んだ「けして」など) に近い単語の切れ目で分ける。
    bool known = false;
    std::vector<size_t> splits;
    homophones_.readingCost(hiragana, known, &splits);
    const auto distance = [wrong](size_t at) { return at > wrong ? at - wrong : wrong - at; };
    std::stable_sort(splits.begin(), splits.end(),
                     [&](size_t a, size_t b) { return distance(a) < distance(b); });
    splits.resize(std::min(splits.size(), kMaxSplits));
    for (const size_t at : splits) {
        const std::string head = convertPart(hiragana.substr(0, at));
        const std::string tail = convertPart(hiragana.substr(at));
        if (!head.empty() && !tail.empty() &&
            homophones_.mismatch(hiragana, head + tail, &whole) == std::string::npos) {
            return head + tail;
        }
    }
    return whole;
}

std::vector<std::string> OmakanaEngine::userCandidates(const std::string &hiragana) {
    userWords_.refresh();
    std::vector<std::string> out = userWords_.exact(hiragana);
    if (!out.empty()) {
        return out;
    }
    // 読みの一部が辞書の語なら、残りだけを変換してつなぐ。
    // 残りが単語の並びにならないときは、別の言葉の一部と重なっただけとみなす。
    std::string text;
    bool readable = true;
    const auto addRest = [&](const std::string &rest) {
        if (rest.empty()) {
            return;
        }
        bool known = false;
        homophones_.readingCost(rest, known);
        readable = readable && (known || hasProtectedText(rest));
        // 1文字だけなら助詞なので、かなのままにする。
        const std::string converted =
            !readable || utf8::length(rest) == 1 ? std::string() : convertReading(rest);
        text += converted.empty() ? rest : converted;
    };
    size_t from = 0;
    while (readable) {
        const auto match = userWords_.find(hiragana, from);
        if (match.text.empty()) {
            break;
        }
        addRest(hiragana.substr(from, match.at - from));
        text += match.text;
        from = match.at + match.length;
    }
    if (from == 0) {
        return {};
    }
    addRest(hiragana.substr(from));
    return readable ? std::vector<std::string>{text} : std::vector<std::string>();
}

bool OmakanaEngine::isUserWord(const std::string &raw) {
    userWords_.refresh();
    return !userWords_.exact(coreRomajiConvert(raw, true)).empty();
}

std::vector<std::string> OmakanaEngine::fixTypos(const std::string &raw,
                                                 bool *suggestion) const {
    constexpr size_t kMaxFixes = 3;
    constexpr int kFixCost = 8;    // 直し方の点数の重み
    constexpr int kLatinCost = 22; // 英字のまま確定する入力を日本語とみなす、1かなあたりの上限
    constexpr int kKanaCost = 60;  // かなが混ざって読めている入力の上限
    constexpr int kReadableCost = 30;  // 全部かなとして読める入力の上限
    constexpr int kReadableGain = 100; // その入力を直すのに要る、点数の改善
    constexpr int kSpelling = 1;       // 「じ」と「ぢ」の違いを直した案の点数 (core/src/lib.rs)
    constexpr int kSpellingGain = 10;
    struct Fix {
        int cost;
        std::string raw;
        std::string kana;
    };
    std::vector<Fix> fixes;
    const bool latin = coreShouldCommitLatin(raw);
    // かなとして読めていて単語の並びにもなる入力は、打ち間違いとみなさない。
    // 仮名遣いの違い ("ちじむ") だけは、直したほうが自然なら案に入れる。
    int original = -1;
    bool readable = false;
    if (const std::string kana = coreRomajiConvert(raw, true); !latin && !hasLetter(kana)) {
        original = homophones_.readingCost(kana, readable);
        if (suggestion) {
            *suggestion = true;
        }
    }
    for (auto &[cost, text] : coreTypoFixes(raw)) {
        if (readable && cost != kSpelling) {
            continue;
        }
        std::string kana = coreRomajiConvert(text, true);
        const int count = static_cast<int>(
            std::count_if(kana.begin(), kana.end(), [](char c) {
                return (static_cast<unsigned char>(c) & 0xC0) == 0xC0;
            }));
        bool known = false;
        const int total = homophones_.readingCost(kana, known) + kFixCost * cost;
        // 短い英字の入力は、略語の後 ("IDEtekna") でなければ直さない。
        const int least = !latin ? 1 : hasProtectedText(kana) ? 3 : 4;
        if (known && count >= least &&
            (original < 0 ? total <= (latin ? kLatinCost : kKanaCost) * count
                          : total <= kReadableCost * count && 
                                total + (readable ? kSpellingGain : kReadableGain) <= original)) {
            fixes.push_back({total, std::move(text), std::move(kana)});
        }
    }
    std::stable_sort(fixes.begin(), fixes.end(),
                     [](const Fix &a, const Fix &b) { return a.cost < b.cost; });
    std::vector<std::string> out;
    std::vector<std::string> seen;
    for (auto &fix : fixes) {
        if (out.size() < (original < 0 ? kMaxFixes : 1) &&
            std::find(seen.begin(), seen.end(), fix.kana) == seen.end()) {
            seen.push_back(std::move(fix.kana));
            out.push_back(std::move(fix.raw));
        }
    }
    return out;
}

void OmakanaEngine::learn(const std::string &raw, const std::string &first,
                        const std::string &chosen) {
    learning_.learn(homophones_, coreRomajiConvert(raw, true), first, chosen);
}

std::string OmakanaEngine::convertMixed(const std::string &katakana) {
    // 文脈を活かすため、まず全体を変換する。英数字が崩れたら区間ごとにやり直す。
    const std::string whole = convert(katakana);
    if (whole.empty() || latinRuns(whole) == latinRuns(katakana)) {
        return whole;
    }
    std::string out;
    for (const auto &[latin, text] : splitLatin(katakana)) {
        const std::string part = latin ? text : convert(text);
        if (part.empty()) {
            return {};
        }
        out += part;
    }
    return out;
}

std::vector<std::string>
OmakanaEngine::englishForKatakana(const std::string &katakana) const {
    const auto it = loanwords_.find(katakana);
    if (it == loanwords_.end()) {
        return {};
    }
    return it->second;
}

void OmakanaEngine::activate(const InputMethodEntry & /*entry*/,
                           InputContextEvent & /*event*/) {}

void OmakanaEngine::deactivate(const InputMethodEntry &entry,
                             InputContextEvent &event) {
    reset(entry, event);
}

void OmakanaEngine::reset(const InputMethodEntry & /*entry*/,
                        InputContextEvent &event) {
    if (auto *state = event.inputContext()->propertyFor(&factory_)) {
        state->reset();
    }
}

void OmakanaEngine::keyEvent(const InputMethodEntry & /*entry*/,
                           KeyEvent &keyEvent) {
    if (keyEvent.isRelease()) {
        return;
    }
    auto *state = keyEvent.inputContext()->propertyFor(&factory_);
    if (state) {
        state->keyEvent(keyEvent);
    }
}

void OmakanaState::keyEvent(KeyEvent &keyEvent) {
    if (keyEvent.isRelease()) {
        return;
    }
    const Key key = keyEvent.key();
    const KeySym sym = key.sym();
    const KeyStates states = key.states();
    const bool shift = states.test(KeyState::Shift);

    if (states.test(KeyState::Ctrl) || states.test(KeyState::Alt) ||
        states.test(KeyState::Super) || states.test(KeyState::Hyper)) {
        last_ = Last::Unknown;
        return;
    }
    if (sym == FcitxKey_Shift_L || sym == FcitxKey_Shift_R) {
        return;
    }

    char ch = asciiLetter(sym);
    char rawCh = 0;
    if (ch) {
        rawCh = ch;
        if (sym >= 0x41 && sym <= 0x5a) {
            rawCh = static_cast<char>(sym);
        } else if (shift) {
            rawCh = static_cast<char>(ch - 0x61 + 0x41);
        }
    }
    // Caps Lock 中は大文字と小文字が逆に届く。戻しておけば日本語として読める。
    const bool capsLock = keyEvent.rawKey().states().test(KeyState::CapsLock);
    if (rawCh && capsLock) {
        rawCh = static_cast<char>(rawCh ^ 0x20);
    }

    if (converting_) {
        if (sym == FcitxKey_Up ||
            (sym == FcitxKey_Tab && shift) ||
            sym == FcitxKey_ISO_Left_Tab) {
            prevCandidate();
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_space || sym == FcitxKey_Tab ||
            sym == FcitxKey_Down) {
            nextCandidate();
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_Return || sym == FcitxKey_KP_Enter) {
            commitCurrent();
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_Escape) {
            record("cancel_convert", {});
            converting_ = false;
            candidates_.clear();
            updateUI();
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_BackSpace) {
            record("cancel_convert", {});
            converting_ = false;
            candidates_.clear();
            updateUI();
            keyEvent.filterAndAccept();
            return;
        }
        const int idx = key.keyListIndex(selectionKeys());
        if (idx >= 0) {
            selectCandidate(idx);
            keyEvent.filterAndAccept();
            return;
        }
        if (rawCh) {
            commitCurrent();
            feedChar(rawCh, capsLock);
            keyEvent.filterAndAccept();
            return;
        }
        const bool japanese = !currentText().empty() && !isAscii(currentText().back());
        commitCurrent();
        // 変換した日本語に続くかっこは、入力の続きとして全角にする。
        if (japanese && (sym == FcitxKey_parenleft || sym == FcitxKey_parenright)) {
            feedChar(static_cast<char>(sym));
            keyEvent.filterAndAccept();
        } else if (commitPunctuation(sym)) {
            keyEvent.filterAndAccept();
        } else {
            wideParen_ = wideParen_ && sym != FcitxKey_parenleft;
            last_ = Last::Other;
        }
        return;
    }

    const bool composing = !rawInput_.empty();
    if (composing) {
        if (sym == FcitxKey_Tab) {
            startConversion(true);
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_space) {
            if (!rawInput_.empty() &&
                (previewIsLatin() || shouldCommitLatinOnSpace()) &&
                engine_->fixTypos(rawInput_).empty() && !engine_->isUserWord(rawInput_)) {
                commitCurrent(true);
            } else {
                startConversion(false);
            }
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_Return || sym == FcitxKey_KP_Enter) {
            commitCurrent();
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_Escape) {
            record("cancel", {});
            clearAll();
            updateUI();
            keyEvent.filterAndAccept();
            return;
        }
        if (sym == FcitxKey_BackSpace) {
            if (!rawInput_.empty()) {
                rawInput_.pop_back();
                capsMask_.pop_back();
            }
            updateUI();
            keyEvent.filterAndAccept();
            return;
        }
        if (rawCh) {
            feedChar(rawCh, capsLock);
            keyEvent.filterAndAccept();
            return;
        }
        if (const char d = asciiDigit(sym)) {
            feedChar(d);
            keyEvent.filterAndAccept();
            return;
        }
        if (const char p = punctuationChar(sym)) {
            feedChar(p);
            keyEvent.filterAndAccept();
            return;
        }
        if (const char s = asciiSymbol(sym)) {
            feedChar(s);
            keyEvent.filterAndAccept();
            return;
        }
        keyEvent.filterAndAccept();
        return;
    }

    if (rawCh) {
        feedChar(rawCh, capsLock);
        keyEvent.filterAndAccept();
        return;
    }
    if (commitPunctuation(sym)) {
        keyEvent.filterAndAccept();
        return;
    }
    // Not composing: let normal keys reach the application.
    if (sym == FcitxKey_space || sym == FcitxKey_Return || asciiDigit(sym) ||
        asciiSymbol(sym)) {
        last_ = Last::Other;
    } else if (!key.isModifier() &&
               (sym != FcitxKey_BackSpace || last_ == Last::Other ||
                ic_->capabilityFlags().test(CapabilityFlag::SurroundingText))) {
        // カーソルが動いたかもしれない。周辺の文字がわからないアプリでは、
        // 日本語を少し消しただけなら日本語の続きとみなす。
        last_ = Last::Unknown;
    }
    // 確定した直後の打ち直しを履歴から見つけられるよう、回数だけ数える。
    if (sym == FcitxKey_BackSpace) {
        ++backspaces_;
    } else if (sym == FcitxKey_parenleft) {
        wideParen_ = false;
    }
}

// 日本語の続きなら、句読点を全角でそのまま確定する。
bool OmakanaState::commitPunctuation(KeySym sym) {
    const std::string_view text = widePunctuation(sym);
    if (text.empty() || last_ == Last::Other ||
        (last_ == Last::Unknown && !followsJapanese(ic_))) {
        return false;
    }
    ic_->commitString(std::string(text));
    last_ = Last::Japanese;
    return true;
}

void OmakanaState::reset() {
    last_ = Last::Unknown;
    clearAll();
    updateUI();
}

void OmakanaState::clearAll() {
    rawInput_.clear();
    capsMask_.clear();
    candidates_.clear();
    selected_ = 0;
    converting_ = false;
}

// 英字として出すときの文字列。Caps Lock 中に打った字は、打ったとおり大文字にする。
std::string OmakanaState::latinText() const {
    std::string text = rawInput_;
    for (size_t i = 0; i < text.size(); ++i) {
        if (capsMask_[i] == '1') {
            text[i] = static_cast<char>(text[i] ^ 0x20);
        }
    }
    return text;
}

void OmakanaState::feedChar(char c, bool capsLock) {
    converting_ = false;
    candidates_.clear();
    selected_ = 0;
    rawInput_.push_back(c);
    capsMask_.push_back(capsLock ? '1' : '0');
    updateUI();
}

bool OmakanaState::previewIsLatin() const {
    return corePreviewLatin(rawInput_);
}

bool OmakanaState::shouldCommitLatinOnSpace() const {
    return !rawInput_.empty() && coreShouldCommitLatin(rawInput_);
}

bool OmakanaState::shouldDefaultToLatin() const {
    return coreShouldDefaultLatin(rawInput_, hasLatinContext(ic_));
}

void OmakanaState::startConversion(bool preferLatin) {
    if (converting_) {
        return;
    }
    const std::string hira =
        matchClosingParen(coreRomajiConvert(rawInput_, true), wideParen_);
    if (hira.empty() && rawInput_.empty()) {
        updateUI();
        return;
    }
    const std::string kata = coreHiraToKata(hira);
    const bool defaultLatin = shouldDefaultToLatin();
    const std::string latin = latinText();
    candidates_.clear();
    std::string misread;
    const std::string llm = engine_->convertReading(hira, &misread);
    // 打ち間違いを直せるなら、それを先頭にする。元の入力もその後に残す。
    // 元のままでも読める入力では、変換がうまくいったようなら直した案を2番目にする。
    bool suggestion = false;
    const auto fixes = engine_->fixTypos(rawInput_, &suggestion);
    if (suggestion && misread.empty()) {
        addUnique(candidates_, llm);
    }
    for (const auto &fix : fixes) {
        const std::string fixed =
            matchClosingParen(coreRomajiConvert(fix, true), wideParen_);
        const std::string text = engine_->convertReading(fixed);
        addUnique(candidates_, text.empty() ? fixed : text);
        if (&fix == &fixes.front() && shouldCommitLatinOnSpace()) {
            addUnique(candidates_, latin);
        }
    }
    // 英単語の直後でも、Space は日本語を先頭にする。Tab は英語を先頭にする。
    if (defaultLatin && preferLatin && (fixes.empty() || suggestion)) {
        std::erase(candidates_, latin);
        candidates_.insert(candidates_.begin(), latin);
    }
    addUnique(candidates_, llm);
    addUnique(candidates_, misread);
    if (defaultLatin) {
        addUnique(candidates_, latin);
    }
    for (const auto &w : engine_->homophones().alternatives(
             hira, llm, engine_->learning().words())) {
        addUnique(candidates_, w);
    }
    addUnique(candidates_, kata);
    for (const auto &w : engine_->englishForKatakana(kata)) {
        addUnique(candidates_, w);
    }
    if (llm != kata) {
        for (const auto &w : engine_->englishForKatakana(llm)) {
            addUnique(candidates_, w);
        }
    }
    addUnique(candidates_, hira);
    addUnique(candidates_, latin);
    addUnique(candidates_, rawInput_);
    // 利用者の辞書の語、その前に、同じ読みで前に選んだ候補を置く。
    if (!(defaultLatin && preferLatin)) {
        auto first = engine_->userCandidates(hira);
        if (const std::string chosen = engine_->learning().chosen(hira); !chosen.empty()) {
            first.insert(first.begin(), chosen);
        }
        for (auto it = first.rbegin(); it != first.rend(); ++it) {
            std::erase(candidates_, *it);
            candidates_.insert(candidates_.begin(), *it);
        }
    }
    if (candidates_.empty()) {
        candidates_.push_back(hira.empty() ? rawInput_ : hira);
    }
    selected_ = 0;
    converting_ = true;
    updateUI();
}

void OmakanaState::nextCandidate() {
    if (candidates_.empty()) {
        return;
    }
    selected_ = (selected_ + 1) % static_cast<int>(candidates_.size());
    updateUI();
}

void OmakanaState::prevCandidate() {
    if (candidates_.empty()) {
        return;
    }
    const int n = static_cast<int>(candidates_.size());
    selected_ = (selected_ + n - 1) % n;
    updateUI();
}

void OmakanaState::selectCandidate(int idx) {
    if (!converting_ || idx < 0 || idx >= static_cast<int>(candidates_.size())) {
        return;
    }
    selected_ = idx;
    commitCurrent();
}

void OmakanaState::record(const char *event, const std::string &text) {
    const unsigned backspaces = std::exchange(backspaces_, 0);
    // パスワード欄などの入力は残さない。
    if (rawInput_.empty() ||
        ic_->capabilityFlags().testAny(CapabilityFlag::PasswordOrSensitive)) {
        return;
    }
    HistoryEntry entry;
    entry.event = event;
    entry.raw = rawInput_;
    entry.text = text;
    if (converting_) {
        entry.candidates = candidates_;
        entry.selected = selected_;
    }
    entry.backspaces = backspaces;
    entry.app = ic_->program();
    appendHistory(entry);
    if (converting_ && selected_ > 0 && !text.empty()) {
        engine_->learn(rawInput_, candidates_.front(), text);
    }
}

std::string OmakanaState::currentText() {
    if (converting_ && selected_ >= 0 &&
        selected_ < static_cast<int>(candidates_.size())) {
        return candidates_[static_cast<size_t>(selected_)];
    }
    if (previewIsLatin()) {
        return latinText();
    }
    const std::string hira =
        matchClosingParen(coreRomajiConvert(rawInput_, true), wideParen_);
    if (!rawInput_.empty() && shouldCommitLatinOnSpace()) {
        return latinText();
    }
    return hira;
}

void OmakanaState::commitCurrent(bool withSpace) {
    std::string text = currentText();
    record("commit", text);
    const size_t wide = text.rfind(kWideOpen);
    const size_t narrow = text.rfind('(');
    if (wide != std::string::npos || narrow != std::string::npos) {
        wideParen_ = narrow == std::string::npos ||
                     (wide != std::string::npos && wide > narrow);
    }
    clearAll();
    if (!text.empty()) {
        if (withSpace) {
            text.push_back(' ');
        }
        ic_->commitString(text);
        last_ = isAscii(text.back()) ? Last::Other : Last::Japanese;
    }
    updateUI();
}

void OmakanaState::updateUI() {
    ic_->inputPanel().reset();

    std::string display;
    if (converting_ && selected_ >= 0 &&
        selected_ < static_cast<int>(candidates_.size())) {
        display = candidates_[static_cast<size_t>(selected_)];
    } else if (previewIsLatin()) {
        display = latinText();
    } else {
        display = matchClosingParen(coreRomajiDisplay(rawInput_), wideParen_);
    }

    if (!display.empty()) {
        Text preedit;
        preedit.append(display);
        preedit.setCursor(static_cast<int>(display.size()));
        if (ic_->capabilityFlags().test(CapabilityFlag::Preedit)) {
            ic_->inputPanel().setClientPreedit(preedit);
        } else {
            ic_->inputPanel().setPreedit(preedit);
        }

        if (converting_ && !candidates_.empty()) {
            auto candidate = std::make_unique<CommonCandidateList>();
            candidate->setSelectionKey(selectionKeys());
            candidate->setCursorPositionAfterPaging(
                CursorPositionAfterPaging::ResetToFirst);
            candidate->setPageSize(
                engine_->instance()->globalConfig().defaultPageSize());
            for (int i = 0; i < static_cast<int>(candidates_.size()); ++i) {
                candidate->append<OmakanaCandidate>(
                    engine_, i, candidates_[static_cast<size_t>(i)]);
            }
            candidate->setGlobalCursorIndex(selected_);
            ic_->inputPanel().setCandidateList(std::move(candidate));
        }
    }

    ic_->updatePreedit();
    ic_->updateUserInterface(UserInterfaceComponent::InputPanel);
}

} // namespace fcitx

FCITX_ADDON_FACTORY_V2(omakana, fcitx::OmakanaEngineFactory);
