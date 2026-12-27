#ifndef TopkSumStructure_HPP
#define TopkSumStructure_HPP

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace topk_detail {

// 選択外も含めた途中の総和が符号付き整数の範囲を超えても、
// 戻り値が表現できる場合は正しく復元できるようにする。
template <class S, bool = std::is_integral<S>::value && std::is_signed<S>::value>
struct SumStorage { using type = S; };
template <class S>
struct SumStorage<S, true> { using type = typename std::make_unsigned<S>::type; };
#ifdef __SIZEOF_INT128__
template <>
struct SumStorage<__int128, false> { using type = unsigned __int128; };
#endif
template <class S>
using Accumulator = typename SumStorage<S>::type;

// 要素型の方が広い場合も、符号付きの要素型に昇格させずに加減算する。
template <class Acc, class T>
decltype(auto) term(const T& x) {
    if constexpr (std::numeric_limits<Acc>::is_integer && std::numeric_limits<T>::is_integer)
        return Acc(x);
    else
        return (x);
}

// C(a,b) が true なら b の方が根に近い。
template <class T, class C, std::size_t D = 4>
struct Heap {
    std::vector<T> a;

    bool empty() const { return a.empty(); }
    typename std::vector<T>::const_reference top() const { return a.front(); }

    void push(T x) {
        std::size_t i = a.size();
        a.push_back(x);
        while (i) {
            const std::size_t p = (i - 1) / D;
            if (!C()(a[p], x)) break;
            a[i] = a[p];
            i = p;
        }
        a[i] = std::move(x);
    }

    void down(std::size_t i, T x) {
        const std::size_t n = a.size();
        while (D * i + 1 < n) {
            std::size_t j = D * i + 1;
            if (D == 4 && n - j >= 4) {
                const std::size_t l = j + (C()(a[j], a[j + 1]) ? 1 : 0);
                const std::size_t r = j + 2 + (C()(a[j + 2], a[j + 3]) ? 1 : 0);
                j = C()(a[l], a[r]) ? r : l;
            } else {
                const std::size_t end = std::min(j + D, n);
                for (std::size_t t = j + 1; t < end; ++t)
                    if (C()(a[j], a[t])) j = t;
            }
            if (!C()(x, a[j])) break;
            a[i] = a[j];
            i = j;
        }
        a[i] = std::move(x);
    }

    void pop() {
        T last = std::move(a.back());
        a.pop_back();
        if (!empty()) down(0, std::move(last));
    }

    T replace_top(T x) {
        T old = std::move(a.front());
        down(0, std::move(x));
        return old;
    }

    // push(x) してから pop() したときに取り出される値を返す。
    T push_pop(T x) {
        if (!empty() && C()(x, top())) return replace_top(std::move(x));
        return x;
    }

    void heapify() {
        if constexpr (D == 2) {
            std::make_heap(a.begin(), a.end(), C());
        } else {
            for (std::size_t i = (a.size() + D - 2) / D; i > 0; --i)
                down(i - 1, std::move(a[i - 1]));
        }
    }
};

// 操作終了時には根が必ず有効。削除予約は根に到達したときに相殺する。
template <class T, class C>
struct Bag {
    Heap<T, C> h, lazy;
    bool empty() const { return h.empty(); }
    typename std::vector<T>::const_reference top() const { return h.top(); }
    void push(T x) { h.push(std::move(x)); }
    void prune() {
        while (!lazy.empty() && top() == lazy.top()) {
            h.pop();
            lazy.pop();
        }
    }
    T pop() {
        T x = top();
        h.pop();
        prune();
        return x;
    }
    T replace_top(T x) {
        T old = h.replace_top(std::move(x));
        prune();
        return old;
    }
    void erase(T x) {
        if (x == top()) pop();
        else lazy.push(std::move(x));
    }
    void replace(T x, T y) {
        if (x == top()) replace_top(std::move(y));
        else {
            lazy.push(std::move(x));
            push(std::move(y));
        }
    }
    int count(const T& x) const {
        return int(std::count(h.a.begin(), h.a.end(), x) -
                   std::count(lazy.a.begin(), lazy.a.end(), x));
    }
    // 整数は削除予約をバケットごとの連結リストにし、各出現を一度だけ取り除く。
    // 衝突が多い場合は元の配列を保ったままソートに切り替える。
    bool compact_integers() {
        const auto& b = lazy.a;
        auto& a = h.a;
        unsigned shift = 63;
        for (std::size_t n = 2; n < 2 * b.size(); n *= 2) --shift;
        auto bucket = [shift](T x) {
            return (std::uint64_t(x) * 0x9e3779b97f4a7c15ULL) >> shift;
        };
        std::vector<int> head(std::size_t(1) << (64 - shift), -1), link(b.size());
        for (int i = 0; i < int(b.size()); ++i) {
            auto& p = head[bucket(b[i])];
            link[i] = p;
            p = i;
        }
        std::size_t budget = 4 * a.size();
        std::vector<T> live;
        live.reserve(a.size() - b.size());
        for (T x : a) {
            int* p = &head[bucket(x)];
            while (*p >= 0 && !(b[*p] == x)) {
                if (!budget--) return false;
                p = &link[*p];
            }
            if (*p < 0) live.push_back(x);
            else *p = link[*p];
        }
        assert(live.size() + b.size() == a.size());
        a.swap(live);
        h.heapify();
        return true;
    }
    void compact() {
        auto& a = h.a;
        auto& b = lazy.a;
        if constexpr (std::is_integral<T>::value) {
            if (!b.empty() && (b.size() >= 16 || a.size() >= 64) && compact_integers()) {
                std::vector<T>().swap(b);
                return;
            }
        }
        if (b.empty()) {
            std::vector<T>(a).swap(a);
        } else {
            std::sort(a.begin(), a.end(), C());
            std::sort(b.begin(), b.end(), C());
            std::vector<T> live;
            live.reserve(a.size() - b.size());
            std::size_t j = 0;
            for (auto&& x : a) {
                if (j < b.size() && x == b[j]) ++j;
                else live.push_back(std::move(x));
            }
            assert(j == b.size());
            a.swap(live);
            std::reverse(a.begin(), a.end());
        }
        std::vector<T>().swap(b);
    }
};

} // namespace topk_detail

