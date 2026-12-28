// 推論の結果が llama.cpp と同じか確かめる。golden.tsv の最後の列が llama.cpp の出力。
//   build/model_test model.gguf tests/golden.tsv
#include "../src/zenz.h"

#include <cstdio>
#include <fstream>
#include <string>

int main(int argc, char **argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: model_test model.gguf golden.tsv\n");
        return 2;
    }
    Zenz zenz;
    std::string error;
    if (!zenz.load(argv[1], &error)) {
        std::fprintf(stderr, "cannot load %s: %s\n", argv[1], error.c_str());
        return 1;
    }
    std::ifstream in(argv[2]);
    std::string line;
    int total = 0;
    int wrong = 0;
    while (std::getline(in, line)) {
        const size_t first = line.find('\t');
        const size_t last = line.rfind('\t');
        if (first == std::string::npos || first == last) {
            continue;
        }
        const std::string reading = line.substr(0, first);
        const std::string want = line.substr(last + 1);
        const std::string got = zenz.convert(reading);
        ++total;
        if (got != want) {
            ++wrong;
            std::printf("%s: want %s, got %s\n", reading.c_str(), want.c_str(), got.c_str());
        }
    }
    std::printf("%d readings, %d differ\n", total, wrong);
    return total == 0 || wrong != 0;
}
