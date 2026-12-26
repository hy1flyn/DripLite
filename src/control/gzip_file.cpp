// gzip_file: compress one file with gzip at the requested level.
// Usage: gzip_file <input> <output> [level 1-9]
#include <zlib.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: gzip_file <input> <output> [level]\n");
        return 2;
    }
    int level = argc > 3 ? std::atoi(argv[3]) : 9;
    if (level < 1) level = 1;
    if (level > 9) level = 9;
    std::FILE* input = std::fopen(argv[1], "rb");
    if (!input) {
        std::fprintf(stderr, "gzip_file: cannot open %s\n", argv[1]);
        return 1;
    }
    const std::string mode = "wb" + std::to_string(level);
    gzFile output = gzopen(argv[2], mode.c_str());
    if (!output) {
        std::fclose(input);
        std::fprintf(stderr, "gzip_file: cannot create %s\n", argv[2]);
        return 1;
    }
    std::vector<char> buffer(1 << 20);
    int result = 0;
    for (;;) {
        const size_t read = std::fread(buffer.data(), 1, buffer.size(), input);
        if (read > 0 && gzwrite(output, buffer.data(), static_cast<unsigned>(read)) != static_cast<int>(read)) {
            result = 1;
            break;
        }
        if (read < buffer.size()) {
            if (std::ferror(input)) result = 1;
            break;
        }
    }
    if (gzclose(output) != Z_OK) result = 1;
    std::fclose(input);
    return result;
}
