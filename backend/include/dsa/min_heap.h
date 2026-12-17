#pragma once
#include <optional>
#include <string>
#include <vector>

// Custom Min Heap - Prioritise urgent expiry and stock alerts
// Insert and remove-min O(log n)
struct AlertItem {
    int priority;       // lower = more urgent
    int entityId;
    std::string message;
    std::string type;   // "expiry", "low_stock"

    bool operator>(const AlertItem& other) const {
        return priority > other.priority;
    }
};

class MinHeap {
private:
    std::vector<AlertItem> heap;

    void siftUp(size_t idx);
    void siftDown(size_t idx);

public:
    void insert(int priority, int entityId, const std::string& message, const std::string& type);
    std::optional<AlertItem> removeMin();
    std::optional<AlertItem> peek() const;
    size_t size() const;
    bool empty() const;
};
