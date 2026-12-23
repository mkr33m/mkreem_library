#ifndef BipartiteMatching_HPP
#define BipartiteMatching_HPP

#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <utility>
#include <vector>

// Hopcroft–Karp 法。左右の頂点番号は独立に 0 から振る。
class BipartiteMatching {
    std::vector<std::vector<int>> adj_;
    std::vector<int> left_, right_, depth_;
    int size_ = 0;
    bool dirty_ = false;

    static int checked(int n) {
        if (n < 0) throw std::length_error("BipartiteMatching: negative size");
        return n;
    }

    // 自由な右頂点に到達できる最浅の左頂点の深さ。失敗時の深さを最小点被覆にも使う。
    int bfs(std::vector<int>& queue) {
        queue.clear();
        std::fill(depth_.begin(), depth_.end(), -1);
        for (int u = 0; u < left_size(); ++u) {
            if (left_[u] == -1) {
                depth_[u] = 0;
                queue.push_back(u);
            }
        }
        for (std::size_t i = 0; i < queue.size(); ++i) {
            int u = queue[i];
            for (int v : adj_[u]) {
                int w = right_[v];
                if (w == -1) return depth_[u];
                if (depth_[w] == -1) {
                    depth_[w] = depth_[u] + 1;
                    queue.push_back(w);
                }
            }
        }
        return -1;
    }

    // 同じ層グラフで成功した経路の頂点と、行き止まりの頂点は再訪しない。
    bool augment(int start, int last, std::vector<int>& stack, std::vector<std::size_t>& next) {
        stack.clear();
        stack.push_back(start);
        next[start] = 0;
        while (!stack.empty()) {
            int u = stack.back();
            int d = depth_[u];
            while (next[u] < adj_[u].size()) {
                int v = adj_[u][next[u]++];
                int w = right_[v];
                if (w == -1 && d == last) {
                    for (auto it = stack.rbegin(); it != stack.rend(); ++it) {
                        depth_[*it] = -1;
                        right_[v] = *it;
                        std::swap(left_[*it], v);
                    }
                    return true;
                }
                if (w >= 0 && d < last && depth_[w] == d + 1) {
                    stack.push_back(w);
                    next[w] = 0;
                    break;
                }
            }
            if (stack.back() == u) {
                depth_[u] = -1;
                stack.pop_back();
            }
        }
        return false;
    }

public:
    BipartiteMatching(int n, int m)
        : adj_(checked(n)), left_(n, -1), right_(checked(m), -1), depth_(n, 0) {}

    int left_size() const { return static_cast<int>(left_.size()); }
    int right_size() const { return static_cast<int>(right_.size()); }

    void add_edge(int u, int v) {
        assert(0 <= u && u < left_size() && 0 <= v && v < right_size());
        adj_[u].push_back(v);
        dirty_ = true;
    }

    int max_matching() {
        if (!dirty_) return size_;
        // 既存のマッチングを維持し、長さ 1 の増加路を先に全て処理する。
        for (int u = 0; u < left_size(); ++u) {
            if (left_[u] != -1) continue;
            for (int v : adj_[u]) {
                if (right_[v] != -1) continue;
                left_[u] = v;
                right_[v] = u;
                ++size_;
                break;
            }
        }
        std::vector<int> buffer;
        std::vector<std::size_t> next;
        buffer.reserve(left_size());
        while (true) {
            int last = bfs(buffer);
            if (last < 0) break;
            next.resize(left_size());
            for (int u = 0; u < left_size(); ++u)
                if (left_[u] == -1 && augment(u, last, buffer, next)) ++size_;
        }
        dirty_ = false;
        return size_;
    }

    const std::vector<int>& left_match() { max_matching(); return left_; }
    const std::vector<int>& right_match() { max_matching(); return right_; }

    std::vector<std::pair<int, int>> pairs() {
        std::vector<std::pair<int, int>> result;
        result.reserve(max_matching());
        for (int u = 0; u < left_size(); ++u)
            if (left_[u] != -1) result.emplace_back(u, left_[u]);
        return result;
    }

    std::pair<std::vector<int>, std::vector<int>> minimum_vertex_cover() {
        max_matching();
        std::pair<std::vector<int>, std::vector<int>> result;
        // 未到達の左頂点と到達した右頂点。後者は必ずマッチしている。
        for (int u = 0; u < left_size(); ++u) {
            if (depth_[u] == -1) result.first.push_back(u);
            else if (left_[u] != -1) result.second.push_back(left_[u]);
        }
        return result;
    }
};

#endif // BipartiteMatching_HPP
