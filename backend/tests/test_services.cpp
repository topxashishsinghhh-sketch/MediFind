#include "test_framework.h"
#include "password_hasher.h"
#include "auth_service.h"
#include "inventory_service.h"
#include "expiry_service.h"
#include "order_service.h"
#include "prescription_service.h"
#include "repositories/sqlite_database.h"
#include "repositories/sqlite_repositories.h"

TEST(PasswordHasherRoundtrip) {
    std::string hashed = PasswordHasher::hash("securePassword123");
    ASSERT_TRUE(hashed.rfind("pbkdf2_sha256$", 0) == 0);
    ASSERT_TRUE(PasswordHasher::verify("securePassword123", hashed));
}

TEST(PasswordHasherWrongPassword) {
    std::string hashed = PasswordHasher::hash("correctPassword");
    ASSERT_FALSE(PasswordHasher::verify("wrongPassword", hashed));
}

TEST(PasswordHasherDifferentSalts) {
    std::string h1 = PasswordHasher::hash("samePassword");
    std::string h2 = PasswordHasher::hash("samePassword");
    ASSERT_NE(h1, h2);
    ASSERT_TRUE(PasswordHasher::verify("samePassword", h1));
    ASSERT_TRUE(PasswordHasher::verify("samePassword", h2));
}

TEST(AuthServiceSessionPersistence) {
    SqliteDatabase db(":memory:");
    SqliteUserRepository userRepo(db);
    JWTHandler jwt("test-secret-key-that-is-long-enough", "medifind-test", 3600, 86400);
    AuthService auth(userRepo, jwt);

    auto reg = auth.registerUser("alice@demo.com", "Secret123", "Alice", "12345", UserRole::Customer);
    ASSERT_TRUE(reg.success);
    ASSERT_FALSE(reg.accessToken.empty());
    ASSERT_FALSE(reg.refreshToken.empty());

    // Simulate a fresh AuthService instance (like after server restart)
    AuthService authReloaded(userRepo, jwt);
    auto validated = authReloaded.validateToken(reg.accessToken);
    ASSERT_TRUE(validated.has_value());
    ASSERT_EQ(std::string("alice@demo.com"), validated->email);

    authReloaded.logout(reg.accessToken, reg.refreshToken);
    ASSERT_FALSE(authReloaded.validateToken(reg.accessToken).has_value());
}

TEST(InventoryServiceFEFOAllocation) {
    SqliteDatabase db(":memory:");
    SqliteProductRepository prodRepo(db);
    SqliteBatchRepository batchRepo(db);
    InventoryService inventory(prodRepo, batchRepo);

    Product p;
    p.name = "TestMed";
    p.brand = "TestBrand";
    p.category = ProductCategory::Medicine;
    p.manufacturer = "TestMfg";
    p.createdAt = "2026-01-01T00:00:00Z";
    int productId = prodRepo.create(p);

    Batch b1;
    b1.productId = productId;
    b1.manufacturingDate = "2025-01-01";
    b1.expiryDate = "2028-12-01";
    b1.purchasePrice = 1.0;
    b1.sellingPrice = 2.0;
    b1.physicalQuantity = 100;
    batchRepo.create(b1);

    Batch b2;
    b2.productId = productId;
    b2.manufacturingDate = "2025-01-01";
    b2.expiryDate = "2026-06-01";
    b2.purchasePrice = 1.0;
    b2.sellingPrice = 2.0;
    b2.physicalQuantity = 50;
    batchRepo.create(b2);

    // Expired batch should be ignored in available stock and allocation
    Batch bExpired;
    bExpired.productId = productId;
    bExpired.manufacturingDate = "2023-01-01";
    bExpired.expiryDate = "2024-01-01";
    bExpired.purchasePrice = 1.0;
    bExpired.sellingPrice = 2.0;
    bExpired.physicalQuantity = 500;
    bExpired.isExpired = true;
    batchRepo.create(bExpired);

    ASSERT_EQ(150, inventory.getAvailableStock(productId));

    std::vector<InventoryService::BatchAllocation> allocs;
    ASSERT_TRUE(inventory.reserveStockFEFO(productId, 30, allocs));
    ASSERT_EQ(30, allocs[0].quantity);
    ASSERT_EQ(std::string("2026-06-01"), batchRepo.findById(allocs[0].batchId)->expiryDate);
    ASSERT_EQ(120, inventory.getAvailableStock(productId));

    inventory.releaseReservedStock(allocs);
    ASSERT_EQ(150, inventory.getAvailableStock(productId));
}

