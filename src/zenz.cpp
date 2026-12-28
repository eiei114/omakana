#include "zenz.h"

#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

constexpr size_t kMaxTokens = 256; // プロンプト + 生成

bool fail(std::string *error, const std::string &message) {
    if (error) {
        *error = message;
    }
    return false;
}

} // namespace

template <class T> bool Zenz::Buffer<T>::allocate(uint64_t count) {
    // 壊れたモデルから異常な個数が返っても確保しない (上限 1 GiB)。
    if (count > (uint64_t{1} << 30) / sizeof(T)) {
        return false;
    }
    const size_t bytes = (static_cast<size_t>(count) * sizeof(T) + 63) / 64 * 64 + 64;
    data.reset(static_cast<T *>(std::aligned_alloc(64, bytes)));
    if (!data) {
        return false;
    }
    std::memset(data.get(), 0, bytes);
    size = static_cast<size_t>(count);
    return true;
}

Zenz::~Zenz() {
    if (gguf_) {
        munmap(const_cast<uint8_t *>(gguf_), ggufSize_);
    }
}

bool Zenz::load(const std::string &ggufPath, std::string *error) {
    const int fd = open(ggufPath.c_str(), O_RDONLY | O_CLOEXEC);
    struct stat st = {};
    if (fd < 0 || fstat(fd, &st) != 0 || st.st_size <= 0) {
        if (fd >= 0) {
            close(fd);
        }
        return fail(error, "cannot open gguf: " + ggufPath);
    }
    void *map = mmap(nullptr, static_cast<size_t>(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED) {
        return fail(error, "cannot map gguf: " + ggufPath);
    }
    gguf_ = static_cast<const uint8_t *>(map);
    ggufSize_ = static_cast<size_t>(st.st_size);

    uint64_t counts[4] = {};
    if (zenz3_sizes(gguf_, ggufSize_, counts, 4) != 1) {
        return fail(error, "zenz3_sizes failed");
    }
    if (!q_.allocate(counts[0]) || !f_.allocate(counts[1]) || !v_.allocate(counts[2]) ||
        !scratch_.allocate(counts[3])) {
        return fail(error, "cannot allocate engine buffers");
    }
    if (zenz3_init(gguf_, ggufSize_, q_.data.get(), q_.size, f_.data.get(), f_.size, v_.data.get(), v_.size) != 1) {
        return fail(error, "zenz3_init failed");
    }
    ready_ = true;
    return true;
}

std::string Zenz::convert(const std::string &readingKatakana) {
    if (!ready_ || readingKatakana.empty()) {
        return {};
    }
    // Zenz prompt format: U+EE00 + reading (katakana) + U+EE01.
    const std::string prompt = "\xEE\xB8\x80" + readingKatakana + "\xEE\xB8\x81";

    uint32_t ids[kMaxTokens];
    const int32_t promptCount =
        zenz3_tokenize(gguf_, ggufSize_, v_.data.get(), v_.size, reinterpret_cast<const uint8_t *>(prompt.data()),
                  prompt.size(), ids, kMaxTokens) - 1;
    if (promptCount <= 0 || promptCount >= static_cast<int32_t>(kMaxTokens)) {
        return {};
    }
    const uint32_t budget = static_cast<uint32_t>(kMaxTokens) - static_cast<uint32_t>(promptCount);
    uint32_t generated[kMaxTokens];
    const int32_t count = zenz3_generate(gguf_, ggufSize_, q_.data.get(), q_.size, f_.data.get(), f_.size,
                                    scratch_.data.get(), scratch_.size, ids, static_cast<size_t>(promptCount),
                                    budget, generated, kMaxTokens) - 1;
    if (count <= 0 || static_cast<uint32_t>(count) >= budget) {
        return {}; // エラー、または EOS の前に上限へ達した
    }
    uint8_t text[4096];
    const int32_t length = zenz3_detokenize(gguf_, ggufSize_, v_.data.get(), v_.size, generated,
                                       static_cast<size_t>(count), text, sizeof(text)) - 1;
    if (length <= 0) {
        return {};
    }
    const std::string out(reinterpret_cast<const char *>(text), static_cast<size_t>(length));
    const char *space = " \t\r\n\v\f";
    const size_t begin = out.find_first_not_of(space);
    if (begin == std::string::npos) {
        return {};
    }
    return out.substr(begin, out.find_last_not_of(space) - begin + 1);
}
