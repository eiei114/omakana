#pragma once

#include <cstddef>
#include <cstdint>

extern "C" {
int32_t omakana_romaji_convert(const uint8_t *raw, size_t raw_len, uint8_t *out,
                             size_t out_cap, int32_t flush);
int32_t omakana_romaji_display(const uint8_t *raw, size_t raw_len, uint8_t *out,
                             size_t out_cap);
int32_t omakana_hira_to_kata(const uint8_t *input, size_t input_len,
                           uint8_t *out, size_t out_cap);
// 打ち間違いを直した案。1行に「直し方の点数 TAB 案」。
int32_t omakana_typo_fixes(const uint8_t *raw, size_t raw_len, uint8_t *out,
                         size_t out_cap);
int32_t omakana_preview_is_latin(const uint8_t *raw, size_t raw_len);
int32_t omakana_should_commit_latin_on_space(const uint8_t *raw, size_t raw_len);
int32_t omakana_should_default_latin(const uint8_t *raw, size_t raw_len,
                                   int32_t has_latin_context);
int32_t omakana_is_known_english(const uint8_t *raw, size_t raw_len);
}
