#include "test_framework.h"
#include "repositories/sqlite_repository.h"
#include "user.h"
#include "product.h"
#include "shared.h"
#include <filesystem>

using namespace std;

TEST(SqliteUserRepository, CreateAndFind) {
    // Use temporary database file
    string dbPath = "test_users.db";
    filesystem::remove(dbPath);
    
    UserRepository repo(dbPath);
    
    User user;
    user.setId(0);
    user.email = "test@example.com";
    user.passwordHash = "hashed_password";
    user.role = UserRole::Customer;
    user.fullName = "Test User";
    user.phone = "+1234567890";
    user.createdAt = "2024-01-01T00:00:00Z";
    
    int id = repo.create(user);
    ASSERT_TRUE(id > 0);
    
    auto found = repo.findById(id);
    ASSERT_TRUE(found.has_value());
    ASSERT_EQ(found->email, "test@example.com");
    ASSERT_EQ(found->fullName, "Test User");
    ASSERT_EQ(found->role, UserRole::Customer);
    
    // Test findByEmail
    auto byEmail = repo.findByEmail("test@example.com");
    ASSERT_TRUE(byEmail.has_value());
    ASSERT_EQ(byEmail->id(), id);
    
    // Test emailExists
    ASSERT_TRUE(repo.emailExists("test@example.com"));
    ASSERT_FALSE(repo.emailExists("nonexistent@example.com"));
    
    // Test update
    found->fullName = "Updated Name";
    ASSERT_TRUE(repo.update(id, *found));
    
    auto updated = repo.findById(id);
    ASSERT_EQ(updated->fullName, "Updated Name");
    
    // Test findAll
    auto all = repo.findAll();
    ASSERT_EQ(all.size(), 1);
    
    // Test remove
    ASSERT_TRUE(repo.remove(id));
    ASSERT_FALSE(repo.findById(id).has_value());
    ASSERT_EQ(repo.findAll().size(), 0);
    
    filesystem::remove(dbPath);
}

TEST(SqliteProductRepository, CreateAndSearch) {
    string dbPath = "test_products.db";
    filesystem::remove(dbPath);
    
    ProductRepository repo(dbPath);
    
    Product p1;
    p1.setId(0);
    p1.name = "Paracetamol";
    p1.brand = "MediCare";
    p1.category = ProductCategory::Medicine;
    p1.manufacturer = "MediCare Pharma";
    p1.strength = "500mg";
    p1.dosageForm = "Tablet";
    p1.prescriptionRequired = false;
    p1.description = "Pain relief";
    p1.imageUrl = "http://example.com/img.jpg";
    p1.isArchived = false;
    p1.createdAt = "2024-01-01T00:00:00Z";
    
    Product p2;
    p2.setId(0);
    p2.name = "Vitamin C";
    p2.brand = "HealthPlus";
    p2.category = ProductCategory::Healthcare;
    p2.manufacturer = "HealthPlus Nutrition";
    p2.prescriptionRequired = false;
    p2.description = "Immune support";
    p2.imageUrl = "http://example.com/vitc.jpg";
    p2.isArchived = false;
    p2.createdAt = "2024-01-01T00:00:00Z";
    
    int id1 = repo.create(p1);
    int id2 = repo.create(p2);
    
    ASSERT_TRUE(id1 > 0);
    ASSERT_TRUE(id2 > 0);
    
    // Test findByCategory
    auto meds = repo.findByCategory(ProductCategory::Medicine);
    ASSERT_EQ(meds.size(), 1);
    ASSERT_EQ(meds[0].name, "Paracetamol");
    
    auto healthcare = repo.findByCategory(ProductCategory::Healthcare);
    ASSERT_EQ(healthcare.size(), 1);
    ASSERT_EQ(healthcare[0].name, "Vitamin C");
    
    // Test search
    auto results = repo.search("Paracetamol");
    ASSERT_EQ(results.size(), 1);
    
    results = repo.search("vitamin");
    ASSERT_EQ(results.size(), 1);
    
    results = repo.search("nonexistent");
    ASSERT_EQ(results.size(), 0);
    
    // Test existsByNameAndBrand
    ASSERT_TRUE(repo.existsByNameAndBrand("Paracetamol", "MediCare"));
    ASSERT_FALSE(repo.existsByNameAndBrand("Paracetamol", "OtherBrand"));
    
    // Test update
    auto found = repo.findById(id1);
    ASSERT_TRUE(found.has_value());
    found->description = "Updated description";
    ASSERT_TRUE(repo.update(id1, *found));
    
    auto updated = repo.findById(id1);
    ASSERT_EQ(updated->description, "Updated description");
    
    filesystem::remove(dbPath);
}

