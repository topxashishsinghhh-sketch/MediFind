#pragma once
#include "product.h"
#include "repositories/repository_interfaces.h"
#include "inventory_service.h"
#include <optional>
#include <string>
#include <vector>

struct CartItemRequest {
    int productId;
    int quantity;
};

class OrderService {
private:
    IOrderRepository& orderRepo;
    IOrderItemRepository& itemRepo;
    IBatchRepository& batchRepo;
    IProductRepository& productRepo;
    InventoryService& inventoryService;
    ITransactionManager* txManager;
    IAuditRepository* auditRepo;

    static std::string currentTimeIso();
    void recordAudit(int userId, const std::string& action, int orderId, const std::string& details);

public:
    OrderService(IOrderRepository& ordRepo, IOrderItemRepository& itmRepo,
                 IBatchRepository& batRepo, IProductRepository& prodRepo,
                 InventoryService& invService,
                 ITransactionManager* txMgr = nullptr,
                 IAuditRepository* audRepo = nullptr);

    int createOrder(int customerId, const std::vector<CartItemRequest>& items,
                    const std::string& deliveryAddress);
    std::optional<Order> getOrder(int orderId);
    std::vector<Order> listOrders(int customerId = -1);
    bool cancelOrder(int orderId, int actorUserId = 0);
    bool markPaid(int orderId, bool simulateFailure = false, int actorUserId = 0);
    bool markProcessing(int orderId, int actorUserId = 0);
    bool markDispatched(int orderId, int actorUserId = 0);
    bool markDelivered(int orderId, int actorUserId = 0);
};