TEST(InventoryServiceInsufficientStock) {
    SqliteDatabase db(":memory:");
    SqliteProductRepository prodRepo(db);
    SqliteBatchRepository batchRepo(db);
    InventoryService inventory(prodRepo, batchRepo);

    Product p;
    p.name = "LowStockMed";
    p.brand = "Brand";
    p.category = ProductCategory::Medicine;
    p.manufacturer = "Mfg";
    p.createdAt = "2026-01-01T00:00:00Z";
    int productId = prodRepo.create(p);

    Batch b;
    b.productId = productId;
    b.manufacturingDate = "2025-01-01";
    b.expiryDate = "2027-01-01";
    b.purchasePrice = 1.0;
    b.sellingPrice = 2.0;
    b.physicalQuantity = 5;
    batchRepo.create(b);

    std::vector<InventoryService::BatchAllocation> allocs;
    ASSERT_FALSE(inventory.reserveStockFEFO(productId, 10, allocs));
}

TEST(OrderServiceTransactionalFlowAndRollback) {
    SqliteDatabase db(":memory:");
    SqliteUserRepository userRepo(db);
    SqliteProductRepository prodRepo(db);
    SqliteBatchRepository batchRepo(db);
    SqliteOrderRepository orderRepo(db);
    SqliteOrderItemRepository itemRepo(db);
    SqliteAuditRepository auditRepo(db);
    InventoryService inventory(prodRepo, batchRepo);
    OrderService orderService(orderRepo, itemRepo, batchRepo, prodRepo, inventory, &db, &auditRepo);

    User u;
    u.email = "buyer@demo.com";
    u.passwordHash = "h";
    u.role = UserRole::Customer;
    u.fullName = "Buyer";
    u.createdAt = "2026-01-01T00:00:00Z";
    int cid = userRepo.create(u);

    Product p1;
    p1.name = "Med1"; p1.brand = "B1"; p1.category = ProductCategory::Medicine; p1.manufacturer = "M1";
    p1.createdAt = "2026-01-01T00:00:00Z";
    int pid1 = prodRepo.create(p1);

    Product p2;
    p2.name = "Med2"; p2.brand = "B2"; p2.category = ProductCategory::Medicine; p2.manufacturer = "M2";
    p2.createdAt = "2026-01-01T00:00:00Z";
    int pid2 = prodRepo.create(p2);

    Batch b1; b1.productId = pid1; b1.manufacturingDate = "2025-01-01"; b1.expiryDate = "2027-06-01";
    b1.purchasePrice = 2.0; b1.sellingPrice = 5.0; b1.physicalQuantity = 10;
    batchRepo.create(b1);

    Batch b2; b2.productId = pid2; b2.manufacturingDate = "2025-01-01"; b2.expiryDate = "2027-06-01";
    b2.purchasePrice = 2.0; b2.sellingPrice = 8.0; b2.physicalQuantity = 2;
    batchRepo.create(b2);

    // Multi-item order where item 2 lacks stock -> transaction must roll back item 1 reservation too
    int failId = orderService.createOrder(cid, {{pid1, 4}, {pid2, 5}}, "123 Main St");
    ASSERT_EQ(-5, failId);
    ASSERT_EQ(10, inventory.getAvailableStock(pid1));

    // Valid order -> pay -> cancel (restores physical stock and marks refunded)
    int oid = orderService.createOrder(cid, {{pid1, 4}}, "123 Main St");
    ASSERT_TRUE(oid > 0);
    ASSERT_EQ(6, inventory.getAvailableStock(pid1));

    ASSERT_TRUE(orderService.markPaid(oid, false, cid));
    ASSERT_EQ(6, inventory.getAvailableStock(pid1));
    ASSERT_EQ(std::string("paid"), orderService.getOrder(oid)->status);

    ASSERT_TRUE(orderService.cancelOrder(oid, cid));
    ASSERT_EQ(10, inventory.getAvailableStock(pid1));
    ASSERT_EQ(std::string("refunded"), orderService.getOrder(oid)->paymentStatus);
}

