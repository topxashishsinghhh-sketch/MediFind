#pragma once
#include <vector>
#include <optional>
#include <functional>

// Custom Hash Table - Separate Chaining with dynamic rehashing.
// Average lookup O(1).
template<typename K, typename V>
class HashTable {
private:
    struct Entry {
        K key;
        V value;
        bool occupied;
        Entry() : key{}, value{}, occupied(false) {}
        Entry(const K& k, const V& v, bool occ) : key(k), value(v), occupied(occ) {}
    };

    std::vector<std::vector<Entry>> buckets;
    size_t numElements;
    size_t bucketCount;
    static constexpr double MAX_LOAD_FACTOR = 0.75;

    size_t hash(const K& key) const {
        return std::hash<K>{}(key) % bucketCount;
    }

    void rehash() {
        std::vector<std::vector<Entry>> oldBuckets = std::move(buckets);
        bucketCount *= 2;
        buckets.assign(bucketCount, {});
        numElements = 0;
        for (const auto& chain : oldBuckets) {
            for (const auto& entry : chain) {
                if (entry.occupied) {
                    insert(entry.key, entry.value);
                }
            }
        }
    }

public:
    explicit HashTable(size_t initialCapacity = 16)
        : numElements(0), bucketCount(initialCapacity > 0 ? initialCapacity : 16) {
        buckets.assign(bucketCount, {});
    }

    bool insert(const K& key, const V& value) {
        if (static_cast<double>(numElements + 1) / static_cast<double>(bucketCount) > MAX_LOAD_FACTOR) {
            rehash();
        }
        size_t idx = hash(key);
        for (auto& entry : buckets[idx]) {
            if (entry.occupied && entry.key == key) {
                entry.value = value;
                return true;
            }
        }
        buckets[idx].push_back(Entry{key, value, true});
        ++numElements;
        return true;
    }

    std::optional<V> search(const K& key) const {
        size_t idx = hash(key);
        for (const auto& entry : buckets[idx]) {
            if (entry.occupied && entry.key == key) {
                return entry.value;
            }
        }
        return std::nullopt;
    }

    bool remove(const K& key) {
        size_t idx = hash(key);
        auto& chain = buckets[idx];
        for (size_t i = 0; i < chain.size(); ++i) {
            if (chain[i].occupied && chain[i].key == key) {
                chain.erase(chain.begin() + static_cast<std::ptrdiff_t>(i));
                --numElements;
                return true;
            }
        }
        return false;
    }

    void clear() {
        buckets.assign(bucketCount, {});
        numElements = 0;
    }

    size_t size() const { return numElements; }
    bool empty() const { return numElements == 0; }
};
