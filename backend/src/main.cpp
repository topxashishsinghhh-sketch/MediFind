#include "app_types.h"
#include "nlohmann/json.hpp"
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "repositories/sqlite_database.h"
#include "repositories/sqlite_repositories.h"
#include "auth_service.h"
#include "user_service.h"
#include "product_service.h"
#include "medicine_service.h"
#include "batch_service.h"
#include "inventory_service.h"
#include "expiry_service.h"
#include "order_service.h"
#include "prescription_service.h"

using json = nlohmann::json;
namespace fs = std::filesystem;

void setupAuthRoutes(MediFindApp& app, AuthService& authService, UserService& userService,
                     IAddressRepository& addressRepo, IAuditRepository& auditRepo);
void setupProductRoutes(MediFindApp& app, ProductService& productService,
                        MedicineService& medicineService, BatchService& batchService,
                        InventoryService& inventoryService, ExpiryService& expiryService,
                        IAuditRepository& auditRepo);
void setupOrderRoutes(MediFindApp& app, OrderService& orderService,
                      ProductService& productService, InventoryService& inventoryService,
                      ExpiryService& expiryService);
void setupPrescriptionRoutes(MediFindApp& app, PrescriptionService& rxService);

static void seedSampleData(ProductService& productService, BatchService& batchService) {
    // Medicines
    int p1 = productService.createProduct(
        "Paracetamol 500mg", "MediCare", ProductCategory::Medicine,
        "MediCare Pharmaceuticals", "500mg", "Tablet (Pack of 15)", false,
        "Fast-acting analgesic and antipyretic for headache, fever, and mild body pain.", "");
    int p2 = productService.createProduct(
        "Amoxicillin 250mg", "PharmaCo", ProductCategory::Medicine,
        "PharmaCo Labs", "250mg", "Capsule (Strip of 10)", true,
        "Broad-spectrum penicillin antibiotic for bacterial infections. Dispensed with valid prescription.", "");
    int p3 = productService.createProduct(
        "Omeprazole 20mg", "GutHealth", ProductCategory::Medicine,
        "GutHealth Pharma", "20mg", "Delayed-Release Capsule", false,
        "Proton pump inhibitor for gastroesophageal reflux and acid indigestion.", "");
    int p4 = productService.createProduct(
        "Ibuprofen 400mg", "PainAway", ProductCategory::Medicine,
        "PainAway Inc", "400mg", "Film-Coated Tablet", false,
        "NSAID indicated for inflammatory pain, dental ache, and muscle sprains.", "");
    int p5 = productService.createProduct(
        "Cetirizine 10mg", "AllerFree", ProductCategory::Medicine,
        "AllerFree Labs", "10mg", "Tablet (Pack of 10)", false,
        "Second-generation non-drowsy antihistamine for seasonal allergic rhinitis.", "");

    // Healthcare products
    int p6 = productService.createProduct(
        "Vitamin C 1000mg + Zinc", "HealthPlus", ProductCategory::Healthcare,
        "HealthPlus Nutrition", "1000mg", "Effervescent Tablet", false,
        "Daily immune support antioxidant formula with bioavailable zinc.", "");
    int p7 = productService.createProduct(
        "Digital Blood Pressure Monitor", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "Arm Cuff", "Medical Device", false,
        "Clinically validated upper-arm oscillometric monitor with irregular heartbeat detection.", "");
    int p8 = productService.createProduct(
        "Daily Multivitamin Complex", "DailyWell", ProductCategory::Healthcare,
        "DailyWell Health", "24 Nutrients", "Softgel", false,
        "Balanced micronutrient blend supporting energy metabolism and bone density.", "");
    int p9 = productService.createProduct(
        "Comprehensive First Aid Kit", "SafeCare", ProductCategory::Healthcare,
        "SafeCare Supplies", "85-Piece", "Travel Case", false,
        "Sterile dressings, antiseptic swabs, compression bandages, and trauma shears.", "");
    int p10 = productService.createProduct(
        "Infrared Forehead Thermometer", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "Non-Contact", "Medical Device", false,
        "1-second clinical infrared temperature readout with fever alert backlight.", "");

    // FEFO batches (earliest expiry allocated first)
    batchService.createBatch(p1, "2025-01-01", "2027-06-01", 2.00, 4.99, 150, 101);
    batchService.createBatch(p1, "2025-03-01", "2028-02-01", 2.10, 5.29, 200, 102);

    batchService.createBatch(p2, "2025-02-01", "2027-03-15", 10.00, 18.99, 80, 103);
    batchService.createBatch(p2, "2025-04-01", "2028-01-01", 10.50, 18.99, 120, 104);

    batchService.createBatch(p3, "2025-01-15", "2027-09-01", 5.00, 14.50, 100, 105);
    batchService.createBatch(p3, "2025-05-01", "2028-06-01", 5.20, 14.50, 90, 106);

    // Ibuprofen: low-stock batch (5 units) + fresh batch
    batchService.createBatch(p4, "2025-02-15", "2027-08-01", 3.00, 7.99, 5, 107);
    batchService.createBatch(p4, "2025-06-01", "2028-03-01", 3.10, 7.99, 200, 108);

    // Cetirizine: near-expiry batch (within 90 days of Dec 2026) + fresh batch
    batchService.createBatch(p5, "2025-01-01", "2027-01-20", 2.50, 6.25, 60, 109);
    batchService.createBatch(p5, "2025-07-01", "2028-09-01", 2.60, 6.25, 100, 110);

    // Healthcare batches
    batchService.createBatch(p6, "2025-03-01", "2028-03-01", 6.00, 12.50, 200, 111);
    batchService.createBatch(p7, "2025-04-01", "2029-04-01", 30.00, 45.00, 50, 112);
    batchService.createBatch(p8, "2025-05-01", "2028-05-01", 8.00, 15.99, 150, 113);
    batchService.createBatch(p9, "2025-06-01", "2029-06-01", 15.00, 25.00, 80, 114);
    batchService.createBatch(p10, "2025-07-01", "2028-07-01", 18.00, 29.00, 120, 115);

    std::cout << "[seed] Sample products and FEFO batches seeded into SQLite\n";
}