template <class T, class Compare = std::less<T>, class RCompare = std::greater<T>, class Sum = T>
struct TopkSumStructure {
private:
    using Acc = topk_detail::Accumulator<Sum>;
    int k, n = 0, peak = 0;
    Acc chosen = Acc(0), total = Acc(0);
    topk_detail::Bag<T, Compare> left;
    topk_detail::Bag<T, RCompare> right;

    bool in_left(const T& x) const {
        return !left.empty() && !RCompare()(x, left.top());
    }
    void maintain() {
        // 削除が偏る場合に加え、集合が大きく縮んだ場合も容量を解放する。
        if (left.lazy.a.size() + right.lazy.a.size() > std::size_t(n / 2 + 32) ||
            peak / 4 > n + 16LL) compact();
    }

public:
    TopkSumStructure(int k) : k(k) { assert(k >= 0); }
    TopkSumStructure(std::vector<T> a, int k) : TopkSumStructure(k) {
        build(std::move(a));
    }

    void build(std::vector<T> a) {
        assert(a.size() <= INT_MAX);
        clear();
        n = peak = int(a.size());
        const int m = selected_size();
        if (m && m < n) std::nth_element(a.begin(), a.begin() + m, a.end(), Compare());
        for (int i = 0; i < m; ++i) chosen += topk_detail::term<Acc>(a[i]);
        total = chosen;
        for (int i = m; i < n; ++i) total += topk_detail::term<Acc>(a[i]);
        left.h.a.assign(a.begin(), a.begin() + m);
        right.h.a.assign(a.begin() + m, a.end());
        left.h.heapify();
        right.h.heapify();
    }

    int size() const { return n; }
    bool empty() const { return n == 0; }
    int get_k() const { return k; }
    int selected_size() const { return std::min(n, k); }
    int rest_size() const { return n - selected_size(); }
    bool full() const { return n >= k; }
    Sum sum() const { return Sum(chosen); }
    Sum sum_all() const { return Sum(total); }
    Sum sum_rest() const {
        Acc s = total;
        s -= chosen;
        return Sum(s);
    }
    T kth() const { assert(!left.empty()); return left.top(); }
    T next() const { assert(!right.empty()); return right.top(); }
    bool would_select(const T& x) const {
        return !full() || (k && Compare()(x, left.top()));
    }

