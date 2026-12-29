#ifndef SlopeT3_HPP
#define SlopeT3_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

// minimum + sum_{l in left} (l-x)+ + sum_{r in right} (x-r)+
// 常に max(left) <= min(right)。空の側に番兵は置かない。
template<class T = long long, class Sum = T>
class SlopeT3 {
    template<bool Left>
    struct Side {
        // 最小区間の端点を 1 個だけ別に持つ。残りは 4 分ヒープと単調スタック。
        // 左では最大、右では最小の折れ点が端点になる。
        std::vector<T> heap, edge;
        T offset{}, endpoint{};
        // 優先順のまま追記できる間は先頭を進めるだけでよい。
        // extra はまだ配列に書き込んでいない末尾と同じ値の個数。
        std::size_t first = 0, extra = 0;
        bool ordered = true, has_endpoint = false, paired = true;

        static bool better(T a, T b) { return Left ? a > b : a < b; }
        bool empty() const { return !has_endpoint; }
        std::size_t size() const { return (heap.size() - first + extra) * (paired ? 2 : 1) + edge.size() + has_endpoint; }
        T top() const { return endpoint + offset; }
        void clear() {
            heap.clear();
            edge.clear();
            has_endpoint = false;
            offset = T{};
            first = extra = 0;
            ordered = paired = true;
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
                    const T a = heap[j], b = heap[j + 1], c = heap[j + 2], d = heap[j + 3];
                    const T u = better(b, a) ? b : a;
                    const T v = better(d, c) ? d : c;
                    const bool high = better(v, u);
                    const T best = high ? v : u;
                    if (!better(best, x)) break;
                    heap[i] = best;
                    const auto low_index = j + better(b, a);
                    const auto high_index = j + 2 + better(d, c);
                    i = high ? high_index : low_index;
                    continue;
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

        void compact() {
            heap.erase(heap.begin(), heap.begin() + first);
            first = 0;
        }
        void flush_extra() {
            if (extra) {
                if (first * 2 >= heap.size()) compact();
                const T last = heap.back();
                heap.insert(heap.end(), extra, last);
                extra = 0;
            }
        }
        void as_heap() {
            // 整列済みの列はそのままヒープになる。以降は通常の上下動を使う。
            if (first) compact();
            ordered = false;
        }
        // add_abs だけならヒープの 1 要素を常に同じ座標の 2 個分として扱える。
        // 単独の折れ点が必要になったときだけ、未消費の部分を 1 度展開する。
        void unpair() {
            paired = false;
            if (heap.empty()) return;
            flush_extra();
            if (first) compact();
            const auto n = heap.size();
            heap.resize(n * 2);
            for (auto i = n; i-- > 0;) heap[2 * i + 1] = heap[2 * i] = heap[i];
            if (!ordered) heapify();
        }
        void heapify() {
            for (auto i = (heap.size() + 2) / 4; i > 0; --i) down(i - 1, heap[i - 1]);
        }
        void push_heap(T x) {
            if (ordered) {
                flush_extra();
                if (heap.empty() || !better(x, heap.back())) {
                    heap.push_back(x);
                    return;
                }
                as_heap();
            }
            std::size_t i = heap.size();
            if (!i) {
                heap.push_back(x);
                return;
            }
            // 最初の 1 段は親子の両方を決め、配列末尾への書き込みを 1 回にする。
            const auto parent = (i - 1) / 4;
            const T y = heap[parent];
            heap.push_back(better(x, y) ? y : x);
            x = better(x, y) ? x : y;
            i = parent;
            while (i) {
                const auto p = (i - 1) / 4;
                if (!better(x, heap[p])) break;
                heap[i] = heap[p];
                i = p;
            }
            heap[i] = x;
        }
        void push_top(T x) {
            if (has_endpoint) edge.push_back(endpoint);
            endpoint = x - offset;
            has_endpoint = true;
        }
        void push(T x) {
            const T key = x - offset;
            if (!has_endpoint || !better(endpoint, key)) push_top(x);
            else {
                if (paired) unpair();
                push_heap(key);
            }
        }
        void replace_heap(T key) {
            if (ordered && !better(key, heap.back()) && !better(heap.back(), key)) {
                // 先頭は key より優先されるので、末尾を残したまま 1 個進められる。
                ++first;
                ++extra;
                return;
            }
            flush_extra();
            if (ordered && !better(key, heap.back())) {
                ++first;
                if (first * 2 >= heap.size()) compact();
                heap.push_back(key);
            } else {
                if (ordered) as_heap();
                down(0, key);
            }
        }
        // 現在の端点を x に置換し、絶対値加算では x をもう 1 個追加する。
        template<bool Twice>
        void replace_top(T x) {
            const T key = x - offset;
            // 旧端点を除き、スタック末尾、ヒープ先頭、新しい値の 3 候補を比べる。
            const bool from_edge = !edge.empty() && better(edge.back(), key);
            const T next = from_edge ? edge.back() : key;
            if (!heap.empty() && better(heap[first], next)) {
                if constexpr (!Twice) {
                    if (paired) unpair();
                }
                endpoint = heap[first];
                if constexpr (Twice) {
                    // 片方だけを端点にし、同じ値のもう片方はスタックの末尾に置く。
                    if (paired) edge.push_back(endpoint);
                }
                replace_heap(key);
            } else if (from_edge) {
                endpoint = edge.back();
                edge.pop_back();
                if constexpr (!Twice) {
                    if (paired) unpair();
                }
                push_heap(key);
            } else {
                endpoint = key;
                if constexpr (Twice) edge.push_back(key);
                return;
            }
            if constexpr (Twice) {
                if (!paired) push_heap(key);
            }
        }

        // 単調な列は、寄与が正になる範囲だけを足す。
        Sum eval(T x, Sum ans) const {
            auto cost = [&](T a) -> Sum { return Left ? Sum(a) - Sum(x) : Sum(x) - Sum(a); };
            auto active = [&](T a) { return better(a + offset, x); };
            ans += cost(top());
            if (!edge.empty() && active(edge.back())) {
                auto it = std::partition_point(edge.rbegin(), edge.rend(), active);
                for (auto p = it.base(); p != edge.end(); ++p) ans += cost(*p + offset);
            }
            if (heap.empty() || !active(heap[first])) return ans;
            auto end = heap.size();
            if (ordered && !active(heap.back()))
                end = std::partition_point(heap.begin() + first, heap.end(), active) - heap.begin();
            if (extra && active(heap.back())) {
                const auto d = cost(heap.back() + offset);
                for (std::size_t i = 0; i < extra; ++i) {
                    ans += d;
                    if (paired) ans += d;
                }
            }
            if (paired) {
                for (auto i = first; i < end; ++i) {
                    const T a = heap[i] + offset;
                    const auto d = cost(better(a, x) ? a : x);
                    ans += d;
                    ans += d;
                }
            } else {
                for (auto i = first; i < end; ++i) {
                    const T a = heap[i] + offset;
                    ans += cost(better(a, x) ? a : x);
                }
            }
            return ans;
        }

        template<class F>
        void each(F f) const {
            if (paired) {
                for (auto i = first; i < heap.size(); ++i) {
                    const T a = heap[i] + offset;
                    f(a);
                    f(a);
                }
            } else {
                for (auto i = first; i < heap.size(); ++i) f(heap[i] + offset);
            }
            for (std::size_t i = 0; i < extra; ++i) {
                f(heap.back() + offset);
                if (paired) f(heap.back() + offset);
            }
            if (has_endpoint) f(endpoint + offset);
            for (T a : edge) f(a + offset);
        }
        void join(const Side& g) {
            std::vector<T> data(size() + g.size());
            auto out = data.begin();
            auto append = [&](T a) { *out++ = a; };
            each(append);
            g.each(append);
            clear();
            heap.swap(data);
            finish_build();
        }
        void build(const T* data, std::size_t n) {
            clear();
            heap.assign(data, data + n);
            finish_build();
        }
        void finish_build() {
            if (heap.empty()) return;
            ordered = paired = false;
            heapify();
            endpoint = heap.front();
            has_endpoint = true;
            const T last = heap.back();
            heap.pop_back();
            if (!heap.empty()) down(0, last);
        }
    };

