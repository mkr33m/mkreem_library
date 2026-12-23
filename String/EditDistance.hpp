#ifndef EditDistance_HPP
#define EditDistance_HPP

#include <cassert>
#include <utility>
#include <vector>
#include "detail/sequence_dp.hpp"

// 挿入・削除・置換が各 1 の Levenshtein 距離。
template<class A, class B>
int edit_distance(const A& a, const B& b) {
    namespace seq = mkreem_sequence_detail;
    return seq::orient(seq::view(a), seq::view(b), [](auto x, auto y, bool) {
        return seq::distance<true>(x, y);
    });
}

// 距離が limit を超えた場合は limit + 1 を返す。
template<class A, class B>
int edit_distance_bounded(const A& a, const B& b, int limit) {
    assert(limit >= 0);
    namespace seq = mkreem_sequence_detail;
    return seq::orient(seq::view(a), seq::view(b), [&](auto x, auto y, bool) {
        return seq::distance<true>(x, y, limit);
    });
}

enum class EditOperation { Match, Replace, Insert, Erase };
struct EditStep {
    EditOperation op;
    int i, j; // 入力列・目標列の元の添字。消費しない側は -1。
};

// 一致も含めて左から順に走査できる最短編集列を 1 つ返す。
template<class A, class B>
std::vector<EditStep> edit_script(const A& a, const B& b) {
    namespace seq = mkreem_sequence_detail;
    const auto& s = seq::view(a);
    const auto& t = seq::view(b);
    std::vector<EditStep> result;
    seq::orient(s, t, [&](auto x, auto y, bool flip) {
        result.reserve(x.size());
        auto emit = [&](int i, int j) {
            if (flip) std::swap(i, j);
            const auto op = i < 0 ? EditOperation::Insert : j < 0 ? EditOperation::Erase :
                            s[i] == t[j] ? EditOperation::Match : EditOperation::Replace;
            result.push_back({op, i, j});
        };
        seq::trace<true>(x, y, emit);
    });
    return result;
}

#endif // EditDistance_HPP