    void insert(T x) {
        assert(n < INT_MAX);
        total += topk_detail::term<Acc>(x);
        if (!full()) {
            chosen += topk_detail::term<Acc>(x);
            left.push(std::move(x));
        } else if (k && Compare()(x, left.top())) {
            chosen += topk_detail::term<Acc>(x);
            T out = left.replace_top(std::move(x));
            chosen -= topk_detail::term<Acc>(out);
            right.push(std::move(out));
        } else {
            right.push(std::move(x));
        }
        ++n;
        peak = std::max(peak, n);
    }

    // x が存在すること。存在を確認してから削除するには try_erase を使う。
    void erase(T x) {
        assert(n > 0);
        total -= topk_detail::term<Acc>(x);
        if (in_left(x)) {
            chosen -= topk_detail::term<Acc>(x);
            if (right.empty()) left.erase(std::move(x));
            else {
                T y = right.pop();
                chosen += topk_detail::term<Acc>(y);
                left.replace(std::move(x), std::move(y));
            }
        } else {
            right.erase(std::move(x));
        }
        --n;
        maintain();
    }

    // 境界と等しい値は両側に存在し得る。安全な削除では線形探索する。
    int count(const T& x) const { return left.count(x) + right.count(x); }
    bool contains(const T& x) const {
        if (!left.empty() && x == left.top()) return true;
        if (!right.empty() && x == right.top()) return true;
        return in_left(x) ? left.count(x) > 0 : right.count(x) > 0;
    }
    bool try_erase(T x) {
        if (!contains(x)) return false;
        erase(std::move(x));
        return true;
    }

    // x が存在すること。境界をまたぐ場合だけ反対側の根と交換する。
    void replace(T x, T y) {
        assert(n > 0);
        if (x == y) return;
        total -= topk_detail::term<Acc>(x);
        total += topk_detail::term<Acc>(y);
        if (in_left(x)) {
            if (!right.empty() && Compare()(right.top(), y))
                y = right.replace_top(std::move(y));
            chosen -= topk_detail::term<Acc>(x);
            chosen += topk_detail::term<Acc>(y);
            left.replace(std::move(x), std::move(y));
        } else {
            if (!left.empty() && Compare()(y, left.top())) {
                chosen += topk_detail::term<Acc>(y);
                y = left.replace_top(std::move(y));
                chosen -= topk_detail::term<Acc>(y);
            }
            right.replace(std::move(x), std::move(y));
        }
        maintain();
    }

    void set_k(int value) {
        assert(value >= 0);
        int m = selected_size();
        k = value;
        const int target = selected_size();
        while (m < target) {
            T x = right.pop();
            chosen += topk_detail::term<Acc>(x);
            left.push(std::move(x));
            ++m;
        }
        while (m > target) {
            T x = left.pop();
            chosen -= topk_detail::term<Acc>(x);
            right.push(std::move(x));
            --m;
        }
    }
    void add_k(int d) {
        assert(d >= -k && d <= INT_MAX - k);
        set_k(k + d);
    }
    void reserve(int capacity) {
        assert(capacity >= 0);
        const int m = std::min(capacity, k);
        left.h.a.reserve(m);
        right.h.a.reserve(capacity - m);
    }
    std::size_t storage_size() const {
        return left.h.a.size() + right.h.a.size() + left.lazy.a.size() + right.lazy.a.size();
    }
    void compact() {
        left.compact();
        right.compact();
        peak = n;
    }
    void clear() {
        left = {};
        right = {};
        chosen = total = Acc(0);
        n = peak = 0;
    }
};

template <class T, class Sum = T>
using MinTopkSum = TopkSumStructure<T, std::less<T>, std::greater<T>, Sum>;
template <class T, class Sum = T>
using MaxTopkSum = TopkSumStructure<T, std::greater<T>, std::less<T>, Sum>;