    Side<true> left;
    Side<false> right;
    Sum minimum{};

    // a が反対側の端点を越えたら、交差した 2 項を定数と 2 項に分解する。
    template<bool Twice = false, bool L>
    bool cross(T a, Side<L>& from, Side<!L>& to) {
        if (from.empty()) return false;
        const T x = from.top();
        if (!from.better(x, a)) return false;
        minimum += L ? Sum(x) - Sum(a) : Sum(a) - Sum(x);
        from.template replace_top<Twice>(a);
        to.push_top(x);
        return true;
    }

    // 最小区間が離れているときだけ、内側の 2 集合を分け直す。
    void merge_bulk(const SlopeT3& g) {
        auto before = [](const SlopeT3& p, const SlopeT3& q) {
            return !p.right.empty() && !q.left.empty() && p.right.top() < q.left.top();
        };
        const bool reverse = before(g, *this);
        if (!reverse && !before(*this, g)) {
            minimum += g.minimum;
            left.join(g.left);
            right.join(g.right);
            return;
        }
        const auto k = left.size() + g.left.size();
        std::vector<T> a(size() + g.size());
        auto out = a.begin();
        auto append = [&](T x) { *out++ = x; };
        const auto& p = reverse ? g : *this;
        const auto& q = reverse ? *this : g;
        p.left.each(append);
        q.left.each(append);
        p.right.each(append);
        q.right.each(append);
        // p の左と q の右は、分割後も必ずその側に置ける。
        std::nth_element(a.begin() + p.left.size(), a.begin() + k,
                         a.begin() + k + p.right.size());
        const T x = a[k];
        minimum = eval(x) + g.eval(x);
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
        if (!left.empty() && x < left.top()) return left.eval(x, minimum);
        if (!right.empty() && right.top() < x) return right.eval(x, minimum);
        return minimum;
    }

    void add_all(Sum c) { minimum += c; }
    void add_a_minus_x(T a) {
        if (!cross(a, right, left)) left.push(a);
    }
    void add_x_minus_a(T a) {
        if (!cross(a, left, right)) right.push(a);
    }
    void add_abs(T a) {
        if (!cross<true>(a, left, right) && !cross<true>(a, right, left)) {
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
    void merge(SlopeT3& g) {
        if (this == &g) {
            if (size()) merge_bulk(g);
            else minimum += minimum;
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
        g = SlopeT3{};
    }
};

#endif // SlopeT3_HPP
