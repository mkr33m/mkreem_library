#ifndef UnionFindWithData_HPP
#define UnionFindWithData_HPP

#include "UnionFind.hpp"
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

// 可換モノイドの値を成分ごとに管理する。頂点別の値は保持しない。
template <class Monoid>
class UnionFindWithData : private UnionFind {
public:
    using T = typename Monoid::S;

private:
    std::vector<T> data_;

public:
    using UnionFind::vertex_count;
    using UnionFind::component_count;
    using UnionFind::connected;
    using UnionFind::is_root;
    using UnionFind::root;
    using UnionFind::leader;
    using UnionFind::same;
    using UnionFind::size;
    using UnionFind::roots;
    using UnionFind::component_ids;
    using UnionFind::groups;

    explicit UnionFindWithData(int n = 0) { reset(n); }
    explicit UnionFindWithData(std::vector<T> values) { reset(std::move(values)); }

    void reset(int n) {
        UnionFind::reset(n);
        data_.assign(n, Monoid::e());
    }
    void reset(std::vector<T> values) {
        if (values.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("UnionFindWithData: too many values");
        UnionFind::reset(static_cast<int>(values.size()));
        data_ = std::move(values);
    }

    std::pair<int, int> merge_info(int u, int v) {
        auto result = UnionFind::merge_info(u, v);
        auto [keep, absorbed] = result;
        if (absorbed != -1) data_[keep] = Monoid::op(data_[keep], data_[absorbed]);
        return result;
    }
    int merge(int u, int v) { return merge_info(u, v).first; }
    bool unite(int u, int v) { return merge_info(u, v).second != -1; }

    T component_data(int v) { return data_[root(v)]; }
    void apply(int v, const T& x) {
        int r = root(v);
        data_[r] = Monoid::op(data_[r], x);
    }
    void set_component_data(int v, const T& x) { data_[root(v)] = x; }
};

#endif // UnionFindWithData_HPP
