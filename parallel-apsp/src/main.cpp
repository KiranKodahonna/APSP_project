#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <omp.h>

#include "graph/SparseGraph.hpp"
#include "heaps/BinaryHeap.hpp"
#include "heaps/FibonacciHeap.hpp"

// Phase 1: Bellman-Ford from virtual super-source (all h[v] initialized to 0)
bool computeJohnsonPotentials(const SparseGraph& g, std::vector<long long>& h) {
    h.assign(g.V, 0);
    for (int iter = 0; iter < g.V; ++iter) {
        bool updated = false;
        for (int u = 0; u < g.V; ++u) {
            for (int e = g.row_ptr[u]; e < g.row_ptr[u + 1]; ++e) {
                int v = g.col_idx[e];
                long long w = g.weights[e];
                if (h[u] + w < h[v]) {
                    if (iter == g.V - 1) return false; // Negative cycle detected
                    h[v] = h[u] + w;
                    updated = true;
                }
            }
        }
        if (!updated) break; // Early exit
    }
    return true;
}

// Single-Source Dijkstra using in-place decreaseKey
void runDijkstra(const SparseGraph& g, const std::vector<long long>& w_hat,
                 int src, IPriorityQueue& pq, std::vector<long long>& dist) {
    dist.assign(g.V, INF);
    dist[src] = 0;
    pq.clear();
    pq.insert(src, 0);

    while (!pq.empty()) {
        int u = pq.extractMin();
        long long du = dist[u];
        for (int e = g.row_ptr[u]; e < g.row_ptr[u + 1]; ++e) {
            int v = g.col_idx[e];
            long long nd = du + w_hat[e];
            if (nd < dist[v]) {
                bool unvisited = (dist[v] == INF);
                dist[v] = nd;
                if (unvisited) pq.insert(v, nd);
                else pq.decreaseKey(v, nd);
            }
        }
    }
}

// Full Parallel Johnson's APSP templated on HeapType
template <typename HeapType>
std::vector<std::vector<long long>> parallelJohnsonAPSP(
    const SparseGraph& g, int num_threads, double& elapsed_ms, HeapStats& total_stats) {

    auto t0 = std::chrono::high_resolution_clock::now();

    std::vector<long long> h;
    if (!computeJohnsonPotentials(g, h)) {
        throw std::runtime_error("Negative-weight cycle detected!");
    }

    // Reweight edges: w_hat(u, v) = w(u, v) + h(u) - h(v) >= 0
    std::vector<long long> w_hat(g.E);
    for (int u = 0; u < g.V; ++u) {
        for (int e = g.row_ptr[u]; e < g.row_ptr[u + 1]; ++e) {
            w_hat[e] = g.weights[e] + h[u] - h[g.col_idx[e]];
        }
    }

    std::vector<std::vector<long long>> apsp(g.V, std::vector<long long>(g.V, INF));
    total_stats.reset();

    #pragma omp parallel num_threads(num_threads)
    {
        HeapType local_pq;
        local_pq.init(g.V);
        std::vector<long long> local_dist(g.V, INF);

        #pragma omp for schedule(dynamic, 16)
        for (int s = 0; s < g.V; ++s) {
            runDijkstra(g, w_hat, s, local_pq, local_dist);
            for (int v = 0; v < g.V; ++v) {
                if (local_dist[v] < INF) {
                    apsp[s][v] = local_dist[v] - h[s] + h[v];
                }
            }
        }

        #pragma omp critical
        {
            total_stats.inserts += local_pq.stats.inserts;
            total_stats.extract_mins += local_pq.stats.extract_mins;
            total_stats.decrease_keys += local_pq.stats.decrease_keys;
            total_stats.cascading_cuts += local_pq.stats.cascading_cuts;
        }
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return apsp;
}

// Ground-truth O(V^3) Floyd-Warshall validator for small graphs
std::vector<std::vector<long long>> floydWarshall(const SparseGraph& g) {
    std::vector<std::vector<long long>> d(g.V, std::vector<long long>(g.V, INF));
    for (int i = 0; i < g.V; ++i) d[i][i] = 0;
    for (int u = 0; u < g.V; ++u) {
        for (int e = g.row_ptr[u]; e < g.row_ptr[u + 1]; ++e) {
            int v = g.col_idx[e];
            if (g.weights[e] < d[u][v]) d[u][v] = g.weights[e];
        }
    }
    for (int k = 0; k < g.V; ++k)
        for (int i = 0; i < g.V; ++i)
            if (d[i][k] < INF)
                for (int j = 0; j < g.V; ++j)
                    if (d[k][j] < INF && d[i][k] + d[k][j] < d[i][j])
                        d[i][j] = d[i][k] + d[k][j];
    return d;
}

int main() {
    std::cout << "=== 1. Correctness Verification (V=100, E=800, Negative Weights) ===\n";
    SparseGraph small_g = SparseGraph::generateRandom(100, 800, true, 123);
    auto fw = floydWarshall(small_g);

    double t_bin = 0, t_fib = 0;
    HeapStats s_bin, s_fib;
    auto res_bin = parallelJohnsonAPSP<BinaryHeap>(small_g, 4, t_bin, s_bin);
    auto res_fib = parallelJohnsonAPSP<FibonacciHeap>(small_g, 4, t_fib, s_fib);

    bool ok_bin = (res_bin == fw);
    bool ok_fib = (res_fib == fw);
    std::cout << "BinaryHeap vs Floyd-Warshall:    " << (ok_bin ? "PASSED" : "FAILED") << "\n";
    std::cout << "FibonacciHeap vs Floyd-Warshall: " << (ok_fib ? "PASSED" : "FAILED") << "\n\n";

    std::cout << "=== 2. Mini Benchmark (V=1000, E=10000, Negative Weights) ===\n";
    SparseGraph med_g = SparseGraph::generateRandom(1000, 10000, true, 42);
    for (int threads : {1, 2, 4}) {
        parallelJohnsonAPSP<BinaryHeap>(med_g, threads, t_bin, s_bin);
        parallelJohnsonAPSP<FibonacciHeap>(med_g, threads, t_fib, s_fib);
        std::cout << "Threads: " << threads
                  << " | BinaryHeap: " << std::fixed << std::setprecision(2) << t_bin << " ms"
                  << " | FibonacciHeap: " << t_fib << " ms"
                  << " (DecKeys: " << s_fib.decrease_keys
                  << ", Cuts: " << s_fib.cascading_cuts << ")\n";
    }
    return 0;
}