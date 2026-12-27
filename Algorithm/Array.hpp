#ifndef MKREEM_ARRAY_HPP
#define MKREEM_ARRAY_HPP

#include "Compression.hpp"
#include "OccurrenceIndex.hpp"
#include <stdexcept>

// 異なる値の昇順の一覧と、各値が現れた添字の昇順の一覧を返す。
template<class T>
std::pair<std::vector<T>, std::vector<std::vector<int>>>
occurrence_positions(const std::vector<T>& a) {
    auto [id, keys] = compress_with_values(a);
    std::vector<std::vector<int>> groups(keys.size());
    for (int i = 0; i < int(id.size()); ++i) groups[id[i]].push_back(i);
    return {std::move(keys), std::move(groups)};
}

// 分割位置は非減少。切れ目が重なる場合も空の列を残す。
template<class Sequence>
std::vector<Sequence> split_at(const Sequence& a, const std::vector<int>& cuts) {
    int n = compression_detail::size_of(a.size());
    std::vector<Sequence> out;
    out.reserve(cuts.size() + 1);
    int last = 0;
    for (int r : cuts) {
        if (r < last || r > n) throw std::invalid_argument("split_at: invalid cut");
        out.emplace_back(a.begin() + last, a.begin() + r);
        last = r;
    }
    out.emplace_back(a.begin() + last, a.end());
    return out;
}

template<class Sequence>
Sequence concatenate(const std::vector<Sequence>& rows) {
    Sequence out;
    std::size_t n = 0;
    for (const auto& row : rows) {
        if (row.size() > out.max_size() - n) throw std::length_error("concatenate");
        n += row.size();
    }
    out.reserve(n);
    for (const auto& row : rows) out.insert(out.end(), row.begin(), row.end());
    return out;
}

template<class Sequence>
std::vector<Sequence> transpose(const std::vector<Sequence>& rows) {
    if (rows.empty()) return {};
    const auto width = rows.front().size();
    for (const auto& row : rows)
        if (row.size() != width) throw std::invalid_argument("transpose: ragged rows");
    std::vector<Sequence> out(width);
    for (auto& col : out) col.reserve(rows.size());
    for (const auto& row : rows)
        for (std::size_t j = 0; j < width; ++j) out[j].push_back(row[j]);
    return out;
}

#endif // MKREEM_ARRAY_HPP
