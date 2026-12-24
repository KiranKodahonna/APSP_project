#pragma once

struct HeapStats {
    long long inserts = 0;
    long long extract_mins = 0;
    long long decrease_keys = 0;
    long long cascading_cuts = 0;

    void reset() {
        inserts = extract_mins = decrease_keys = cascading_cuts = 0;
    }
};

class IPriorityQueue {
public:
    HeapStats stats;

    virtual void init(int max_vertices) = 0;
    virtual void clear() = 0;
    virtual bool empty() const = 0;
    virtual void insert(int vertex, long long key) = 0;
    virtual int extractMin() = 0;
    virtual void decreaseKey(int vertex, long long newKey) = 0;
    virtual ~IPriorityQueue() = default;
};