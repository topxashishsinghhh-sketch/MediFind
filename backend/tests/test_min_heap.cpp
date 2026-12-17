#include "test_framework.h"
#include "dsa/min_heap.h"

TEST(MinHeapInsertAndRemoveMin) {
    MinHeap heap;
    heap.insert(5, 100, "low priority", "info");
    heap.insert(1, 101, "high priority", "expiry");
    heap.insert(3, 102, "medium priority", "low_stock");

    ASSERT_EQ(3u, heap.size());
    ASSERT_FALSE(heap.empty());

    auto item = heap.removeMin();
    ASSERT_TRUE(item.has_value());
    ASSERT_EQ(1, item.value().priority);
    ASSERT_EQ(101, item.value().entityId);
    ASSERT_EQ(std::string("high priority"), item.value().message);
}

TEST(MinHeapOrdering) {
    MinHeap heap;
    heap.insert(10, 1, "ten", "info");
    heap.insert(1, 2, "one", "info");
    heap.insert(5, 3, "five", "info");
    heap.insert(3, 4, "three", "info");

    auto r1 = heap.removeMin().value();
    auto r2 = heap.removeMin().value();
    auto r3 = heap.removeMin().value();
    auto r4 = heap.removeMin().value();

    ASSERT_EQ(1, r1.priority);
    ASSERT_EQ(3, r2.priority);
    ASSERT_EQ(5, r3.priority);
    ASSERT_EQ(10, r4.priority);
}

TEST(MinHeapPeek) {
    MinHeap heap;
    heap.insert(5, 1, "five", "info");
    heap.insert(2, 2, "two", "info");

    auto peek = heap.peek();
    ASSERT_TRUE(peek.has_value());
    ASSERT_EQ(2, peek.value().priority);
    ASSERT_EQ(2u, heap.size());
}

TEST(MinHeapEmpty) {
    MinHeap heap;
    ASSERT_TRUE(heap.empty());
    ASSERT_EQ(0u, heap.size());
    ASSERT_FALSE(heap.removeMin().has_value());
    ASSERT_FALSE(heap.peek().has_value());
}
