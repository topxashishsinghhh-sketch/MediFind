#pragma once
#include "product.h"
#include "repositories/repository_interfaces.h"
#include "dsa/bst.h"
#include <optional>
#include <string>
#include <vector>

class InventoryService {
private:
    IProductRepository& productRepo;
    IBatchRepository& batchRepo;

public:
    InventoryService(IProductRepository& prodRepo, IBatchRepository& batRepo);

    int getAvailableStock(int productId);
    bool hasSufficientStock(int productId, int quantity);
    double getLowestActivePrice(int productId);

    struct BatchAllocation {
        int batchId;
        int quantity;
    };

    std::vector<BatchAllocation> allocateStockFEFO(int productId, int quantity);
    bool reserveStockFEFO(int productId, int quantity,
                          std::vector<BatchAllocation>& outAllocations);
    void releaseReservedStock(const std::vector<BatchAllocation>& allocations);
    bool deductStockAfterPayment(const std::vector<BatchAllocation>& allocations);
    void checkExpiry(const std::string& currentDate);

    // Uses ExpiryBST in-order traversal to return batches in FEFO order
    std::vector<Batch> getBatchesFEFO(int productId);
    double getInventoryValue(int productId = -1);
};
