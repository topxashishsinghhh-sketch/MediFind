#include "expiry_service.h"
#include <chrono>
#include <ctime>
#include <sstream>
#include <unordered_map>

ExpiryService::ExpiryService(IProductRepository& prodRepo, IBatchRepository& batRepo)
    : productRepo(prodRepo), batchRepo(batRepo) {}

int ExpiryService::daysUntilExpiry(const std::string& expiryDate) {
    int year = 0, month = 0, day = 0;
    char dash1 = 0, dash2 = 0;
    std::istringstream iss(expiryDate);
    if (!(iss >> year >> dash1 >> month >> dash2 >> day) || dash1 != '-' || dash2 != '-') {
        return 9999;
    }

    std::tm expTm{};
    expTm.tm_year = year - 1900;
    expTm.tm_mon = month - 1;
    expTm.tm_mday = day;
    expTm.tm_hour = 0;
    expTm.tm_min = 0;
    expTm.tm_sec = 0;

    std::time_t expTime = std::mktime(&expTm);
    if (expTime == static_cast<std::time_t>(-1)) return 9999;

    std::time_t nowTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    double diffSeconds = std::difftime(expTime, nowTime);
    return static_cast<int>(diffSeconds / 86400.0);
}

std::vector<ExpiryAlert> ExpiryService::getExpiryAlerts(int daysThreshold) {
    std::vector<ExpiryAlert> alerts;
    auto allBatches = batchRepo.findAll();
    std::unordered_map<int, std::string> prodNames;
    for (const auto& p : productRepo.findAll()) {
        prodNames[p.id()] = p.name;
    }

    MinHeap heap;
    std::unordered_map<int, int> batchToProduct;
    for (const auto& b : allBatches) {
        if (b.availableStock() <= 0 && !b.isExpired) continue;
        int days = daysUntilExpiry(b.expiryDate);
        if (b.isExpired || days <= daysThreshold) {
            std::string pName = prodNames.count(b.productId) ? prodNames[b.productId] : ("Product #" + std::to_string(b.productId));
            std::string msg = (days < 0 || b.isExpired)
                ? ("Expired: " + pName + " (Batch #" + std::to_string(b.id()) + ", expired " + b.expiryDate + ")")
                : ("Expiring in " + std::to_string(days) + "d: " + pName + " (Batch #" + std::to_string(b.id()) + ", exp " + b.expiryDate + ")");
            heap.insert(days, b.id(), msg, "expiry");
            batchToProduct[b.id()] = b.productId;
        }
    }

    while (!heap.empty()) {
        auto item = heap.removeMin().value();
        alerts.push_back({item.priority, item.entityId, batchToProduct[item.entityId], item.type, item.message});
    }
    return alerts;
}

std::vector<ExpiryAlert> ExpiryService::getLowStockAlerts(int threshold) {
    std::vector<ExpiryAlert> alerts;
    auto batches = batchRepo.findLowStock(threshold);
    std::unordered_map<int, std::string> prodNames;
    for (const auto& p : productRepo.findAll()) {
        prodNames[p.id()] = p.name;
    }

    MinHeap heap;
    std::unordered_map<int, int> batchToProduct;
    for (const auto& b : batches) {
        int avail = b.availableStock();
        std::string pName = prodNames.count(b.productId) ? prodNames[b.productId] : ("Product #" + std::to_string(b.productId));
        std::string msg = "Low stock: " + pName + " (Batch #" + std::to_string(b.id()) + " has " + std::to_string(avail) + " units left)";
        heap.insert(avail, b.id(), msg, "low_stock");
        batchToProduct[b.id()] = b.productId;
    }

    while (!heap.empty()) {
        auto item = heap.removeMin().value();
        alerts.push_back({item.priority, item.entityId, batchToProduct[item.entityId], item.type, item.message});
    }
    return alerts;
}

std::vector<ExpiryAlert> ExpiryService::getExpiredAlerts() {
    return getExpiryAlerts(0);
}

std::vector<ExpiryAlert> ExpiryService::getUrgentAlerts(int limit, int daysThreshold, int stockThreshold) {
    MinHeap heap;
    std::unordered_map<int, int> batchToProduct;

    for (const auto& a : getExpiryAlerts(daysThreshold)) {
        heap.insert(a.priority, a.batchId, a.message, a.type);
        batchToProduct[a.batchId] = a.productId;
    }
    for (const auto& a : getLowStockAlerts(stockThreshold)) {
        heap.insert(a.priority, a.batchId, a.message, a.type);
        batchToProduct[a.batchId] = a.productId;
    }

    std::vector<ExpiryAlert> urgent;
    for (int i = 0; i < limit && !heap.empty(); ++i) {
        auto item = heap.removeMin().value();
        urgent.push_back({item.priority, item.entityId, batchToProduct[item.entityId], item.type, item.message});
    }
    return urgent;
}
