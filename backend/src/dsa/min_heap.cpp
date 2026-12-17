#include "dsa/min_heap.h"

void MinHeap::siftUp(size_t idx) {
    while (idx > 0) {
        size_t parent = (idx - 1) / 2;
        if (!(heap[parent] > heap[idx])) break;
        std::swap(heap[idx], heap[parent]);
        idx = parent;
    }
}

void MinHeap::siftDown(size_t idx) {
    size_t n = heap.size();
    while (true) {
        size_t left = 2 * idx + 1;
        size_t right = 2 * idx + 2;
        size_t smallest = idx;
        if (left < n && heap[smallest] > heap[left]) smallest = left;
        if (right < n && heap[smallest] > heap[right]) smallest = right;
        if (smallest == idx) break;
        std::swap(heap[idx], heap[smallest]);
        idx = smallest;
    }
}

void MinHeap::insert(int priority, int entityId, const std::string& message, const std::string& type) {
    heap.push_back(AlertItem{priority, entityId, message, type});
    siftUp(heap.size() - 1);
}

std::optional<AlertItem> MinHeap::removeMin() {
    if (heap.empty()) return std::nullopt;
    AlertItem min = heap[0];
    heap[0] = heap.back();
    heap.pop_back();
    if (!heap.empty()) siftDown(0);
    return min;
}

std::optional<AlertItem> MinHeap::peek() const {
    if (heap.empty()) return std::nullopt;
    return heap[0];
}

size_t MinHeap::size() const { return heap.size(); }
bool MinHeap::empty() const { return heap.empty(); }