TEST(SqliteBatchRepository, StockOperations) {
    string dbPath = "test_batches.db";
    filesystem::remove(dbPath);
    
    BatchRepository repo(dbPath);
    
    // Create a product first (need product_id for FK)
    // For this test, we'll just use product_id = 1
    Batch batch;
    batch.setId(0);
    batch.productId = 1;
    batch.manufacturingDate = "2024-01-01";
    batch.expiryDate = "2026-01-01";
    batch.purchasePrice = 10.0;
    batch.sellingPrice = 20.0;
    batch.physicalQuantity = 100;
    batch.reservedQuantity = 0;
    batch.blockedQuantity = 0;
    batch.supplierId = 1;
    batch.isExpired = false;
    batch.isBlocked = false;
    
    int batchId = repo.create(batch);
    ASSERT_TRUE(batchId > 0);
    
    // Test reserveStock
    ASSERT_TRUE(repo.reserveStock(batchId, 10));
    auto reserved = repo.findById(batchId);
    ASSERT_EQ(reserved->reservedQuantity, 10);
    ASSERT_EQ(reserved->availableStock(), 90);
    
    // Test reserveStock with insufficient stock
    ASSERT_FALSE(repo.reserveStock(batchId, 100)); // Only 90 available
    
    // Test releaseStock
    ASSERT_TRUE(repo.releaseStock(batchId, 5));
    auto released = repo.findById(batchId);
    ASSERT_EQ(released->reservedQuantity, 5);
    ASSERT_EQ(released->availableStock(), 95);
    
    // Test deductStock
    ASSERT_TRUE(repo.deductStock(batchId, 10));
    auto deducted = repo.findById(batchId);
    ASSERT_EQ(deducted->physicalQuantity, 90);
    ASSERT_EQ(deducted->reservedQuantity, 0); // 10 reserved - 10 deducted = 0
    ASSERT_EQ(deducted->availableStock(), 90);
    
    // Test findByProduct
    auto batches = repo.findByProduct(1);
    ASSERT_EQ(batches.size(), 1);
    
    // Test findExpired (should be empty for future expiry)
    auto expired = repo.findExpired();
    ASSERT_EQ(expired.size(), 0);
    
    // Test findLowStock
    auto lowStock = repo.findLowStock(50);
    ASSERT_EQ(lowStock.size(), 0); // 90 > 50
    
    // Create low stock batch
    Batch lowBatch;
    lowBatch.setId(0);
    lowBatch.productId = 1;
    lowBatch.manufacturingDate = "2024-01-01";
    lowBatch.expiryDate = "2026-01-01";
    lowBatch.purchasePrice = 5.0;
    lowBatch.sellingPrice = 10.0;
    lowBatch.physicalQuantity = 10;
    lowBatch.reservedQuantity = 0;
    lowBatch.blockedQuantity = 0;
    lowBatch.supplierId = 1;
    lowBatch.isExpired = false;
    lowBatch.isBlocked = false;
    
    int lowBatchId = repo.create(lowBatch);
    lowStock = repo.findLowStock(50);
    ASSERT_EQ(lowStock.size(), 1);
    ASSERT_EQ(lowStock[0].id(), lowBatchId);
    
    filesystem::remove(dbPath);
}

