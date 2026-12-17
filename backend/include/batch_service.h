#pragma once
#include "product.h"
#include "repositories/repository_interfaces.h"
#include <optional>
#include <string>
#include <vector>

class BatchService {
private:
    IBatchRepository& batchRepo;

public:
    explicit BatchService(IBatchRepository& repo);

    std::vector<Batch> listBatchesByProduct(int productId);
    std::vector<Batch> listExpiredBatches();
    std::vector<Batch> listBlockedBatches();
    std::vector<Batch> listLowStockBatches(int threshold = 10);
    int createBatch(int productId, const std::string& manufacturingDate,
                    const std::string& expiryDate, double purchasePrice,
                    double sellingPrice, int physicalQuantity, int supplierId);
    bool markExpired(int batchId);
    bool markBlocked(int batchId);
    bool unblockBatch(int batchId);
    bool adjustStock(int batchId, int newPhysicalQuantity);
    bool reserveStock(int batchId, int quantity);
    bool releaseStock(int batchId, int quantity);
    bool deductStock(int batchId, int quantity);
    std::optional<Batch> getBatch(int batchId);
};
