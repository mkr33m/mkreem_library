#ifndef LIS_HPP
#define LIS_HPP

#include <algorithm>
#include <vector>

template<typename T, bool strict = true>
int LIS(const std::vector<T>& A) {
    std::vector<T> tails;
    tails.reserve(A.size());
    for (const T& x : A) {
        auto it = strict ? std::lower_bound(tails.begin(), tails.end(), x)
                         : std::upper_bound(tails.begin(), tails.end(), x);
        if (it == tails.end()) {
            tails.push_back(x);
        } else {
            *it = x;
        }
    }
    return (int)tails.size();
}

#endif // LIS_HPP