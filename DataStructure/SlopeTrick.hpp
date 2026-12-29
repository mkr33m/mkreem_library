#ifndef SlopeTrick_HPP
#define SlopeTrick_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

// minimum + sum_{l in left} (l-x)+ + sum_{r in right} (x-r)+
// 常に max(left) <= min(right)。空の側に番兵は置かない。
template<class T = long long, class Sum = T>
class SlopeTrick {
    template<bool Left>
    struct Side {
        // 新しい端点になると分かっている挿入は単調スタックに積む。
        // それ以外は 4 分ヒープに入れ、根の交換を 1 回の下降で済ませる。
        std::vector<T> heap, edge;
        T offset{};

        static bool better(T a, T b) { return Left ? a > b : a < b; }
        bool empty() const { return heap.empty() && edge.empty(); }
        std::size_t size() const { return heap.size() + edge.size(); }
        bool use_edge() const {
            return heap.empty() || (!edge.empty() && !better(heap.front(), edge.back()));
        }
        T top() const { return (use_edge() ? edge.back() : heap.front()) + offset; }
        void clear() {
            heap.clear();
            edge.clear();
            offset = T{};
        }
        void reserve(std::size_t n) {
            heap.reserve(n);
            edge.reserve(n);
        }

        void down(std::size_t i, T x) {
            const std::size_t n = heap.size();
            while (4 * i + 1 < n) {
                std::size_t j = 4 * i + 1;
                if (j + 3 < n) {
                    const auto a = j + better(heap[j + 1], heap[j]);
                    const auto b = j + 2 + better(heap[j + 3], heap[j + 2]);
                    j = better(heap[b], heap[a]) ? b : a;
                } else {
                    for (auto k = j + 1; k < n; ++k)
                        if (better(heap[k], heap[j])) j = k;
                }
                if (!better(heap[j], x)) break;
                heap[i] = heap[j];
                i = j;
            }
            heap[i] = x;
        }

        void push_heap(T x) {
            std::size_t i = heap.size();
            heap.push_back(x);
            while (i) {
                const auto p = (i - 1) / 4;
                if (!better(x, heap[p])) break;
                heap[i] = heap[p];
                i = p;
            }
            heap[i] = x;
        }
        void push_top(T x) { edge.push_back(x - offset); }
        void push(T x) {
            const T key = x - offset;
            if (edge.empty() || !better(edge.back(), key)) edge.push_back(key);
            else push_heap(key);
        }
        void replace_top(T x) {
            if (use_edge()) {
                edge.pop_back();
                push(x);
            } else {
                down(0, x - offset);
            }
        }
        template<class F>
        void each(F f) const {
            for (T a : heap) f(a + offset);
            for (T a : edge) f(a + offset);
        }
        void build(const T* first, std::size_t n) {
            clear();
            heap.assign(first, first + n);
            for (auto i = (n + 2) / 4; i > 0; --i) down(i - 1, heap[i - 1]);
        }
    };

    Side<true> left;
    Side<false> right;
    Sum minimum{};

    // 同程度の大きさなら全折れ点を一度に分割する。
    void merge_bulk(const SlopeTrick& g) {
        const auto k = left.size() + g.left.size();
        std::vector<T> a;
        a.reserve(size() + g.size());
        auto append = [&](T x) { a.push_back(x); };
        left.each(append);
        g.left.each(append);
        right.each(append);
        g.right.each(append);
        if (k && k < a.size()) {
            std::nth_element(a.begin(), a.begin() + k, a.end());
            const T x = a[k]; // 和の最小点の一つ
            minimum = eval(x) + g.eval(x);
        } else {
            minimum += g.minimum;
        }
        left.build(a.data(), k);
        right.build(a.data() + k, a.size() - k);
    }

public:
    std::size_t size() const { return left.size() + right.size(); }
    void reserve(std::size_t n) {
        left.reserve(n);
        right.reserve(n);
    }
    void clear() {
        left.clear();
        right.clear();
        minimum = Sum{};
    }

    Sum min_value() const { return minimum; }
    // 最小点全体を閉区間で返す。無限側は nullopt。
    std::pair<std::optional<T>, std::optional<T>> argmin() const {
        return {left.empty() ? std::nullopt : std::optional<T>(left.top()),
                right.empty() ? std::nullopt : std::optional<T>(right.top())};
    }
    Sum eval(T x) const {
        Sum ans = minimum;
        if (!left.empty() && x < left.top()) {
            left.each([&](T a) { if (x < a) ans += Sum(a) - Sum(x); });
        } else if (!right.empty() && right.top() < x) {
            right.each([&](T a) { if (a < x) ans += Sum(x) - Sum(a); });
        }
        return ans;
    }

    void add_all(Sum c) { minimum += c; }
    void add_a_minus_x(T a) {
        if (!right.empty() && right.top() < a) {
            const T r = right.top();
            minimum += Sum(a) - Sum(r);
            right.replace_top(a);
            left.push_top(r);
        } else {
            left.push(a);
        }
    }
    void add_x_minus_a(T a) {
        if (!left.empty() && a < left.top()) {
            const T l = left.top();
            minimum += Sum(l) - Sum(a);
            left.replace_top(a);
            right.push_top(l);
        } else {
            right.push(a);
        }
    }
    void add_abs(T a) {
        if (!left.empty() && a < left.top()) {
            add_x_minus_a(a);
            left.push(a);
        } else if (!right.empty() && right.top() < a) {
            add_a_minus_x(a);
            right.push(a);
        } else {
            left.push_top(a);
            right.push_top(a);
        }
    }

    void prefix_min() { right.clear(); } // min_{y <= x} f(y)
    void suffix_min() { left.clear(); } // min_{y >= x} f(y)
    // f(x) <- min_{l <= d <= r} f(x-d)
    void shift(T l, T r) {
        assert(l <= r);
        if (!left.empty()) left.offset += l;
        if (!right.empty()) right.offset += r;
    }
    void shift(T d) { shift(d, d); }

    // f += g。別オブジェクトの g は零関数に戻す。
    void merge(SlopeTrick& g) {
        if (this == &g) {
            auto copy = g;
            merge(copy);
            return;
        }
        if (size() < g.size()) std::swap(*this, g);
        if (g.size() >= 128 && g.size() >= size() / 4) {
            merge_bulk(g);
        } else {
            minimum += g.minimum;
            g.left.each([&](T a) { add_a_minus_x(a); });
            g.right.each([&](T a) { add_x_minus_a(a); });
        }
        g = SlopeTrick{};
    }
};

#endif // SlopeTrick_HPP
