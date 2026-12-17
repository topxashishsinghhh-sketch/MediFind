#include "inventory_service.h"
#include <algorithm>
#include <unordered_map>

InventoryService::InventoryService(IProductRepository& prodRepo, IBatchRepository& batRepo)
    : productRepo(prodRepo), batchRepo(batRepo) {}

int InventoryService::getAvailableStock(int productId) {
    auto batches = batchRepo.findByProduct(productId);
    int total = 0;
    for (const auto& b : batches) {
        if (b.isExpired || b.isBlocked) continue;
        int avail = b.availableStock();
        if (avail > 0) total += avail;
    }
    return total;
}

bool InventoryService::hasSufficientStock(int productId, int quantity) {
    return quantity > 0 && getAvailableStock(productId) >= quantity;
}

double InventoryService::getLowestActivePrice(int productId) {
    auto ordered = getBatchesFEFO(productId);
    for (const auto& b : ordered) {
        if (!b.isExpired && !b.isBlocked && b.availableStock() > 0) {
            return b.sellingPrice;
        }
    }
    for (const auto& b : ordered) {
        return b.sellingPrice;
    }
    return 0.0;
}

std::vector<Batch> InventoryService::getBatchesFEFO(int productId) {
    auto batches = batchRepo.findByProduct(productId);
    ExpiryBST bst;
    std::unordered_map<int, Batch> byId;
    for (const auto& b : batches) {
        bst.insert(b.id(), b.expiryDate, b.productId);
        byId[b.id()] = b;
    }

    std::vector<Batch> ordered;
    ordered.reserve(batches.size());
    for (BatchNode* node : bst.getExpiryOrder()) {
        auto it = byId.find(node->batchId);
        if (it != byId.end()) {
            ordered.push_back(it->second);
        }
    }
    return ordered;
}

std::vector<InventoryService::BatchAllocation> InventoryService::allocateStockFEFO(int productId, int quantity) {
    std::vector<BatchAllocation> allocations;
    if (quantity <= 0) return allocations;

    auto batches = getBatchesFEFO(productId);
    int remaining = quantity;
    for (const auto& batch : batches) {
        if (remaining <= 0) break;
        if (batch.isExpired || batch.isBlocked) continue;
        int avail = batch.availableStock();
        if (avail <= 0) continue;
        int take = std::min(avail, remaining);
        allocations.push_back({batch.id(), take});
        remaining -= take;
    }
    return allocations;
}

bool InventoryService::reserveStockFEFO(int productId, int quantity,
                                        std::vector<BatchAllocation>& outAllocations) {
    if (!hasSufficientStock(productId, quantity)) return false;

    auto allocations = allocateStockFEFO(productId, quantity);
    int totalAllocated = 0;
    for (const auto& a : allocations) totalAllocated += a.quantity;
    if (totalAllocated < quantity) return false;

    for (size_t i = 0; i < allocations.size(); ++i) {
        if (!batchRepo.reserveStock(allocations[i].batchId, allocations[i].quantity)) {
            for (size_t j = 0; j < i; ++j) {
                batchRepo.releaseStock(allocations[j].batchId, allocations[j].quantity);
            }
            return false;
        }
    }

    outAllocations = std::move(allocations);
    return true;
}

void InventoryService::releaseReservedStock(const std::vector<BatchAllocation>& allocations) {
    for (const auto& a : allocations) {
        batchRepo.releaseStock(a.batchId, a.quantity);
    }
}

bool InventoryService::deductStockAfterPayment(const std::vector<BatchAllocation>& allocations) {
    for (const auto& a : allocations) {
        if (!batchRepo.deductStock(a.batchId, a.quantity)) {
            return false;
        }
    }
    return true;
}

void InventoryService::checkExpiry(const std::string& currentDate) {
    auto allBatches = batchRepo.findAll();
    for (auto& batch : allBatches) {
        if (!batch.isExpired && batch.expiryDate < currentDate) {
            batch.isExpired = true;
            batchRepo.updateBatch(batch.id(), batch);
        }
    }
}

double InventoryService::getInventoryValue(int productId) {
    double total = 0.0;
    auto allBatches = batchRepo.findAll();
    for (const auto& batch : allBatches) {
        if (batch.isExpired || batch.isBlocked) continue;
        if (productId == -1 || batch.productId == productId) {
            total += batch.sellingPrice * std::max(0, batch.availableStock());
        }
    }
    return total;
}
