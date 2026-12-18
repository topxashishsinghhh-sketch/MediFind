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
                      ExpiryService& expiryService, PrescriptionService& rxService);
void setupPrescriptionRoutes(MediFindApp& app, PrescriptionService& rxService);
void seedExpandedCatalog(ProductService& productService, BatchService& batchService);

static void seedSampleData(ProductService& productService, BatchService& batchService) {
    // Expanded Medicine Bank (INR pricing + realistic 2D packaging artwork)
    int p1 = productService.createProduct(
        "Paracetamol 500mg", "DoloCare", ProductCategory::Medicine,
        "MicroLabs India", "500mg", "Tablet (Strip of 15)", false,
        "Fast-acting analgesic and antipyretic for fever, headache, and mild body pain.",
        "/images/products/blister-tablet.svg");
    int p2 = productService.createProduct(
        "Amoxicillin 250mg", "MoxClin", ProductCategory::Medicine,
        "PharmaCo Labs", "250mg", "Capsule (Strip of 10)", true,
        "Broad-spectrum penicillin antibiotic for bacterial infections. Dispensed with valid prescription.",
        "/images/products/rx-bottle.svg");
    int p3 = productService.createProduct(
        "Omeprazole 20mg", "Omezil", ProductCategory::Medicine,
        "GutHealth Pharma", "20mg", "Delayed-Release Capsule", false,
        "Proton pump inhibitor for acid reflux, heartburn, and gastroesophageal discomfort.",
        "/images/products/rx-bottle.svg");
    int p4 = productService.createProduct(
        "Ibuprofen 400mg", "Brufenil", ProductCategory::Medicine,
        "PainAway Inc", "400mg", "Film-Coated Tablet", false,
        "NSAID indicated for inflammatory pain, dental ache, and muscle sprains.",
        "/images/products/blister-tablet.svg");
    int p5 = productService.createProduct(
        "Cetirizine 10mg", "AllerFree", ProductCategory::Medicine,
        "AllerFree Labs", "10mg", "Tablet (Strip of 10)", false,
        "Second-generation non-drowsy antihistamine for seasonal allergic rhinitis and sneezing.",
        "/images/products/blister-tablet.svg");
    int p6 = productService.createProduct(
        "Metformin 500mg SR", "GlycoCare", ProductCategory::Medicine,
        "USV Pharma", "500mg", "Sustained-Release Tablet", true,
        "First-line oral antihyperglycemic medication for Type 2 diabetes management. Rx required.",
        "/images/products/blister-tablet.svg");
    int p7 = productService.createProduct(
        "Atorvastatin 10mg", "LipidGuard", ProductCategory::Medicine,
        "CardioHealth Labs", "10mg", "Tablet (Strip of 15)", true,
        "HMG-CoA reductase inhibitor for cholesterol and lipid profile management. Rx required.",
        "/images/products/blister-tablet.svg");
    int p8 = productService.createProduct(
        "Azithromycin 500mg", "AzithroMed", ProductCategory::Medicine,
        "CiplaCare", "500mg", "Tablet (Pack of 5)", true,
        "Macrolide antibiotic for respiratory and throat infections. Strictly dispensed with Rx.",
        "/images/products/blister-tablet.svg");

    // Healthcare Devices, First Aid & Daily Nutrition
    int p9 = productService.createProduct(
        "Vitamin C 1000mg + Zinc", "NutriVital", ProductCategory::Healthcare,
        "HealthPlus Nutrition", "1000mg", "Effervescent Tablet", false,
        "Daily immune support antioxidant formula. Recommended task: 1 tablet dissolved in 200ml water post-breakfast.",
        "/images/products/nutrition-jar.svg");
    int p10 = productService.createProduct(
        "Digital Blood Pressure Monitor", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "Upper-Arm Cuff", "Medical Device", false,
        "Clinically validated oscillometric BP monitor with irregular heartbeat detection. Daily task: measure seated at 8 AM.",
        "/images/products/bp-monitor.svg");
    int p11 = productService.createProduct(
        "Daily Multivitamin & Mineral", "DailyWell", ProductCategory::Healthcare,
        "DailyWell Health", "24 Nutrients", "Softgel Bottle", false,
        "Balanced B-complex, Vitamin D3, Iron, and Zinc blend. Daily task: 1 softgel with lunch for energy metabolism.",
        "/images/products/nutrition-jar.svg");
    int p12 = productService.createProduct(
        "Comprehensive First Aid Kit", "SafeCare", ProductCategory::Healthcare,
        "SafeCare Supplies", "85-Piece", "Travel Case", false,
        "Sterile gauze dressings, antiseptic wipes, crepe bandages, and trauma shears for home & travel.",
        "/images/products/first-aid-kit.svg");
    int p13 = productService.createProduct(
        "Infrared Forehead Thermometer", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "Non-Contact", "Medical Device", false,
        "1-second clinical infrared temperature readout with fever alert backlight.",
        "/images/products/thermometer.svg");
    int p14 = productService.createProduct(
        "Fingertip Pulse Oximeter", "OxiCheck", ProductCategory::Healthcare,
        "MediTech Devices", "SpO2 + PR", "Medical Device", false,
        "Dual-wavelength LED oximeter for blood oxygen saturation and pulse rate monitoring.",
        "/images/products/oximeter.svg");
    int p15 = productService.createProduct(
        "Omega-3 Fish Oil 1000mg", "NutriVital", ProductCategory::Healthcare,
        "HealthPlus Nutrition", "EPA 180 / DHA 120", "Softgel Bottle", false,
        "Purified heart and joint health omega-3 fatty acids. Daily task: 1 softgel after dinner.",
        "/images/products/nutrition-jar.svg");
    int p16 = productService.createProduct(
        "ORS Electrolyte Hydration Pack", "HydraMed", ProductCategory::Healthcare,
        "SafeCare Supplies", "21.8g × 10", "Oral Powder", false,
        "WHO-formula oral rehydration salts for rapid electrolyte recovery. Daily task: sip 1L during heat/fatigue.",
        "/images/products/blister-tablet.svg");

    // FEFO Batches in INR (₹)
    batchService.createBatch(p1, "2025-01-01", "2027-06-01", 18.00, 45.00, 150, 101);
    batchService.createBatch(p1, "2025-03-01", "2028-02-01", 19.00, 48.00, 200, 102);

    batchService.createBatch(p2, "2025-02-01", "2027-03-15", 82.00, 145.00, 80, 103);
    batchService.createBatch(p2, "2025-04-01", "2028-01-01", 85.00, 145.00, 120, 104);

    batchService.createBatch(p3, "2025-01-15", "2027-09-01", 60.00, 120.00, 100, 105);
    batchService.createBatch(p3, "2025-05-01", "2028-06-01", 62.00, 120.00, 90, 106);

    // Ibuprofen: low-stock batch (5 units) + fresh batch
    batchService.createBatch(p4, "2025-02-15", "2027-08-01", 32.00, 65.00, 5, 107);
    batchService.createBatch(p4, "2025-06-01", "2028-03-01", 34.00, 65.00, 200, 108);

    // Cetirizine: near-expiry batch + fresh batch
    batchService.createBatch(p5, "2025-01-01", "2027-01-20", 25.00, 55.00, 60, 109);
    batchService.createBatch(p5, "2025-07-01", "2028-09-01", 26.00, 55.00, 100, 110);

    batchService.createBatch(p6, "2025-04-01", "2028-04-01", 48.00, 95.00, 140, 111);
    batchService.createBatch(p7, "2025-05-01", "2028-05-01", 72.00, 135.00, 110, 112);
    batchService.createBatch(p8, "2025-06-01", "2028-01-15", 65.00, 118.00, 90, 113);

    // Healthcare & Nutrition batches
    batchService.createBatch(p9, "2025-03-01", "2028-03-01", 160.00, 299.00, 200, 114);
    batchService.createBatch(p10, "2025-04-01", "2029-04-01", 1650.00, 2499.00, 50, 115);
    batchService.createBatch(p11, "2025-05-01", "2028-05-01", 240.00, 449.00, 150, 116);
    batchService.createBatch(p12, "2025-06-01", "2029-06-01", 420.00, 699.00, 80, 117);
    batchService.createBatch(p13, "2025-07-01", "2028-07-01", 780.00, 1299.00, 120, 118);
    batchService.createBatch(p14, "2025-07-15", "2029-01-01", 620.00, 999.00, 75, 119);
    batchService.createBatch(p15, "2025-08-01", "2028-08-01", 310.00, 549.00, 130, 120);
    batchService.createBatch(p16, "2025-08-15", "2027-11-01", 95.00, 180.00, 160, 121);

    std::cout << "[seed] Expanded Medicine Bank, Devices & Nutrition seeded in SQLite (INR)\n";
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
        seedExpandedCatalog(productService, batchService);
    }

    // Seed a demo approved prescription for customer@medifind.demo if none exists
    if (auto custOpt = userRepo.findByEmail("customer@medifind.demo")) {
        if (rxRepo.findByCustomer(custOpt->id()).empty()) {
            int demoRxProductId = 36; // Amoxicillin 250mg in expanded catalog
            for (const auto& prod : productRepo.findAll()) {
                if (prod.name == "Amoxicillin 250mg") {
                    demoRxProductId = prod.id();
                    break;
                }
            }
            std::string rxErr;
            PrescriptionItem item;
            item.productId = demoRxProductId;
            item.dosePerIntake = 1;
            item.intakesPerDay = 3;
            item.maxDays = 7;
            int rxId = rxService.submitPrescription(
                custOpt->id(),
                "Dr. Elena Vance, MD",
                "Take 1 capsule every 8 hours after meals for up to 7 days.",
                "rx_demo_amoxicillin.txt",
                true,
                {item},
                rxErr,
                "rx_demo_amoxicillin.txt",
                "text/plain",
                "TUVESUZJTkQgQ0xJTklDQUwgUFJFU0NSSVBUSU9OCkRvY3RvcjogRHIuIEVsZW5hIFZhbmNlLCBNRApQYXRpZW50OiBBYXJhdiBTaGFybWEKTWVkaWNhdGlvbjogQW1veGljaWxsaW4gMjUwbWcKQ29uc2VudDogRXhwbGljaXRseSBncmFudGVk");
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
    setupOrderRoutes(app, orderService, productService, inventoryService, expiryService, rxService);
    setupPrescriptionRoutes(app, rxService);

    uint16_t port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        try { port = static_cast<uint16_t>(std::stoi(envPort)); } catch (...) {}
    }

    std::cout << "MediFind backend listening on http://0.0.0.0:" << port << "\n";
    app.port(port).multithreaded().run();
    return 0;
}
