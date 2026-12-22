#ifndef PotentializedUnionFindWithData_HPP
#define PotentializedUnionFindWithData_HPP

#include "Potentialized_UnionFind.hpp"
#include <limits>

namespace potentialized_uf_detail {

template<class Monoid>
struct ComponentData {
    std::vector<typename Monoid::S> data;
    void join(int parent, int child) {
        data[parent] = Monoid::op(data[parent], data[child]);
    }
};

} // namespace potentialized_uf_detail

// Monoid は可換モノイド。集約値はポテンシャルの基準点の変更に依存しない。
template<class Group, class Monoid>
class PotentializedUnionFindWithData
    : public potentialized_uf_detail::Base<Group, potentialized_uf_detail::ComponentData<Monoid>> {
public:
    using T = typename Monoid::S;

    explicit PotentializedUnionFindWithData(int n = 0) { reset(n); }
    explicit PotentializedUnionFindWithData(std::vector<T> values) { reset(std::move(values)); }
    void reset(int n) {
        this->init(n);
        this->extra().data.assign(n, Monoid::e());
    }
    void reset(std::vector<T> values) {
        if (values.size() > std::size_t(std::numeric_limits<int>::max())) {
            throw std::length_error("PotentializedUnionFindWithData: too many values");
        }
        this->init(int(values.size()));
        this->extra().data = std::move(values);
    }

    T component_data(int v) { return this->extra().data[this->root(v)]; }
    void apply(int v, const T& value) {
        auto& data = this->extra().data;
        int r = this->root(v);
        data[r] = Monoid::op(data[r], value);
    }
    void set_component_data(int v, const T& value) {
        this->extra().data[this->root(v)] = value;
    }
};

#endif // PotentializedUnionFindWithData_HPP
