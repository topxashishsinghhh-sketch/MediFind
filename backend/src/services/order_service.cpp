#include "order_service.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

OrderService::OrderService(IOrderRepository& ordRepo, IOrderItemRepository& itmRepo,
                           IBatchRepository& batRepo, IProductRepository& prodRepo,
                           InventoryService& invService,
                           ITransactionManager* txMgr,
                           IAuditRepository* audRepo)
    : orderRepo(ordRepo), itemRepo(itmRepo), batchRepo(batRepo),
      productRepo(prodRepo), inventoryService(invService),
      txManager(txMgr), auditRepo(audRepo) {}

std::string OrderService::currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

void OrderService::recordAudit(int userId, const std::string& action, int orderId, const std::string& details) {
    if (!auditRepo) return;
    AuditLog entry;
    entry.userId = userId;
    entry.action = action;
    entry.entityType = "order";
    entry.entityId = orderId;
    entry.details = details;
    entry.createdAt = currentTimeIso();
    auditRepo->log(entry);
}

int OrderService::createOrder(int customerId, const std::vector<CartItemRequest>& items,
                              const std::string& deliveryAddress) {
    if (items.empty()) return -1;
    if (deliveryAddress.empty()) return -2;

    for (const auto& item : items) {
        if (item.productId <= 0 || item.quantity <= 0) return -3;
        auto opt = productRepo.findById(item.productId);
        if (!opt.has_value() || opt.value().isArchived) return -4;
    }

    int createdOrderId = -5;
    std::vector<std::pair<int, std::vector<InventoryService::BatchAllocation>>> allAllocations;

    auto execute = [&]() {
        double totalAmount = 0.0;

        for (const auto& item : items) {
            std::vector<InventoryService::BatchAllocation> allocations;
            if (!inventoryService.reserveStockFEFO(item.productId, item.quantity, allocations)) {
                throw std::runtime_error("INSUFFICIENT_STOCK");
            }

            double itemTotal = 0.0;
            for (const auto& a : allocations) {
                auto batchOpt = batchRepo.findById(a.batchId);
                if (batchOpt.has_value()) {
                    itemTotal += batchOpt.value().sellingPrice * a.quantity;
                }
            }
            totalAmount += itemTotal;
            allAllocations.push_back({item.productId, allocations});
        }

        Order order;
        order.setId(0);
        order.customerId = customerId;
        order.status = "pending";
        order.totalAmount = totalAmount;
        order.paymentStatus = "pending";
        order.createdAt = currentTimeIso();
        order.updatedAt = order.createdAt;
        order.deliveryAddress = deliveryAddress;

        createdOrderId = orderRepo.create(order);

        for (size_t idx = 0; idx < items.size(); ++idx) {
            const auto& allocations = allAllocations[idx].second;
            for (const auto& alloc : allocations) {
                OrderItem oi;
                oi.setId(0);
                oi.orderId = createdOrderId;
                oi.productId = items[idx].productId;
                oi.batchId = alloc.batchId;
                oi.quantity = alloc.quantity;
                auto batchOpt = batchRepo.findById(alloc.batchId);
                oi.unitPrice = batchOpt.has_value() ? batchOpt.value().sellingPrice : 0.0;
                oi.totalPrice = oi.unitPrice * oi.quantity;
                itemRepo.create(oi);
            }
        }

        recordAudit(customerId, "ORDER_CREATED", createdOrderId,
                    "Total=" + std::to_string(totalAmount));
    };

    try {
        if (txManager) {
            txManager->runInTransaction(execute);
        } else {
            execute();
        }
    } catch (const std::runtime_error& e) {
        if (!txManager) {
            for (const auto& [pid, allocs] : allAllocations) {
                inventoryService.releaseReservedStock(allocs);
            }
        }
        if (std::string(e.what()) == "INSUFFICIENT_STOCK") return -5;
        return -5;
    }

    return createdOrderId;
}

std::optional<Order> OrderService::getOrder(int orderId) {
    auto opt = orderRepo.findById(orderId);
    if (!opt.has_value()) return std::nullopt;
    Order order = opt.value();
    order.items = itemRepo.findByOrder(orderId);
    return order;
}

std::vector<Order> OrderService::listOrders(int customerId) {
    std::vector<Order> orders = (customerId >= 0)
        ? orderRepo.findByCustomer(customerId)
        : orderRepo.findAll();
    for (auto& o : orders) {
        o.items = itemRepo.findByOrder(o.id());
    }
    return orders;
}

