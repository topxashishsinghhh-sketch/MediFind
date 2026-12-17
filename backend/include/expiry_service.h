#pragma once
#include "product.h"
#include "repositories/repository_interfaces.h"
#include "dsa/min_heap.h"
#include <string>
#include <vector>

struct ExpiryAlert {
    int priority;       // lower = more urgent (days until expiry or stock level)
    int batchId;
    int productId;
    std::string type;   // "expiry" or "low_stock"
    std::string message;
};

class ExpiryService {
private:
    IProductRepository& productRepo;
    IBatchRepository& batchRepo;

    static int daysUntilExpiry(const std::string& expiryDate);

public:
    ExpiryService(IProductRepository& prodRepo, IBatchRepository& batRepo);

    std::vector<ExpiryAlert> getExpiryAlerts(int daysThreshold = 90);
    std::vector<ExpiryAlert> getLowStockAlerts(int threshold = 10);
    std::vector<ExpiryAlert> getExpiredAlerts();
    std::vector<ExpiryAlert> getUrgentAlerts(int limit = 20, int daysThreshold = 90, int stockThreshold = 10);
};
