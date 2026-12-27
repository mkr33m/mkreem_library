#ifndef SternBrocot_HPP
#define SternBrocot_HPP

#include "Fraction.hpp"
#include <algorithm>
#include <cassert>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

// 正の分数 a/b を木のノードとして扱う。入力は未約分でもよい。
template<class T = long long>
class SternBrocot {
    using F = Fraction<T>;
    using Bounds = std::pair<F, F>;

    // 左右の境界は常に隣接する既約分数。成分ごとの和が現在のノード。
    struct Point {
        T n, d;

        Point advance(Point v, T k) const {
            return {n + v.n * k, d + v.d * k};
        }
        T capacity(Point v, T p, T q) const {
            if (!v.n) return (q - d) / v.d;
            if (!v.d) return (p - n) / v.n;
            return std::min((p - n) / v.n, (q - d) / v.d);
        }
        F value() const { return F::raw(n, d); }
    };
    struct Interval {
        Point l{0, 1}, r{1, 0};
        void move(bool right, T k) {
            if (right) l = l.advance(r, k);
            else r = r.advance(l, k);
        }
        F node() const { return l.advance(r, 1).value(); }
        Bounds bounds() const { return {l.value(), r.value()}; }
    };

    // 同じ向きの移動を一括して取り出す。余り 0 の場合も終点は a=b。
    static T consume(T& a, T b) {
        if (a - b <= b) {
            a -= b;
            return 1;
        }
        T k = (a - 1) / b;
        a -= k * b;
        return k;
    }
    template<class Emit>
    static void walk(T a, T b, Emit emit) {
        assert(a > 0 && b > 0);
        while (a != b) {
            bool right = a > b;
            T k = right ? consume(a, b) : consume(b, a);
            if (!emit(right, k)) break;
        }
    }

public:
    using Path = std::vector<std::pair<char, T>>;

    static void encode(T a, T b, Path& path) {
        path.clear();
        walk(a, b, [&](bool right, T k) {
            path.emplace_back(right ? 'R' : 'L', k);
            return true;
        });
    }
    static Path encode(T a, T b) {
        Path path;
        encode(a, b, path);
        return path;
    }
    // 復元途中で T の上限を超える場合は overflow_error。
    static F decode(const Path& path) {
        Interval z;
        for (auto [dir, k] : path) {
            if ((dir != 'L' && dir != 'R') || k <= 0)
                throw std::invalid_argument("SternBrocot: invalid path");
            Point u = dir == 'R' ? z.l : z.r;
            Point v = dir == 'R' ? z.r : z.l;
            constexpr T mx = std::numeric_limits<T>::max();
            // 次のノードは u+(k+1)v。k+1 が T に収まらない場合もある。
            using W = fraction_detail::Wide<T>;
            if (u.n + (W(k) + 1) * v.n > mx || u.d + (W(k) + 1) * v.d > mx)
                throw std::overflow_error("SternBrocot: node overflow");
            z.move(dir == 'R', k);
        }
        return z.node();
    }
    static T depth(T a, T b) {
        T d = 0;
        walk(a, b, [&](bool, T k) { d += k; return true; });
        return d;
    }
    // 根の深さは 0。祖先が存在しない場合は nullopt。
    static std::optional<F> ancestor(T a, T b, T d) {
        if (d < 0) return std::nullopt;
        Interval z;
        walk(a, b, [&](bool right, T k) {
            k = std::min(k, d);
            z.move(right, k);
            d -= k;
            return d != 0;
        });
        if (d) return std::nullopt;
        return z.node();
    }
    static F lca(T a, T b, T c, T d) {
        assert(c > 0 && d > 0);
        Interval z;
        walk(a, b, [&](bool right, T k) {
            if (c == d || right != (c > d)) return false;
            T h = right ? consume(c, d) : consume(d, c);
            z.move(right, std::min(k, h));
            return k == h;
        });
        return z.node();
    }
    static Bounds range(T a, T b) {
        Interval z;
        walk(a, b, [&](bool right, T k) { z.move(right, k); return true; });
        return z.bounds();
    }

    // 分子 <= p, 分母 <= q の範囲で a/b を挟む最も狭い閉区間。
    static Bounds approximate(T a, T b, T p, T q) {
        assert(p > 0 && q > 0);
        Interval z;
        walk(a, b, [&](bool right, T k) {
            Point& u = right ? z.l : z.r;
            Point v = right ? z.r : z.l;
            // 目標までの経路上なので k ステップ先も a,b 以下。上限超過時だけ除算。
            Point next = u.advance(v, k);
            if (next.n > p || next.d > q) {
                u = u.advance(v, u.capacity(v, p, q));
                return false;
            }
            u = next;
            return true;
        });
        if (z.l.n + z.r.n > p || z.l.d + z.r.d > q) return z.bounds();
        F x = z.node();
        return {x, x};
    }
    static Bounds approximate(T a, T b, T limit) {
        return approximate(a, b, limit, limit);
    }

    // 小さい分数から順に true -> false となる pred(分子, 分母) の境界。
    // 各方向の連続移動数を指数探索と二分探索で決める。
    template<class Pred>
    static Bounds search(T p, T q, Pred pred) {
        assert(p > 0 && q > 0);
        Interval z;
        bool right = pred(T(1), T(1));
        for (;;) {
            Point& u = right ? z.l : z.r;
            Point v = right ? z.r : z.l;
            // 残りの移動回数を除算で求めず、加算前に各成分の上限を判定。
            Point x = u.advance(v, 1), step = v;
            T k = 1;
            auto advance = [&]() {
                if (step.n > p - x.n || step.d > q - x.d) return false;
                Point y = x.advance(step, 1);
                if (bool(pred(y.n, y.d)) != right) return false;
                x = y;
                return true;
            };
            while (advance()) {
                step.n *= 2;
                step.d *= 2;
                k *= 2;
            }
            while (k > 1) {
                step.n /= 2;
                step.d /= 2;
                k /= 2;
                advance();
            }
            u = x;
            if (v.n > p - u.n || v.d > q - u.d) return z.bounds();
            // 次のノードは反対側と判定済み。
            right = !right;
        }
    }
};

#endif // SternBrocot_HPP
