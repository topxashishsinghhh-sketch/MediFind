#pragma once
#include "product.h"
#include "repositories/csv_repository.h"
#include "repositories/repository_interfaces.h"
#include <string>
#include <vector>
#include <mutex>

class OrderRepository : public CsvRepository<Order>, public IOrderRepository {
public:
    explicit OrderRepository(const std::string& filePath) : CsvRepository<Order>(filePath) {}

    std::optional<Order> findById(int id) override {
        return CsvRepository<Order>::findById(id);
    }

    std::vector<Order> findAll() override {
        return CsvRepository<Order>::findAll();
    }

    int create(Order item) override {
        return CsvRepository<Order>::create(std::move(item));
    }

    bool update(int id, const Order& item) override {
        return CsvRepository<Order>::update(id, item);
    }

    std::vector<Order> findByCustomer(int customerId) override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Order> result;
        for (auto& [id, order] : cache) {
            if (order.customerId == customerId) {
                result.push_back(order);
            }
        }
        return result;
    }

    std::vector<Order> findByStatus(const std::string& status) override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<Order> result;
        for (auto& [id, order] : cache) {
            if (order.status == status) {
                result.push_back(order);
            }
        }
        return result;
    }
};

class OrderItemRepository : public CsvRepository<OrderItem>, public IOrderItemRepository {
public:
    explicit OrderItemRepository(const std::string& filePath) : CsvRepository<OrderItem>(filePath) {}

    int create(OrderItem item) override {
        return CsvRepository<OrderItem>::create(std::move(item));
    }

    std::vector<OrderItem> findByOrder(int orderId) override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<OrderItem> result;
        for (auto& [id, item] : cache) {
            if (item.orderId == orderId) {
                result.push_back(item);
            }
        }
        return result;
    }
};
