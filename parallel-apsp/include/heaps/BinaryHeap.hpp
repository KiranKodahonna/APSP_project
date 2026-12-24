#pragma once
#include "IPriorityQueue.hpp"
#include <vector>
#include <utility>
#include <stdexcept>

class BinaryHeap : public IPriorityQueue {
private:
    std::vector<std::pair<long long, int>> heap; // {key, vertex}
    std::vector<int> pos;                        // vertex -> index in heap (-1 if absent)

    void swapNodes(int i, int j) {
        std::swap(heap[i], heap[j]);
        pos[heap[i].second] = i;
        pos[heap[j].second] = j;
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (heap[i].first < heap[parent].first) {
                swapNodes(i, parent);
                i = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(int i) {
        int n = static_cast<int>(heap.size());
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;

            if (left < n && heap[left].first < heap[smallest].first) smallest = left;
            if (right < n && heap[right].first < heap[smallest].first) smallest = right;

            if (smallest != i) {
                swapNodes(i, smallest);
                i = smallest;
            } else {
                break;
            }
        }
    }

public:
    void init(int max_vertices) override {
        pos.assign(max_vertices, -1);
        heap.clear();
        heap.reserve(max_vertices);
        stats.reset();
    }

    void clear() override {
        for (const auto& item : heap) pos[item.second] = -1;
        heap.clear();
    }

    bool empty() const override { return heap.empty(); }

    void insert(int vertex, long long key) override {
        stats.inserts++;
        int idx = static_cast<int>(heap.size());
        heap.push_back({key, vertex});
        pos[vertex] = idx;
        siftUp(idx);
    }

    int extractMin() override {
        if (heap.empty()) throw std::runtime_error("extractMin on empty BinaryHeap");
        stats.extract_mins++;
        int min_v = heap[0].second;
        pos[min_v] = -1;
        if (heap.size() > 1) {
            heap[0] = heap.back();
            pos[heap[0].second] = 0;
            heap.pop_back();
            siftDown(0);
        } else {
            heap.pop_back();
        }
        return min_v;
    }

    void decreaseKey(int vertex, long long newKey) override {
        int idx = pos[vertex];
        if (idx == -1 || newKey >= heap[idx].first) return;
        stats.decrease_keys++;
        heap[idx].first = newKey;
        siftUp(idx);
    }
};