// k が固定で削除しない場合は選択側だけを保持する。
template <class T, class Compare = std::less<T>, class Sum = T>
struct StaticTopkSum {
private:
    using Acc = topk_detail::Accumulator<Sum>;
    topk_detail::Heap<T, Compare> heap;
    int k, n = 0;
    Acc chosen = Acc(0);

public:
    explicit StaticTopkSum(int k) : k(k) { assert(k >= 0); }
    StaticTopkSum(std::vector<T> a, int k) : StaticTopkSum(k) {
        build(std::move(a));
    }
    void build(std::vector<T> a) {
        assert(a.size() <= INT_MAX);
        clear();
        n = int(a.size());
        const int m = std::min(n, k);
        if (m && m < n) std::nth_element(a.begin(), a.begin() + m, a.end(), Compare());
        heap.a.assign(a.begin(), a.begin() + m);
        for (const auto& x : heap.a) chosen += topk_detail::term<Acc>(x);
        heap.heapify();
    }
    void insert(T x) {
        assert(n < INT_MAX);
        if (!full()) {
            chosen += topk_detail::term<Acc>(x);
            heap.push(std::move(x));
        } else if (k) {
            T out = heap.push_pop(x);
            if (!(out == x)) {
                chosen -= topk_detail::term<Acc>(out);
                chosen += topk_detail::term<Acc>(x);
            }
        }
        ++n;
    }
    bool would_select(const T& x) const {
        return !full() || (k && Compare()(x, heap.top()));
    }
    int size() const { return n; }
    int selected_size() const { return int(heap.a.size()); }
    int get_k() const { return k; }
    bool full() const { return n >= k; }
    bool empty() const { return n == 0; }
    T kth() const { assert(!heap.empty()); return heap.top(); }
    Sum sum() const { return Sum(chosen); }
    void reserve(int capacity) {
        assert(capacity >= 0);
        heap.a.reserve(std::min(capacity, k));
    }
    void clear() {
        heap.a.clear();
        n = 0;
        chosen = Acc(0);
    }
};

template <class T, class Sum = T>
using StaticMinTopkSum = StaticTopkSum<T, std::less<T>, Sum>;
template <class T, class Sum = T>
using StaticMaxTopkSum = StaticTopkSum<T, std::greater<T>, Sum>;

// 小さい方の ceil(n/2) 個を選ぶ。
template <class T, class Sum = T>
struct MedianSum {
private:
    using Acc = topk_detail::Accumulator<Sum>;
    MinTopkSum<T, Sum> data{0};
    static int half(int n) { return n / 2 + n % 2; }

public:
    MedianSum() = default;
    explicit MedianSum(std::vector<T> a) { build(std::move(a)); }
    void build(std::vector<T> a) {
        assert(a.size() <= INT_MAX);
        const int k = half(int(a.size()));
        data = MinTopkSum<T, Sum>(std::move(a), k);
    }
    int size() const { return data.size(); }
    bool empty() const { return data.empty(); }
    void insert(T x) {
        data.insert(std::move(x));
        data.set_k(half(size()));
    }
    void erase(T x) {
        data.erase(std::move(x));
        data.set_k(half(size()));
    }
    bool try_erase(T x) {
        if (!data.try_erase(std::move(x))) return false;
        data.set_k(half(size()));
        return true;
    }
    void replace(T x, T y) { data.replace(std::move(x), std::move(y)); }
    T median() const { return data.kth(); }
    T upper_median() const { return size() % 2 ? median() : data.next(); }
    Sum abs_sum() const {
        Acc ans = Acc(data.sum_rest());
        ans -= Acc(data.sum());
        if (size() % 2) ans += topk_detail::term<Acc>(median());
        return Sum(ans);
    }
    void reserve(int n) { data.reserve(n); }
    void compact() { data.compact(); }
    void clear() { data.clear(); data.set_k(0); }
};

namespace topk_detail {

// 選択側は前から、残りは後ろから伸ばす。pos_ は各添字の物理位置。
template <typename T, typename Sum, bool Largest>
class IndexedTopkSum {
    using Acc = Accumulator<Sum>;
    std::vector<T> a_;
    std::vector<int> heap_, pos_;
    int k_, m_;
    Acc sum_ = Acc(0), total_ = Acc(0);

    static int checked(int n) {
        assert(n >= 0);
        return n;
    }

    static int last_parent(int n) { return n < 2 ? -1 : (n - 2) / 4; }

    bool better(int i, int j) const {
        if (a_[i] < a_[j]) return !Largest;
        if (a_[j] < a_[i]) return Largest;
        return i < j;
    }

    template <bool In>
    int offset(int p) const { return In ? p : size() - 1 - p; }

    template <bool In>
    int at(int p) const { return heap_[offset<In>(p)]; }

    template <bool In>
    void put(int p, int i) {
        int q = offset<In>(p);
        heap_[q] = i;
        pos_[i] = q;
    }

