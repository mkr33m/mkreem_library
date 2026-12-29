#ifndef DYNAMIC_TREE_TEST_IO_HPP
#define DYNAMIC_TREE_TEST_IO_HPP

#include "../../../Others/FastIO.hpp"
#include <algorithm>

// まだ読んでいない整数の個数の下限を使い、可変長の操作も先読みする。
class TreeInput {
    alignas(64) unsigned data[4096];
    FastIO& io;
    int remaining, pos = 0, len = 0;

public:
    TreeInput(FastIO& io, int count) : io(io), remaining(count) {}
    void extend(int count) { remaining += count; }
    int next() {
        if (pos == len) {
            len = std::min(4096, remaining);
            io.read_n(data, len);
            pos = 0;
        }
        --remaining;
        return int(data[pos++]);
    }
};
#endif // DYNAMIC_TREE_TEST_IO_HPP
