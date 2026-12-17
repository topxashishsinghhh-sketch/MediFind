#pragma once
#include "product.h"
#include "repositories/csv_repository.h"
#include "repositories/repository_interfaces.h"
#include <string>

class ProductRepository : public CsvRepository<Product>, public IProductRepository {
public:
    explicit ProductRepository(const std::string& filePath) : CsvRepository<Product>(filePath) {}

    std::optional<Product> findById(int id) override {
        return CsvRepository<Product>::findById(id);
    }

    std::vector<Product> findAll() override {
        return CsvRepository<Product>::findAll();
    }

    int create(Product item) override {
        return CsvRepository<Product>::create(std::move(item));
    }

    bool update(int id, const Product& item) override {
        return CsvRepository<Product>::update(id, item);
    }

    bool remove(int id) override {
        return CsvRepository<Product>::remove(id);
    }

    std::vector<Product> findByCategory(ProductCategory category) override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Product> result;
        for (auto& [id, product] : cache) {
            if (product.category == category && !product.isArchived) {
                result.push_back(product);
            }
        }
        return result;
    }

    std::vector<Product> findArchived() override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Product> result;
        for (auto& [id, product] : cache) {
            if (product.isArchived) {
                result.push_back(product);
            }
        }
        return result;
    }

    bool existsByNameAndBrand(const std::string& name, const std::string& brand) override {
        std::lock_guard<std::mutex> lock(mutex);
        for (auto& [id, product] : cache) {
            if (product.name == name && product.brand == brand) {
                return true;
            }
        }
        return false;
    }
};

class BatchRepository : public CsvRepository<Batch>, public IBatchRepository {
public:
    explicit BatchRepository(const std::string& filePath) : CsvRepository<Batch>(filePath) {}

    std::vector<Batch> findAll() override {
        return CsvRepository<Batch>::findAll();
    }

    int create(Batch item) override {
        return CsvRepository<Batch>::create(std::move(item));
    }

    std::vector<Batch> findByProduct(int productId) override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Batch> result;
        for (auto& [id, batch] : cache) {
            if (batch.productId == productId) {
                result.push_back(batch);
            }
        }
        return result;
    }

    std::vector<Batch> findExpired() override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Batch> result;
        for (auto& [id, batch] : cache) {
            if (batch.isExpired) {
                result.push_back(batch);
            }
        }
        return result;
    }

    std::vector<Batch> findBlocked() override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Batch> result;
        for (auto& [id, batch] : cache) {
            if (batch.isBlocked) {
                result.push_back(batch);
            }
        }
        return result;
    }

    std::vector<Batch> findLowStock(int threshold) override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Batch> result;
        for (auto& [id, batch] : cache) {
            if (!batch.isExpired && !batch.isBlocked &&
                batch.availableStock() > 0 && batch.availableStock() <= threshold) {
                result.push_back(batch);
            }
        }
        return result;
    }

    bool reserveStock(int batchId, int quantity) override {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = cache.find(batchId);
        if (it == cache.end()) return false;
        if (quantity <= 0 || it->second.isExpired || it->second.isBlocked) return false;
        if (it->second.availableStock() < quantity) return false;
        it->second.reservedQuantity += quantity;
        persist();
        return true;
    }

    bool releaseStock(int batchId, int quantity) override {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = cache.find(batchId);
        if (it == cache.end()) return false;
        if (quantity <= 0 || it->second.reservedQuantity < quantity) return false;
        it->second.reservedQuantity -= quantity;
        persist();
        return true;
    }

    bool deductStock(int batchId, int quantity) override {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = cache.find(batchId);
        if (it == cache.end()) return false;
        if (quantity <= 0 || it->second.reservedQuantity < quantity) return false;
        it->second.reservedQuantity -= quantity;
        it->second.physicalQuantity -= quantity;
        persist();
        return true;
    }

    bool restoreSoldStock(int batchId, int quantity) override {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = cache.find(batchId);
        if (it == cache.end()) return false;
        if (quantity <= 0) return false;
        it->second.physicalQuantity += quantity;
        persist();
        return true;
    }

    std::optional<Batch> findById(int id) override {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = cache.find(id);
        if (it == cache.end()) return std::nullopt;
        return it->second;
    }

    bool updateBatch(int id, const Batch& batch) override {
        std::lock_guard<std::mutex> lock(mutex);
        if (cache.find(id) == cache.end()) return false;
        cache[id] = batch;
        persist();
        return true;
    }
};