int main() {
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    fs::create_directories("data");
    const std::string dbPath = "data/medifind.db";
    SqliteDatabase db(dbPath);
    std::cout << "[db] SQLite database ready at " << dbPath << "\n";

    // SQLite Repositories
    SqliteUserRepository userRepo(db);
    SqliteSessionRepository sessionRepo(db);
    SqliteProductRepository productRepo(db);
    SqliteBatchRepository batchRepo(db);
    SqliteOrderRepository orderRepo(db);
    SqliteOrderItemRepository itemRepo(db);
    SqliteAddressRepository addressRepo(db);
    SqliteAuditRepository auditRepo(db);
    SqlitePrescriptionRepository rxRepo(db);

    // Services
    AuthService authService(userRepo, &sessionRepo);
    UserService userService(userRepo);
    ProductService productService(productRepo);
    MedicineService medicineService(productRepo);
    BatchService batchService(batchRepo);
    InventoryService inventoryService(productRepo, batchRepo);
    ExpiryService expiryService(productRepo, batchRepo);
    OrderService orderService(orderRepo, itemRepo, batchRepo, productRepo,
                              inventoryService, &db, &auditRepo);
    PrescriptionService rxService(rxRepo, productRepo, inventoryService, &auditRepo);

    // Seed default demo accounts
    if (!userRepo.emailExists("admin@medifind.demo")) {
        authService.registerUser("admin@medifind.demo", "Admin123!", "System Administrator",
                                 "+1 (555) 010-0000", UserRole::Admin);
    }
    if (!userRepo.emailExists("employee@medifind.demo")) {
        authService.registerUser("employee@medifind.demo", "Emp123!", "Lead Pharmacist",
                                 "+1 (555) 010-0001", UserRole::Employee);
    }
    if (!userRepo.emailExists("customer@medifind.demo")) {
        auto custRes = authService.registerUser("customer@medifind.demo", "Cust123!", "Aarav Sharma",
                                                "+1 (555) 010-0002", UserRole::Customer);
        if (custRes.success) {
            Address addr;
            addr.customerId = custRes.user.id();
            addr.label = "Home";
            addr.street = "245 Lexington Ave, Apt 4B";
            addr.city = "New York";
            addr.state = "NY";
            addr.postalCode = "10016";
            addr.phone = "+1 (555) 010-0002";
            addr.isDefault = true;
            addressRepo.create(addr);
        }
    }

    if (productRepo.findAll().empty()) {
        seedSampleData(productService, batchService);
    }

    // Seed a demo approved prescription for customer@medifind.demo if none exists
    if (auto custOpt = userRepo.findByEmail("customer@medifind.demo")) {
        if (rxRepo.findByCustomer(custOpt->id()).empty()) {
            std::string rxErr;
            PrescriptionItem item;
            item.productId = 2; // Amoxicillin 250mg
            item.dosePerIntake = 1;
            item.intakesPerDay = 3;
            item.maxDays = 7;
            int rxId = rxService.submitPrescription(
                custOpt->id(),
                "Dr. Elena Vance, MD",
                "Take 1 capsule every 8 hours after meals for up to 7 days.",
                "rx_demo_amoxicillin.pdf",
                true,
                {item},
                rxErr);
            if (rxId > 0) {
                if (auto empOpt = userRepo.findByEmail("employee@medifind.demo")) {
                    rxService.reviewPrescription(rxId, true, empOpt->id(), "Verified dosage schedule");
                }
            }
        }
    }

    MediFindApp app;

    // Configure CORS
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")
        .methods("GET"_method, "POST"_method, "PUT"_method, "DELETE"_method, "OPTIONS"_method)
        .headers("Content-Type", "Authorization");

    // Inject AuthService into AuthMiddleware
    app.get_middleware<AuthMiddleware>().authService = &authService;

    CROW_ROUTE(app, "/api/health").methods(crow::HTTPMethod::Get)([]() {
        return jsonResponse(200, json{
            {"status", "ok"},
            {"service", "medifind-backend"},
            {"database", "sqlite3"},
            {"version", "1.1.0"}
        });
    });

    CROW_ROUTE(app, "/").methods(crow::HTTPMethod::Get)([]() {
        return jsonResponse(200, json{
            {"message", "MediFind Backend API"},
            {"database", "sqlite3"},
            {"version", "1.1.0"}
        });
    });

    setupAuthRoutes(app, authService, userService, addressRepo, auditRepo);
    setupProductRoutes(app, productService, medicineService, batchService,
                       inventoryService, expiryService, auditRepo);
    setupOrderRoutes(app, orderService, productService, inventoryService, expiryService);
    setupPrescriptionRoutes(app, rxService);

    uint16_t port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        try { port = static_cast<uint16_t>(std::stoi(envPort)); } catch (...) {}
    }

    std::cout << "MediFind backend listening on http://0.0.0.0:" << port << "\n";
    app.port(port).multithreaded().run();
    return 0;
}
