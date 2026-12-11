#ifndef RollingHash2D_HPP
#define RollingHash2D_HPP

#include <random>
#include <string>
#include <utility>
#include <vector>

#include "../Others/GridRect.hpp"
#include "RollingHash.hpp"

class RollingHash2D {
public:
    using hash_type = unsigned long long;

private:
    // Same modulus and multiplication routine as RollingHash.
    static constexpr hash_type mod = (1ULL << 61) - 1;
    int h_, w_;
    std::size_t stride_;
    std::vector<hash_type> prefix_, row_power_, column_power_;

    static const std::pair<hash_type, hash_type>& bases() {
        static const auto result = [] {
            std::mt19937_64 rng{std::random_device{}()};
            std::uniform_int_distribution<hash_type> sample(256, mod - 2);
            const auto row_base = sample(rng);
            auto column_base = sample(rng);
            while (column_base == row_base) column_base = sample(rng);
            return std::make_pair(row_base, column_base);
        }();
        return result;
    }

    static hash_type add(hash_type a, hash_type b) {
        const hash_type sum = a + b;
        return sum >= mod ? sum - mod : sum;
    }
    static hash_type sub(hash_type a, hash_type b) {
        return a >= b ? a - b : a + mod - b;
    }
    static std::vector<hash_type> powers(int n, hash_type base) {
        std::vector<hash_type> result(static_cast<std::size_t>(n) + 1, 1);
        for (int i = 0; i < n; ++i) result[i + 1] = RollingHash::mul(result[i], base);
        return result;
    }

    std::size_t index(int i, int j) const {
        return static_cast<std::size_t>(i) * stride_ + j;
    }

public:
    template<typename ByteAt>
    RollingHash2D(int h, int w, ByteAt byte_at)
        : h_(grid_detail::dimension(h)), w_(grid_detail::dimension(w)),
          stride_(static_cast<std::size_t>(w_) + 1),
          prefix_((static_cast<std::size_t>(h_) + 1) * stride_, 0),
          row_power_(powers(h_, bases().first)), column_power_(powers(w_, bases().second)) {
        const auto [row_base, column_base] = bases();
        for (int i = 0; i < h_; ++i) {
            hash_type row = 0;
            for (int j = 0; j < w_; ++j) {
                row = add(RollingHash::mul(row, column_base), 1ULL + static_cast<unsigned char>(byte_at(i, j)));
                prefix_[index(i + 1, j + 1)] = add(RollingHash::mul(prefix_[index(i, j + 1)], row_base), row);
            }
        }
    }

    explicit RollingHash2D(const std::vector<std::string>& rows)
        : RollingHash2D(grid_detail::dimension(rows.size()), grid_detail::rectangular_width(rows),
                        [&](int i, int j) { return rows[i][j]; }) {}

    int height() const { return h_; }
    int width() const { return w_; }

    hash_type get(GridRect rect) const {
        assert(rect.in_bounds(h_, w_));
        const auto remove_top = [&](int j) {
            return sub(prefix_[index(rect.bottom, j)],
                       RollingHash::mul(prefix_[index(rect.top, j)], row_power_[rect.height()]));
        };
        return sub(remove_top(rect.right), RollingHash::mul(remove_top(rect.left), column_power_[rect.width()]));
    }
    hash_type get(int top, int bottom, int left, int right) const {
        return get(GridRect{top, bottom, left, right});
    }

    std::vector<std::pair<int, int>> find_all(const RollingHash2D& pattern) const {
        std::vector<std::pair<int, int>> matches;
        const int ph = pattern.height(), pw = pattern.width();
        if (ph > h_ || pw > w_) return matches;
        const hash_type target = pattern.get(0, ph, 0, pw);
        for (long long i = 0; i <= h_ - ph; ++i) {
            for (long long j = 0; j <= w_ - pw; ++j) {
                const int top = static_cast<int>(i), left = static_cast<int>(j);
                if (get(top, top + ph, left, left + pw) == target) matches.emplace_back(top, left);
            }
        }
        return matches;
    }
};

#endif // RollingHash2D_HPP