    // 選択側は選択中で最も劣るもの、残りは最も良いものを根に置く。
    template <bool In>
    bool above(int i, int j) const {
        return In ? better(j, i) : better(i, j);
    }

    template <bool In, bool ToRoot = false>
    void sift_up(int p, int i) {
        while (p > 0) {
            int q = (p - 1) / 4, j = at<In>(q);
            if (!ToRoot && !above<In>(i, j)) break;
            put<In>(p, j);
            p = q;
        }
        put<In>(p, i);
    }

    template <bool In>
    void sift_down(int p, int i) {
        const int n = In ? m_ : rest_size();
        while (p <= last_parent(n)) {
            int q = 4 * p + 1;
            if (n - q >= 4) {
                int l = q + int(above<In>(at<In>(q + 1), at<In>(q)));
                int r = q + 2 + int(above<In>(at<In>(q + 3), at<In>(q + 2)));
                q = above<In>(at<In>(r), at<In>(l)) ? r : l;
            } else {
                for (int j = q + 1; j < n; ++j) if (above<In>(at<In>(j), at<In>(q))) q = j;
            }
            int j = at<In>(q);
            if (!above<In>(j, i)) break;
            put<In>(p, j);
            p = q;
        }
        put<In>(p, i);
    }

    template <bool In>
    void update(int i) {
        int p = offset<In>(pos_[i]);
        if ((In ? rest_size() : m_) && above<In>(i, at<!In>(0))) {
            // 反対側の根はこの側の他の全要素より上に来るので、比較せず根まで運ぶ。
            int j = at<!In>(0);
            if constexpr (In) {
                sum_ += Acc(a_[j]);
            } else {
                sum_ -= Acc(a_[j]);
                sum_ += Acc(a_[i]);
            }
            sift_up<In, true>(p, j);
            sift_down<!In>(0, i);
        } else {
            if constexpr (In) sum_ += Acc(a_[i]);
            if (p && above<In>(i, at<In>((p - 1) / 4))) sift_up<In>(p, i);
            else sift_down<In>(p, i);
        }
    }

    template <bool From>
    void transfer() {
        int i = at<From>(0);
        int tail = (From ? m_ : rest_size()) - 1;
        int dest = From ? rest_size() : m_;
        if constexpr (From) {
            --m_;
            sum_ -= Acc(a_[i]);
        } else {
            ++m_;
            sum_ += Acc(a_[i]);
        }
        if (tail) sift_down<From>(0, at<From>(tail));
        sift_up<!From, true>(dest, i);
    }

public:
    IndexedTopkSum(std::vector<T> a, int k)
        : a_(std::move(a)), heap_(a_.size()), pos_(a_.size()),
          k_(checked(k)), m_(std::min(k, size())) {
        assert(a_.size() <= INT_MAX);
        for (int i = 0; i < size(); ++i) heap_[i] = i;
        if (m_ && m_ < size()) {
            std::nth_element(heap_.begin(), heap_.begin() + m_, heap_.end(),
                             [this](int i, int j) { return better(i, j); });
        }
        for (int p = 0; p < size(); ++p) pos_[heap_[p]] = p;
        for (int p = 0; p < m_; ++p) sum_ += Acc(a_[heap_[p]]);
        total_ = sum_;
        for (int p = m_; p < size(); ++p) total_ += Acc(a_[heap_[p]]);
        for (int p = last_parent(m_); p >= 0; --p) sift_down<true>(p, at<true>(p));
        for (int p = last_parent(rest_size()); p >= 0; --p) sift_down<false>(p, at<false>(p));
    }

    IndexedTopkSum(std::initializer_list<T> a, int k)
        : IndexedTopkSum(std::vector<T>(a), k) {}

    IndexedTopkSum(int n, int k)
        : a_(checked(n), T(0)), heap_(n), pos_(n), k_(checked(k)), m_(std::min(k, n)) {
        for (int p = 0; p < m_; ++p) put<true>(p, m_ - 1 - p);
        for (int p = 0; p < rest_size(); ++p) put<false>(p, m_ + p);
    }

    int size() const { return int(a_.size()); }
    bool empty() const { return a_.empty(); }
    int get_k() const { return k_; }
    int selected_size() const { return m_; }
    int rest_size() const { return size() - m_; }
    bool full() const { return k_ == m_; }