TEST(SqliteOrderRepository, OrderLifecycle) {
    string dbPath = "test_orders.db";
    filesystem::remove(dbPath);
    
    OrderRepository repo(dbPath);
    
    Order order;
    order.setId(0);
    order.customerId = 1;
    order.status = "pending";
    order.totalAmount = 100.0;
    order.paymentStatus = "pending";
    order.createdAt = "2024-01-01T00:00:00Z";
    order.updatedAt = "2024-01-01T00:00:00Z";
    order.deliveryAddress = "123 Main St";
    
    int orderId = repo.create(order);
    ASSERT_TRUE(orderId > 0);
    
    // Test findByCustomer
    auto customerOrders = repo.findByCustomer(1);
    ASSERT_EQ(customerOrders.size(), 1);
    ASSERT_EQ(customerOrders[0].id(), orderId);
    
    // Test findByStatus
    auto pendingOrders = repo.findByStatus("pending");
    ASSERT_EQ(pendingOrders.size(), 1);
    
    auto paidOrders = repo.findByStatus("paid");
    ASSERT_EQ(paidOrders.size(), 0);
    
    // Update status
    auto found = repo.findById(orderId);
    ASSERT_TRUE(found.has_value());
    found->status = "paid";
    found->paymentStatus = "success";
    found->updatedAt = "2024-01-01T01:00:00Z";
    ASSERT_TRUE(repo.update(orderId, *found));
    
    // Verify status change
    paidOrders = repo.findByStatus("paid");
    ASSERT_EQ(paidOrders.size(), 1);
    ASSERT_EQ(paidOrders[0].id(), orderId);
    
    pendingOrders = repo.findByStatus("pending");
    ASSERT_EQ(pendingOrders.size(), 0);
    
    filesystem::remove(dbPath);
}

TEST(SqlitePrescriptionRepository, PrescriptionWorkflow) {
    string dbPath = "test_prescriptions.db";
    filesystem::remove(dbPath);
    
    PrescriptionRepository repo(dbPath);
    
    Prescription p;
    p.id = 0;
    p.customerId = 1;
    p.orderId = 100;
    p.filePath = "/uploads/prescription_123.pdf";
    p.status = "pending";
    p.reviewerId = "";
    p.decisionReason = "";
    p.createdAt = "2024-01-01T00:00:00Z";
    p.reviewedAt = "";
    
    int id = repo.create(p);
    ASSERT_TRUE(id > 0);
    
    // Test findByCustomer
    auto customerPrescriptions = repo.findByCustomer(1);
    ASSERT_EQ(customerPrescriptions.size(), 1);
    ASSERT_EQ(customerPrescriptions[0].status, "pending");
    
    // Test findByStatus
    auto pending = repo.findByStatus("pending");
    ASSERT_EQ(pending.size(), 1);
    
    // Update status to approved
    auto found = repo.findById(id);
    ASSERT_TRUE(found.has_value());
    found->status = "approved";
    found->reviewerId = "emp_123";
    found->decisionReason = "Valid prescription";
    found->reviewedAt = "2024-01-01T01:00:00Z";
    ASSERT_TRUE(repo.update(id, *found));
    
    // Verify status change
    auto approved = repo.findByStatus("approved");
    ASSERT_EQ(approved.size(), 1);
    
    pending = repo.findByStatus("pending");
    ASSERT_EQ(pending.size(), 0);
    
    filesystem::remove(dbPath);
}