bool OrderService::cancelOrder(int orderId, int actorUserId) {
    bool ok = false;
    auto execute = [&]() {
        auto opt = orderRepo.findById(orderId);
        if (!opt.has_value()) return;
        Order order = opt.value();
        if (order.status == "cancelled" || order.status == "dispatched" ||
            order.status == "delivered" || order.status == "returned") {
            return;
        }

        order.items = itemRepo.findByOrder(orderId);
        if (order.status == "pending") {
            for (const auto& item : order.items) {
                batchRepo.releaseStock(item.batchId, item.quantity);
            }
        } else if (order.status == "paid" || order.status == "processing" || order.status == "packed") {
            for (const auto& item : order.items) {
                batchRepo.restoreSoldStock(item.batchId, item.quantity);
            }
            order.paymentStatus = "refunded";
        }

        order.status = "cancelled";
        order.updatedAt = currentTimeIso();
        ok = orderRepo.update(orderId, order);
        if (ok) {
            recordAudit(actorUserId > 0 ? actorUserId : order.customerId,
                        "ORDER_CANCELLED", orderId, "Status set to cancelled");
        }
    };

    if (txManager) txManager->runInTransaction(execute);
    else execute();
    return ok;
}

bool OrderService::markPaid(int orderId, bool simulateFailure, int actorUserId) {
    bool ok = false;
    auto execute = [&]() {
        auto opt = orderRepo.findById(orderId);
        if (!opt.has_value()) return;
        Order order = opt.value();
        if (order.status != "pending") return;

        order.items = itemRepo.findByOrder(orderId);
        if (simulateFailure) {
            for (const auto& item : order.items) {
                batchRepo.releaseStock(item.batchId, item.quantity);
            }
            order.status = "payment_failed";
            order.paymentStatus = "failed";
            order.updatedAt = currentTimeIso();
            ok = orderRepo.update(orderId, order);
            if (ok) {
                recordAudit(actorUserId > 0 ? actorUserId : order.customerId,
                            "PAYMENT_FAILED", orderId, "Simulated payment declined; stock released");
            }
            return;
        }

        for (const auto& item : order.items) {
            if (!batchRepo.deductStock(item.batchId, item.quantity)) {
                throw std::runtime_error("STOCK_DEDUCT_FAILED");
            }
        }
        order.status = "paid";
        order.paymentStatus = "success";
        order.updatedAt = currentTimeIso();
        ok = orderRepo.update(orderId, order);
        if (ok) {
            recordAudit(actorUserId > 0 ? actorUserId : order.customerId,
                        "ORDER_PAID", orderId, "Stock deducted from FEFO batches");
        }
    };

    if (txManager) txManager->runInTransaction(execute);
    else execute();
    return ok;
}

bool OrderService::markProcessing(int orderId, int actorUserId) {
    auto opt = orderRepo.findById(orderId);
    if (!opt.has_value()) return false;
    Order order = opt.value();
    if (order.status != "paid") return false;
    order.status = "processing";
    order.updatedAt = currentTimeIso();
    bool ok = orderRepo.update(orderId, order);
    if (ok) recordAudit(actorUserId, "ORDER_PROCESSING", orderId, "Order moved to processing");
    return ok;
}

bool OrderService::markDispatched(int orderId, int actorUserId) {
    auto opt = orderRepo.findById(orderId);
    if (!opt.has_value()) return false;
    Order order = opt.value();
    if (order.status != "processing") return false;
    order.status = "dispatched";
    order.updatedAt = currentTimeIso();
    bool ok = orderRepo.update(orderId, order);
    if (ok) recordAudit(actorUserId, "ORDER_DISPATCHED", orderId, "Order dispatched");
    return ok;
}

bool OrderService::markDelivered(int orderId, int actorUserId) {
    auto opt = orderRepo.findById(orderId);
    if (!opt.has_value()) return false;
    Order order = opt.value();
    if (order.status != "dispatched") return false;
    order.status = "delivered";
    order.updatedAt = currentTimeIso();
    bool ok = orderRepo.update(orderId, order);
    if (ok) recordAudit(actorUserId, "ORDER_DELIVERED", orderId, "Order delivered");
    return ok;
}
