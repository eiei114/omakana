#include "history.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>

namespace {

std::string historyDir() {
    if (const char *state = std::getenv("XDG_STATE_HOME"); state && *state == '/') {
        return std::string(state) + "/omakana";
    }
    const char *home = std::getenv("HOME");
    return home && *home ? std::string(home) + "/.local/state/omakana" : std::string();
}

void appendString(std::string &out, const std::string &s) {
    out.push_back('"');
    for (const char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(ch);
        } else if (c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "\\u%04x", c);
            out += buf;
        } else {
            out.push_back(ch);
        }
    }
    out.push_back('"');
}

// appendString が書いた文字列を at (開きの引用符) から読む。at は閉じの引用符の次へ進む。
bool parseString(const std::string &line, size_t &at, std::string &out) {
    out.clear();
    if (at >= line.size() || line[at] != '"') {
        return false;
    }
    for (++at; at < line.size(); ++at) {
        if (line[at] == '"') {
            ++at;
            return true;
        }
        if (line[at] != '\\') {
            out.push_back(line[at]);
            continue;
        }
        if (++at >= line.size()) {
            return false;
        }
        if (line[at] == 'u') {
            if (at + 4 >= line.size()) {
                return false;
            }
            out.push_back(static_cast<char>(std::strtol(line.substr(at + 1, 4).c_str(), nullptr, 16)));
            at += 4;
        } else {
            out.push_back(line[at]);
        }
    }
    return false;
}

// 値の先頭の位置。文字列の中の引用符は必ずエスケープされるので、キーと取り違えない。
size_t valueOf(const std::string &line, const char *key) {
    const std::string pattern = std::string("\"") + key + "\":";
    const size_t at = line.find(pattern);
    return at == std::string::npos ? at : at + pattern.size();
}

bool parseEntry(const std::string &line, HistoryEntry &entry) {
    size_t at = valueOf(line, "selected");
    if (at == std::string::npos) {
        return false;
    }
    entry.selected = std::atoi(line.c_str() + at);
    if (entry.selected <= 0) {
        return false;
    }
    if (!parseString(line, at = valueOf(line, "event"), entry.event) || entry.event != "commit" ||
        !parseString(line, at = valueOf(line, "raw"), entry.raw) ||
        !parseString(line, at = valueOf(line, "text"), entry.text)) {
        return false;
    }
    at = valueOf(line, "candidates");
    if (at == std::string::npos || at >= line.size() || line[at] != '[') {
        return false;
    }
    std::string candidate;
    while (++at < line.size() && parseString(line, at, candidate)) {
        entry.candidates.push_back(candidate);
        if (at >= line.size() || line[at] != ',') {
            break;
        }
    }
    return !entry.candidates.empty();
}

} // namespace

bool historyEnabled() {
    if (const char *env = std::getenv("OMAKANA_HISTORY"); env && *env) {
        return std::strcmp(env, "1") == 0;
    }
    const std::string dir = historyDir();
    std::error_code ec;
    return !dir.empty() && std::filesystem::exists(dir + "/enabled", ec);
}

std::vector<HistoryEntry> loadChoices() {
    std::vector<HistoryEntry> out;
    const std::string dir = historyDir();
    if (dir.empty()) {
        return out;
    }
    std::vector<std::string> files;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (name.starts_with("history-") && name.ends_with(".jsonl")) {
            files.push_back(it->path().string());
        }
    }
    std::sort(files.begin(), files.end()); // 名前の年月順
    for (const auto &file : files) {
        std::ifstream in(file);
        std::string line;
        while (std::getline(in, line)) {
            HistoryEntry entry;
            if (parseEntry(line, entry)) {
                out.push_back(std::move(entry));
            }
        }
    }
    return out;
}

void appendHistory(const HistoryEntry &entry) {
    if (!historyEnabled()) {
        return;
    }
    const std::string dir = historyDir();
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(dir).parent_path(), ec);
    mkdir(dir.c_str(), 0700);

    const std::time_t now = std::time(nullptr);
    std::tm tm = {};
    localtime_r(&now, &tm);
    char ts[40];
    char month[16];
    std::strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S%z", &tm);
    std::strftime(month, sizeof(month), "%Y-%m", &tm);

    std::string line = "{\"ts\":";
    appendString(line, ts);
    line += ",\"event\":";
    appendString(line, entry.event);
    line += ",\"raw\":";
    appendString(line, entry.raw);
    line += ",\"text\":";
    appendString(line, entry.text);
    line += ",\"candidates\":[";
    for (size_t i = 0; i < entry.candidates.size(); ++i) {
        if (i) {
            line.push_back(',');
        }
        appendString(line, entry.candidates[i]);
    }
    line += "],\"selected\":" + std::to_string(entry.selected);
    line += ",\"backspaces\":" + std::to_string(entry.backspaces);
    line += ",\"app\":";
    appendString(line, entry.app);
    line += "}\n";

    const std::string path = dir + "/history-" + month + ".jsonl";
    const int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0) {
        return;
    }
    // 1回の write で追記し、行が混ざらないようにする。
    [[maybe_unused]] const ssize_t written = write(fd, line.data(), line.size());
    close(fd);
}