TEST(SqliteAddressRepository, AddressManagement) {
    string dbPath = "test_addresses.db";
    filesystem::remove(dbPath);
    
    AddressRepository repo(dbPath);
    
    Address a1;
    a1.id = 0;
    a1.customerId = 1;
    a1.label = "home";
    a1.street = "123 Main St";
    a1.city = "New York";
    a1.state = "NY";
    a1.postalCode = "10001";
    a1.phone = "+1234567890";
    a1.isDefault = true;
    
    Address a2;
    a2.id = 0;
    a2.customerId = 1;
    a2.label = "office";
    a2.street = "456 Work Ave";
    a2.city = "New York";
    a2.state = "NY";
    a2.postalCode = "10002";
    a2.phone = "+1234567891";
    a2.isDefault = false;
    
    int id1 = repo.create(a1);
    int id2 = repo.create(a2);
    
    ASSERT_TRUE(id1 > 0);
    ASSERT_TRUE(id2 > 0);
    
    // Test findByCustomer
    auto addresses = repo.findByCustomer(1);
    ASSERT_EQ(addresses.size(), 2);
    
    // Test findDefault
    auto defaultAddr = repo.findDefault(1);
    ASSERT_TRUE(defaultAddr.has_value());
    ASSERT_EQ(defaultAddr->label, "home");
    ASSERT_TRUE(defaultAddr->isDefault);
    
    // Test update default
    auto found = repo.findById(id2);
    ASSERT_TRUE(found.has_value());
    found->isDefault = true;
    ASSERT_TRUE(repo.update(id2, *found));
    
    // Update old default to non-default
    found = repo.findById(id1);
    ASSERT_TRUE(found.has_value());
    found->isDefault = false;
    ASSERT_TRUE(repo.update(id1, *found));
    
    defaultAddr = repo.findDefault(1);
    ASSERT_TRUE(defaultAddr.has_value());
    ASSERT_EQ(defaultAddr->label, "office");
    
    filesystem::remove(dbPath);
}

TEST(SqliteNotificationRepository, NotificationFlow) {
    string dbPath = "test_notifications.db";
    filesystem::remove(dbPath);
    
    NotificationRepository repo(dbPath);
    
    Notification n1;
    n1.id = 0;
    n1.userId = 1;
    n1.title = "Order Confirmed";
    n1.message = "Your order #123 has been confirmed";
    n1.type = "success";
    n1.isRead = false;
    n1.createdAt = "2024-01-01T00:00:00Z";
    
    Notification n2;
    n2.id = 0;
    n2.userId = 1;
    n2.title = "Low Stock Alert";
    n2.message = "Paracetamol is running low";
    n2.type = "warning";
    n2.isRead = false;
    n2.createdAt = "2024-01-01T01:00:00Z";
    
    int id1 = repo.create(n1);
    int id2 = repo.create(n2);
    
    ASSERT_TRUE(id1 > 0);
    ASSERT_TRUE(id2 > 0);
    
    // Test findByUser (all)
    auto all = repo.findByUser(1, false);
    ASSERT_EQ(all.size(), 2);
    
    // Test findByUser (unread only)
    auto unread = repo.findByUser(1, true);
    ASSERT_EQ(unread.size(), 2);
    
    // Test markAsRead
    ASSERT_TRUE(repo.markAsRead(id1));
    
    unread = repo.findByUser(1, true);
    ASSERT_EQ(unread.size(), 1);
    ASSERT_EQ(unread[0].id, id2);
    
    // Mark second as read
    ASSERT_TRUE(repo.markAsRead(id2));
    unread = repo.findByUser(1, true);
    ASSERT_EQ(unread.size(), 0);
    
    filesystem::remove(dbPath);
}

TEST(SqliteAuditLogRepository, AuditTrail) {
    string dbPath = "test_audit.db";
    filesystem::remove(dbPath);
    
    AuditLogRepository repo(dbPath);
    
    AuditLog a1;
    a1.id = 0;
    a1.userId = 1;
    a1.action = "login";
    a1.entityType = "user";
    a1.entityId = 1;
    a1.details = "User logged in from IP 192.168.1.1";
    a1.createdAt = "2024-01-01T00:00:00Z";
    
    AuditLog a2;
    a2.id = 0;
    a2.userId = 1;
    a2.action = "create_order";
    a2.entityType = "order";
    a2.entityId = 100;
    a2.details = "Order #100 created with total $50.00";
    a2.createdAt = "2024-01-01T01:00:00Z";
    
    int id1 = repo.create(a1);
    int id2 = repo.create(a2);
    
    ASSERT_TRUE(id1 > 0);
    ASSERT_TRUE(id2 > 0);
    
    // Test findByUser
    auto userLogs = repo.findByUser(1);
    ASSERT_EQ(userLogs.size(), 2);
    
    // Test findByEntity
    auto orderLogs = repo.findByEntity("order", 100);
    ASSERT_EQ(orderLogs.size(), 1);
    ASSERT_EQ(orderLogs[0].action, "create_order");
    
    // Test findByDateRange
    auto rangeLogs = repo.findByDateRange("2024-01-01T00:00:00Z", "2024-01-01T02:00:00Z");
    ASSERT_EQ(rangeLogs.size(), 2);
    
    filesystem::remove(dbPath);
}