    Sum sum() const { return Sum(sum_); }
    Sum sum_all() const { return Sum(total_); }
    Sum sum_rest() const {
        Acc rest = total_;
        rest -= sum_;
        return Sum(rest);
    }

    T get(int i) const {
        assert(0 <= i && i < size());
        return a_[i];
    }
    bool selected(int i) const {
        assert(0 <= i && i < size());
        return pos_[i] < m_;
    }
    int kth_index() const {
        assert(m_ > 0);
        return heap_.front();
    }
    int next_index() const {
        assert(rest_size() > 0);
        return heap_.back();
    }
    T kth() const { return a_[kth_index()]; }
    T next() const { return a_[next_index()]; }

    void set(int i, T x) {
        assert(0 <= i && i < size());
        if (a_[i] == x) return;
        const Acc old = Acc(a_[i]);
        total_ -= old;
        total_ += Acc(x);
        a_[i] = std::move(x);
        if (selected(i)) {
            sum_ -= old;
            update<true>(i);
        } else {
            update<false>(i);
        }
    }

    void add(int i, T delta) {
        T x = get(i);
        x += delta;
        set(i, std::move(x));
    }

    void set_k(int k) {
        k_ = checked(k);
        int target = std::min(k, size());
        while (m_ > target) transfer<true>();
        while (m_ < target) transfer<false>();
    }

    void add_k(int d) {
        assert(-k_ <= d && d <= INT_MAX - k_);
        set_k(k_ + d);
    }
};

}  // namespace topk_detail

template <typename T, typename Sum = T>
using IndexedMinTopkSum = topk_detail::IndexedTopkSum<T, Sum, false>;

template <typename T, typename Sum = T>
using IndexedMaxTopkSum = topk_detail::IndexedTopkSum<T, Sum, true>;

// 値の候補が既知で、問い合わせごとに k が変わる多重集合。
template <typename T, typename Sum = T>
struct CompressedTopkSum {
private:
    using Acc = topk_detail::Accumulator<Sum>;

    struct Node {
        int count = 0;
        Acc sum = Acc(0);
    };

    std::vector<T> keys;
    std::vector<int> freq;
    std::vector<Node> bit;
    std::size_t step = 1;
    int n = 0;
    Acc total = Acc(0);

    std::size_t index_of(const T& x) const {
        const auto it = std::lower_bound(keys.begin(), keys.end(), x);
        if (it == keys.end() || x < *it) return keys.size();
        return static_cast<std::size_t>(it - keys.begin());
    }

    static Acc weight(const T& x, int copies) {
        // 狭い整数型の整数昇格でも符号付きの積を作らない。
        return Acc(x) * static_cast<unsigned>(copies);
    }

    template <bool Add>
    void change(std::size_t i, int copies) {
        const int delta = Add ? copies : -copies;
        const Acc amount = weight(keys[i], copies);
        n += delta;
        freq[i] += delta;
        if constexpr (Add) total += amount;
        else total -= amount;
        for (++i; i < bit.size(); i += i & -i) {
            bit[i].count += delta;
            if constexpr (Add) bit[i].sum += amount;
            else bit[i].sum -= amount;
        }
    }

    // 先頭から rank 個以内に収まるブロックをまとめて飛ばす。
    // 返り値は境界の値の添字。rank にはその値から取る残り個数が入る。
    template <bool WithSum>
    std::size_t descend(int& rank, Acc& acc) const {
        std::size_t pos = 0;
        for (std::size_t d = step; d; d >>= 1) {
            const std::size_t next = pos + d;
            if (next < bit.size() && bit[next].count <= rank) {
                rank -= bit[next].count;
                if constexpr (WithSum) acc += bit[next].sum;
                pos = next;
            }
        }
        return pos;
    }

    Acc prefix(int k) const {
        if (k == 0) return Acc(0);
        if (k >= n) return total;
        Acc acc(0);
        const std::size_t i = descend<true>(k, acc);
        if (k) acc += weight(keys[i], k);
        return acc;
    }

