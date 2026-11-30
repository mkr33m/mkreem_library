#ifndef next_pairing_HPP
#define next_pairing_HPP

#include <vector>

/*
verify
・https://atcoder.jp/contests/abc236/tasks/abc236_d
*/

template <typename T>
bool next_pairing(std::vector<T>& vec) {
    const int N = (int)vec.size();
    std::vector<bool> used(N, false);
    int largest = -1;
    for (int i = N - 1; i >= 0; --i) {
        int current = (int)vec[i];
        used[current] = true;
        if (current > largest) {
            largest = current;
        }
        if (i % 2 == 0 || current == largest) {
            continue;
        }
        int next = current + 1;
        while (!used[next]) {
            ++next;
        }
        vec[i] = next;
        used[next] = false;
        int j = i + 1;
        for (int x = 0; x < N; ++x) {
            if (used[x]) {
                vec[j++] = x;
            }
        }
        return true;
    }
    return false;
}

#endif // next_pairing_HPP