TEST(ResultMonad, BasicOperations) {
    // Test Ok
    auto ok = Result<int>::Ok(42);
    ASSERT_TRUE(ok.isOk());
    ASSERT_FALSE(ok.isErr());
    ASSERT_EQ(ok.unwrap(), 42);
    ASSERT_EQ(ok.unwrapOr(0), 42);
    
    // Test Err
    auto err = Result<int>::Err(AppError::validation("Invalid input"));
    ASSERT_TRUE(err.isErr());
    ASSERT_FALSE(err.isOk());
    ASSERT_EQ(err.error().code, ErrorCode::ValidationFailed);
    ASSERT_EQ(err.unwrapOr(99), 99);
    
    // Test map
    auto mapped = ok.map([](int x) { return x * 2; });
    ASSERT_TRUE(mapped.isOk());
    ASSERT_EQ(mapped.unwrap(), 84);
    
    auto mappedErr = err.map([](int x) { return x * 2; });
    ASSERT_TRUE(mappedErr.isErr());
    
    // Test andThen
    auto chained = ok.andThen([](int x) -> Result<string> {
        return Result<string>::Ok(to_string(x + 1));
    });
    ASSERT_TRUE(chained.isOk());
    ASSERT_EQ(chained.unwrap(), "43");
    
    // Test match
    int matchResult = ok.match(
        [](int x) { return x * 10; },
        [](const AppError&) { return -1; }
    );
    ASSERT_EQ(matchResult, 420);
    
    matchResult = err.match(
        [](int x) { return x * 10; },
        [](const AppError&) { return -1; }
    );
    ASSERT_EQ(matchResult, -1);
    
    // Test orElse
    auto fallback = Result<int>::Ok(100);
    auto withFallback = err.orElse(fallback);
    ASSERT_TRUE(withFallback.isOk());
    ASSERT_EQ(withFallback.unwrap(), 100);
}

TEST(ResultVoid, BasicOperations) {
    // Test Ok
    auto ok = Result<void>::Ok();
    ASSERT_TRUE(ok.isOk());
    ASSERT_FALSE(ok.isErr());
    ok.unwrap(); // Should not throw
    
    // Test Err
    auto err = Result<void>::Err(AppError::internal("Server error"));
    ASSERT_TRUE(err.isErr());
    ASSERT_FALSE(err.isOk());
    ASSERT_EQ(err.error().code, ErrorCode::InternalError);
    
    // Test andThen
    auto chained = ok.andThen([]() -> Result<int> {
        return Result<int>::Ok(123);
    });
    ASSERT_TRUE(chained.isOk());
    ASSERT_EQ(chained.unwrap(), 123);
    
    auto chainedErr = err.andThen([]() -> Result<int> {
        return Result<int>::Ok(123);
    });
    ASSERT_TRUE(chainedErr.isErr());
}

TEST(AppError, HttpStatusMapping) {
    ASSERT_EQ(AppError::validation("test").httpStatus(), 400);
    ASSERT_EQ(AppError::unauthorized().httpStatus(), 401);
    ASSERT_EQ(AppError::forbidden().httpStatus(), 403);
    ASSERT_EQ(AppError::notFound("test").httpStatus(), 404);
    ASSERT_EQ(AppError::conflict("test").httpStatus(), 409);
    ASSERT_EQ(AppError::internal().httpStatus(), 500);
    ASSERT_EQ(AppError::rateLimited(60).httpStatus(), 429);
    
    // Test JSON serialization
    auto err = AppError::validation("Invalid email", "email");
    err.traceId = "abc123";
    auto json = err.toJson();
    ASSERT_EQ(json["error"], "Invalid email");
    ASSERT_EQ(json["field"], "email");
    ASSERT_EQ(json["traceId"], "abc123");
    ASSERT_EQ(json["code"], static_cast<int>(ErrorCode::ValidationFailed));
}

int main() {
    return run_tests();
}
