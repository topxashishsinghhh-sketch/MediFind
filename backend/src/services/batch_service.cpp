#include "batch_service.h"

BatchService::BatchService(IBatchRepository& repo) : batchRepo(repo) {}

std::vector<Batch> BatchService::listBatchesByProduct(int productId) {
    return batchRepo.findByProduct(productId);
}

std::vector<Batch> BatchService::listExpiredBatches() {
    return batchRepo.findExpired();
}

std::vector<Batch> BatchService::listBlockedBatches() {
    return batchRepo.findBlocked();
}

std::vector<Batch> BatchService::listLowStockBatches(int threshold) {
    return batchRepo.findLowStock(threshold);
}

int BatchService::createBatch(int productId, const std::string& manufacturingDate,
                              const std::string& expiryDate, double purchasePrice,
                              double sellingPrice, int physicalQuantity, int supplierId) {
    if (productId <= 0 || manufacturingDate.empty() || expiryDate.empty()) {
        return -1;
    }
    if (sellingPrice < purchasePrice || purchasePrice < 0.0) {
        return -2;
    }
    if (physicalQuantity < 0) {
        return -3;
    }
    Batch b;
    b.setId(0);
    b.productId = productId;
    b.manufacturingDate = manufacturingDate;
    b.expiryDate = expiryDate;
    b.purchasePrice = purchasePrice;
    b.sellingPrice = sellingPrice;
    b.physicalQuantity = physicalQuantity;
    b.reservedQuantity = 0;
    b.blockedQuantity = 0;
    b.supplierId = supplierId;
    b.isExpired = false;
    b.isBlocked = false;
    return batchRepo.create(b);
}

bool BatchService::markExpired(int batchId) {
    auto opt = batchRepo.findById(batchId);
    if (!opt.has_value()) return false;
    Batch b = opt.value();
    b.isExpired = true;
    return batchRepo.updateBatch(batchId, b);
}

bool BatchService::markBlocked(int batchId) {
    auto opt = batchRepo.findById(batchId);
    if (!opt.has_value()) return false;
    Batch b = opt.value();
    b.isBlocked = true;
    return batchRepo.updateBatch(batchId, b);
}

bool BatchService::unblockBatch(int batchId) {
    auto opt = batchRepo.findById(batchId);
    if (!opt.has_value()) return false;
    Batch b = opt.value();
    b.isBlocked = false;
    return batchRepo.updateBatch(batchId, b);
}

bool BatchService::adjustStock(int batchId, int newPhysicalQuantity) {
    auto opt = batchRepo.findById(batchId);
    if (!opt.has_value()) return false;
    Batch b = opt.value();
    if (newPhysicalQuantity < b.reservedQuantity + b.blockedQuantity) return false;
    b.physicalQuantity = newPhysicalQuantity;
    return batchRepo.updateBatch(batchId, b);
}

bool BatchService::reserveStock(int batchId, int quantity) {
    return batchRepo.reserveStock(batchId, quantity);
}

bool BatchService::releaseStock(int batchId, int quantity) {
    return batchRepo.releaseStock(batchId, quantity);
}

bool BatchService::deductStock(int batchId, int quantity) {
    return batchRepo.deductStock(batchId, quantity);
}

std::optional<Batch> BatchService::getBatch(int batchId) {
    return batchRepo.findById(batchId);
}
