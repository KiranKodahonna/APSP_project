#pragma once
#include "IPriorityQueue.hpp"
#include <vector>
#include <cmath>
#include <stdexcept>

class FibonacciHeap : public IPriorityQueue {
private:
    struct Node {
        long long key = 0;
        int vertex = -1;
        int degree = 0;
        bool mark = false;
        bool in_heap = false;
        int parent = -1;
        int child = -1;
        int left = -1;
        int right = -1;
    };

    std::vector<Node> pool;
    int min_idx = -1;
    int node_count = 0;

    void addToRootList(int idx) {
        if (min_idx == -1) {
            pool[idx].left = idx;
            pool[idx].right = idx;
            min_idx = idx;
        } else {
            int l = pool[min_idx].left;
            pool[idx].left = l;
            pool[idx].right = min_idx;
            pool[l].right = idx;
            pool[min_idx].left = idx;
        }
        pool[idx].parent = -1;
    }

    void removeFromList(int idx) {
        int l = pool[idx].left;
        int r = pool[idx].right;
        pool[l].right = r;
        pool[r].left = l;
    }

    void link(int y, int x) {
        removeFromList(y);
        pool[y].parent = x;
        if (pool[x].child == -1) {
            pool[x].child = y;
            pool[y].left = y;
            pool[y].right = y;
        } else {
            int c = pool[x].child;
            int l = pool[c].left;
            pool[y].left = l;
            pool[y].right = c;
            pool[l].right = y;
            pool[c].left = y;
        }
        pool[x].degree++;
        pool[y].mark = false;
    }

    void consolidate() {
        int max_deg = static_cast<int>(std::log2(node_count + 1)) + 3;
        std::vector<int> A(max_deg + 4, -1);

        std::vector<int> roots;
        int curr = min_idx;
        if (curr != -1) {
            do {
                roots.push_back(curr);
                curr = pool[curr].right;
            } while (curr != min_idx);
        }

        for (int w : roots) {
            int x = w;
            int d = pool[x].degree;
            while (d >= static_cast<int>(A.size())) A.resize(A.size() * 2, -1);
            while (A[d] != -1) {
                int y = A[d];
                if (pool[x].key > pool[y].key) std::swap(x, y);
                link(y, x);
                A[d] = -1;
                d++;
                while (d >= static_cast<int>(A.size())) A.resize(A.size() * 2, -1);
            }
            A[d] = x;
        }

        min_idx = -1;
        for (int idx : A) {
            if (idx != -1) {
                addToRootList(idx);
                if (pool[idx].key < pool[min_idx].key) {
                    min_idx = idx;
                }
            }
        }
    }

    void cut(int x, int y) {
        if (pool[x].right == x) {
            pool[y].child = -1;
        } else {
            if (pool[y].child == x) pool[y].child = pool[x].right;
            removeFromList(x);
        }
        pool[y].degree--;
        addToRootList(x);
        pool[x].mark = false;
    }

    void cascadingCut(int y) {
        int z = pool[y].parent;
        if (z != -1) {
            if (!pool[y].mark) {
                pool[y].mark = true;
            } else {
                stats.cascading_cuts++;
                cut(y, z);
                cascadingCut(z);
            }
        }
    }

public:
    void init(int max_vertices) override {
        pool.assign(max_vertices, Node{});
        for (int i = 0; i < max_vertices; ++i) pool[i].vertex = i;
        min_idx = -1;
        node_count = 0;
        stats.reset();
    }

    void clear() override {
        min_idx = -1;
        node_count = 0;
        for (auto& n : pool) {
            n.degree = 0;
            n.mark = false;
            n.in_heap = false;
            n.parent = n.child = n.left = n.right = -1;
        }
    }

    bool empty() const override { return min_idx == -1; }

    void insert(int vertex, long long key) override {
        stats.inserts++;
        Node& n = pool[vertex];
        n.key = key;
        n.vertex = vertex;
        n.degree = 0;
        n.mark = false;
        n.in_heap = true;
        n.parent = n.child = -1;
        addToRootList(vertex);
        if (key < pool[min_idx].key) min_idx = vertex;
        node_count++;
    }

    int extractMin() override {
        if (min_idx == -1) throw std::runtime_error("extractMin on empty FibonacciHeap");
        stats.extract_mins++;
        int z = min_idx;
        if (pool[z].child != -1) {
            std::vector<int> children;
            int c = pool[z].child;
            do {
                children.push_back(c);
                c = pool[c].right;
            } while (c != pool[z].child);
            for (int child : children) addToRootList(child);
        }
        if (pool[z].right == z) {
            min_idx = -1;
        } else {
            min_idx = pool[z].right;
            removeFromList(z);
            consolidate();
        }
        pool[z].in_heap = false;
        node_count--;
        return z;
    }

    void decreaseKey(int vertex, long long newKey) override {
        if (!pool[vertex].in_heap || newKey >= pool[vertex].key) return;
        stats.decrease_keys++;
        pool[vertex].key = newKey;
        int y = pool[vertex].parent;
        if (y != -1 && pool[vertex].key < pool[y].key) {
            cut(vertex, y);
            cascadingCut(y);
        }
        if (pool[vertex].key < pool[min_idx].key) min_idx = vertex;
    }
};