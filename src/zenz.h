#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>

#include "zenz3.h"

// zenz の推論エンジン (engine/) を C ABI (zenz3.h) で呼ぶホスト。
class Zenz {
public:
    Zenz() = default;
    ~Zenz();
    Zenz(const Zenz &) = delete;
    Zenz &operator=(const Zenz &) = delete;

    bool load(const std::string &ggufPath, std::string *error = nullptr);
    bool loaded() const { return ready_; }
    // 最後 (EOS) まで生成できなければ空文字列を返す。途中で切れた結果は返さない。
    std::string convert(const std::string &readingKatakana);

private:
    template <class T> struct Buffer {
        struct Free {
            void operator()(T *p) const { std::free(p); }
        };
        std::unique_ptr<T, Free> data;
        size_t size = 0;
        bool allocate(uint64_t count);
    };

    const uint8_t *gguf_ = nullptr;
    size_t ggufSize_ = 0;
    Buffer<int8_t> q_;
    Buffer<float> f_;
    Buffer<uint32_t> v_;
    Buffer<float> scratch_;
    bool ready_ = false;
};
