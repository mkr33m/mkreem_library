#ifndef RunLengthEncoding_HPP
#define RunLengthEncoding_HPP

#include <cassert>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// 同じ値が続く極大半開区間 [l, r) ごとに f(value, l, r) を呼ぶ。
template<class A, class F>
void for_each_run(const A& a, F&& f) {
    assert(a.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
    int n = static_cast<int>(a.size());
    for (int l = 0, r; l < n; l = r) {
        r = l + 1;
        while (r < n && a[l] == a[r]) ++r;
        f(a[l], l, r);
    }
}

template<class A>
auto run_length_encode(const A& a) {
    std::vector<std::pair<typename A::value_type, int>> runs;
    for_each_run(a, [&](const auto& value, int l, int r) { runs.emplace_back(value, r - l); });
    return runs;
}

template<class Result = void, class T, class Count>
auto run_length_decode(const std::vector<std::pair<T, Count>>& runs) {
    using Default = std::conditional_t<std::is_same_v<T, char>, std::string, std::vector<T>>;
    std::conditional_t<std::is_void_v<Result>, Default, Result> a;
    std::size_t n = 0;
    for (const auto& run : runs) {
        assert(run.second >= 0 && static_cast<unsigned __int128>(run.second) <= a.max_size() - n);
        n += run.second;
    }
    a.reserve(n);
    for (const auto& run : runs) a.insert(a.end(), run.second, run.first);
    return a;
}

#endif // RunLengthEncoding_HPP