    // 値で指定した境界は候補に含まれなくてよい。x + 1 は使わない。
    template <bool Inclusive>
    Node below(const T& x) const {
        if (!n) return {};
        const auto end = Inclusive ? std::upper_bound(keys.begin(), keys.end(), x)
                                   : std::lower_bound(keys.begin(), keys.end(), x);
        if (end == keys.end()) return {n, total};
        Node ans;
        for (std::size_t i = end - keys.begin(); i; i &= i - 1) {
            ans.count += bit[i].count;
            ans.sum += bit[i].sum;
        }
        return ans;
    }

public:
    explicit CompressedTopkSum(std::vector<T> candidates) {
        std::sort(candidates.begin(), candidates.end());
        const auto last = std::unique(candidates.begin(), candidates.end());
        keys.assign(candidates.begin(), last);
        freq.resize(keys.size());
        bit.resize(keys.size() + 1);
        while (step <= keys.size() / 2) step <<= 1;
    }

    int size() const { return n; }
    bool empty() const { return n == 0; }
    void clear() {
        std::fill(freq.begin(), freq.end(), 0);
        std::fill(bit.begin(), bit.end(), Node{});
        n = 0;
        total = Acc(0);
    }

    int count(const T& x) const {
        const std::size_t i = index_of(x);
        return i == keys.size() ? 0 : freq[i];
    }
    bool contains(const T& x) const { return count(x) != 0; }

    void insert(const T& x, int copies = 1) {
        assert(0 <= copies && copies <= (std::numeric_limits<int>::max)() - n);
        if (copies == 0) return;
        const std::size_t i = index_of(x);
        assert(i < keys.size());
        change<true>(i, copies);
    }
    bool try_erase(const T& x, int copies = 1) {
        assert(copies >= 0);
        if (copies == 0) return true;
        const std::size_t i = index_of(x);
        if (i == keys.size() || freq[i] < copies) return false;
        change<false>(i, copies);
        return true;
    }
    void erase(const T& x, int copies = 1) {
        const bool ok = try_erase(x, copies);
        assert(ok);
        (void)ok;
    }

    T kth_smallest(int i) const {
        assert(0 <= i && i < n);
        Acc unused(0);
        return keys[descend<false>(i, unused)];
    }
    T kth_largest(int i) const {
        assert(0 <= i && i < n);
        return kth_smallest(n - 1 - i);
    }

    Sum sum_all() const { return Sum(total); }
    Sum sum_smallest(int k) const {
        assert(k >= 0);
        return Sum(prefix(k));
    }
    Sum sum_largest(int k) const {
        assert(k >= 0);
        if (k == 0) return Sum(0);
        if (k >= n) return Sum(total);
        return Sum(total - prefix(n - k));
    }
    // 昇順に並べたときの順位 [l, r) の和。
    Sum sum_range(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return Sum(0);
        return Sum(prefix(r) - prefix(l));
    }

    std::pair<int, Sum> count_sum_lt(const T& x) const {
        const auto a = below<false>(x);
        return {a.count, Sum(a.sum)};
    }
    std::pair<int, Sum> count_sum_le(const T& x) const {
        const auto a = below<true>(x);
        return {a.count, Sum(a.sum)};
    }
    int count_lt(const T& x) const { return below<false>(x).count; }
    int count_le(const T& x) const { return below<true>(x).count; }
    Sum sum_lt(const T& x) const { return Sum(below<false>(x).sum); }
    Sum sum_le(const T& x) const { return Sum(below<true>(x).sum); }

    // sum_range は順位、range_sum は値の半開区間 [lo, hi)。
    int range_freq(const T& lo, const T& hi) const {
        return lo < hi ? count_lt(hi) - count_lt(lo) : 0;
    }
    Sum range_sum(const T& lo, const T& hi) const {
        if (!(lo < hi)) return Sum(0);
        return Sum(below<false>(hi).sum - below<false>(lo).sum);
    }
    Sum abs_sum(const T& x) const {
        if (!n) return Sum(0);
        const auto a = below<false>(x);
        return Sum((weight(x, a.count) - a.sum) + (total - a.sum - weight(x, n - a.count)));
    }
    T median() const { assert(n); return kth_smallest((n - 1) / 2); }
    T upper_median() const { assert(n); return kth_smallest(n / 2); }
    Sum median_cost() const {
        if (n <= 1) return Sum(0);
        // 1 回の探索で小さい側の和と、奇数個のときに除く中央値を得る。
        int rest = n / 2;
        Acc half(0);
        const std::size_t i = descend<true>(rest, half);
        if (rest) half += weight(keys[i], rest);
        Acc cost = total - half - half;
        if (n & 1) cost -= Acc(keys[i]);
        return Sum(cost);
    }
};

#endif // TopkSumStructure_HPP
