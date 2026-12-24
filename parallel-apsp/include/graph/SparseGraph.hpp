#pragma once
#include <vector>
#include <limits>
#include <random>
#include <fstream>
#include <stdexcept>
#include <string>

constexpr long long INF = std::numeric_limits<long long>::max() / 4;

struct EdgeInput {
    int u, v;
    long long weight;
};

class SparseGraph {
public:
    int V = 0;
    int E = 0;
    std::vector<int> row_ptr;        // Size V + 1
    std::vector<int> col_idx;        // Size E
    std::vector<long long> weights;  // Size E

    SparseGraph() = default;

    SparseGraph(int vertices, const std::vector<EdgeInput>& edges)
        : V(vertices), E(static_cast<int>(edges.size())) {
        row_ptr.assign(V + 1, 0);
        for (const auto& e : edges) {
            row_ptr[e.u + 1]++;
        }
        for (int i = 0; i < V; ++i) {
            row_ptr[i + 1] += row_ptr[i];
        }

        col_idx.resize(E);
        weights.resize(E);
        std::vector<int> cursor = row_ptr;

        for (const auto& e : edges) {
            int pos = cursor[e.u]++;
            col_idx[pos] = e.v;
            weights[pos] = e.weight;
        }
    }

    // Load plain-text edge list: first line "V E", followed by "u v weight"
    static SparseGraph fromFile(const std::string& filename) {
        std::ifstream in(filename);
        if (!in) throw std::runtime_error("Cannot open graph file: " + filename);
        int v, e;
        in >> v >> e;
        std::vector<EdgeInput> edges;
        edges.reserve(e);
        for (int i = 0; i < e; ++i) {
            int u, to;
            long long w;
            in >> u >> to >> w;
            edges.push_back({u, to, w});
        }
        return SparseGraph(v, edges);
    }

    // Generates a sparse directed graph with safe negative weights (no negative cycles)
    static SparseGraph generateRandom(int vertices, int edges_count, bool allow_negative = true, unsigned int seed = 42) {
        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> v_dist(0, vertices - 1);
        std::uniform_int_distribution<long long> base_w(1, 25);
        std::uniform_int_distribution<long long> pot_dist(0, 40);

        std::vector<long long> hidden_potential(vertices, 0);
        if (allow_negative) {
            for (int i = 0; i < vertices; ++i) hidden_potential[i] = pot_dist(rng);
        }

        std::vector<EdgeInput> edges;
        edges.reserve(edges_count);
        for (int i = 0; i < edges_count; ++i) {
            int u = v_dist(rng);
            int v = v_dist(rng);
            if (u == v) v = (v + 1) % vertices;
            // w = base + p[v] - p[u] guarantees negative weights exist with zero negative cycles
            long long w = base_w(rng) + hidden_potential[v] - hidden_potential[u];
            edges.push_back({u, v, w});
        }
        return SparseGraph(vertices, edges);
    }
};