TEST(ExpiryServiceMinHeapAlerts) {
    SqliteDatabase db(":memory:");
    SqliteProductRepository prodRepo(db);
    SqliteBatchRepository batchRepo(db);
    ExpiryService expiryService(prodRepo, batchRepo);

    Product p;
    p.name = "AllergyTab"; p.brand = "B"; p.category = ProductCategory::Medicine; p.manufacturer = "M";
    p.createdAt = "2026-01-01T00:00:00Z";
    int pid = prodRepo.create(p);

    Batch bLow;
    bLow.productId = pid; bLow.manufacturingDate = "2025-01-01"; bLow.expiryDate = "2029-01-01";
    bLow.purchasePrice = 1.0; bLow.sellingPrice = 2.0; bLow.physicalQuantity = 4;
    batchRepo.create(bLow);

    Batch bExp;
    bExp.productId = pid; bExp.manufacturingDate = "2023-01-01"; bExp.expiryDate = "2024-01-01";
    bExp.purchasePrice = 1.0; bExp.sellingPrice = 2.0; bExp.physicalQuantity = 20; bExp.isExpired = true;
    batchRepo.create(bExp);

    auto lowAlerts = expiryService.getLowStockAlerts(10);
    ASSERT_EQ(1u, lowAlerts.size());

    auto expAlerts = expiryService.getExpiryAlerts(30);
    ASSERT_EQ(1u, expAlerts.size());
}


TEST(PrescriptionConsentAndSupplyCalculation) {
    SqliteDatabase db(":memory:");
    SqliteUserRepository userRepo(db);
    SqliteProductRepository prodRepo(db);
    SqliteBatchRepository batchRepo(db);
    SqlitePrescriptionRepository rxRepo(db);
    SqliteAuditRepository auditRepo(db);
    InventoryService inventory(prodRepo, batchRepo);
    PrescriptionService rxService(rxRepo, prodRepo, inventory, &auditRepo);

    User cust;
    cust.email = "patient@demo.com"; cust.passwordHash = "h"; cust.role = UserRole::Customer;
    cust.fullName = "Patient"; cust.createdAt = "2026-01-01T00:00:00Z";
    int cid = userRepo.create(cust);

    User emp;
    emp.email = "pharm@demo.com"; emp.passwordHash = "h"; emp.role = UserRole::Employee;
    emp.fullName = "Pharmacist"; emp.createdAt = "2026-01-01T00:00:00Z";
    int eid = userRepo.create(emp);

    Product p1;
    p1.name = "Amoxicillin 250mg"; p1.brand = "PharmaCo"; p1.category = ProductCategory::Medicine;
    p1.manufacturer = "Labs"; p1.prescriptionRequired = true; p1.createdAt = "2026-01-01T00:00:00Z";
    int pid1 = prodRepo.create(p1);

    Product p2;
    p2.name = "OtherMed 10mg"; p2.brand = "Other"; p2.category = ProductCategory::Medicine;
    p2.manufacturer = "Labs"; p2.prescriptionRequired = true; p2.createdAt = "2026-01-01T00:00:00Z";
    int pid2 = prodRepo.create(p2);

    Batch b1;
    b1.productId = pid1; b1.manufacturingDate = "2025-01-01"; b1.expiryDate = "2027-12-01";
    b1.purchasePrice = 5.0; b1.sellingPrice = 10.0; b1.physicalQuantity = 50;
    batchRepo.create(b1);

    PrescriptionItem item;
    item.productId = pid1;
    item.dosePerIntake = 1;
    item.intakesPerDay = 3;
    item.maxDays = 7;

    // 1. Submitting without explicit consent must fail
    std::string err;
    ASSERT_EQ(-1, rxService.submitPrescription(cid, "Dr. Smith", "Notes", "rx.pdf", false, {item}, err));

    // 2. Submitting with consent succeeds (pending)
    int rxId = rxService.submitPrescription(cid, "Dr. Smith", "Notes", "rx.pdf", true, {item}, err);
    ASSERT_TRUE(rxId > 0);

    // 3. Cannot calculate before pharmacist approval
    ASSERT_FALSE(rxService.calculateSupply(rxId, cid, pid1, 2).success);

    // 4. Approve prescription
    ASSERT_TRUE(rxService.reviewPrescription(rxId, true, eid, "Verified"));

    // 5. Calculate 1-day (3), 2-day (6), and 7-day (21) supply
    auto r1 = rxService.calculateSupply(rxId, cid, pid1, 1);
    ASSERT_TRUE(r1.success);
    ASSERT_EQ(3, r1.unitsNeeded);
    ASSERT_TRUE(r1.canFulfill);

    auto r7 = rxService.calculateSupply(rxId, cid, pid1, 7);
    ASSERT_TRUE(r7.success);
    ASSERT_EQ(21, r7.unitsNeeded);

    // 6. Reject exceeding maxDays (8 > 7) and reject unprescribed product (pid2)
    ASSERT_FALSE(rxService.calculateSupply(rxId, cid, pid1, 8).success);
    ASSERT_FALSE(rxService.calculateSupply(rxId, cid, pid2, 1).success);
}
