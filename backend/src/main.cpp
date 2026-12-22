#include "crow.h"
#include "nlohmann/json.hpp"
#include <iostream>
#include <string>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <vector>

#include "auth_service.h"
#include "user_service.h"
#include "repositories/user_repository.h"
#include "product_service.h"
#include "medicine_service.h"
#include "batch_service.h"
#include "inventory_service.h"
#include "expiry_service.h"
#include "repositories/product_repository.h"
#include "repositories/order_repository.h"
#include "repositories/repository_interfaces.h"
#include "repositories/sqlite_database.h"
#include "repositories/sqlite_repositories.h"
#include "prescription_service.h"
#include "order_service.h"
#include "security/jwt_handler.h"
#include "security/rate_limiter.h"
#include "security/cors_middleware.h"
#include "security/security_headers.h"
#include "security/request_logger.h"
#include "security/structured_logger.h"
#include "app_types.h"

using json = nlohmann::json;
namespace fs = std::filesystem;

// Helper for C++17 string ends_with
inline bool ends_with(const std::string& str, const std::string& suffix) {
    if (str.length() < suffix.length()) return false;
    return str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0;
}

void setupPrescriptionRoutes(MediFindApp& app, PrescriptionService& rxService);

// Configuration from environment
struct AppConfig {
    std::string jwtSecret;
    std::string jwtIssuer;
    int accessTokenTTL;
    int refreshTokenTTL;
    std::vector<std::string> corsOrigins;
    bool isProduction;
    std::string logLevel;
    int port;
    std::string dbPath;

    static AppConfig fromEnv() {
        AppConfig cfg;
        cfg.jwtSecret = getEnv("JWT_SECRET", "dev-secret-change-in-production-min-32-chars");
        cfg.jwtIssuer = getEnv("JWT_ISSUER", "medifind");
        cfg.accessTokenTTL = std::stoi(getEnv("ACCESS_TOKEN_TTL", "900"));      // 15 min
        cfg.refreshTokenTTL = std::stoi(getEnv("REFRESH_TOKEN_TTL", "604800")); // 7 days
        cfg.corsOrigins = parseOrigins(getEnv("CORS_ORIGINS", ""));
        cfg.isProduction = getEnv("ENVIRONMENT", "development") == "production";
        cfg.logLevel = getEnv("LOG_LEVEL", "info");
        cfg.port = std::stoi(getEnv("PORT", "8080"));
        cfg.dbPath = getEnv("DB_PATH", "data/medifind.db");
        return cfg;
    }

private:
    static std::string getEnv(const std::string& key, const std::string& defaultValue) {
        const char* val = std::getenv(key.c_str());
        return val ? val : defaultValue;
    }

    static std::vector<std::string> parseOrigins(const std::string& origins) {
        std::vector<std::string> result;
        if (origins.empty()) return result;
        std::stringstream ss(origins);
        std::string item;
        while (std::getline(ss, item, ',')) {
            item.erase(0, item.find_first_not_of(" \t"));
            item.erase(item.find_last_not_of(" \t") + 1);
            if (!item.empty()) result.push_back(item);
        }
        return result;
    }
};

inline crow::response ok_response(const json& body) {
    return crow::response(200, body.dump());
}

inline crow::response created_response(const json& body) {
    return crow::response(201, body.dump());
}

inline crow::response bad_request(const std::string& message) {
    json body;
    body["error"] = message;
    return crow::response(400, body.dump());
}

inline crow::response not_found(const std::string& message) {
    json body;
    body["error"] = message;
    return crow::response(404, body.dump());
}

inline crow::response server_error(const std::string& message) {
    json body;
    body["error"] = message;
    return crow::response(500, body.dump());
}

inline crow::response unauthorized(const std::string& message = "Authentication required") {
    json body;
    body["error"] = message;
    return crow::response(401, body.dump());
}

inline crow::response forbidden(const std::string& message = "Insufficient permissions") {
    json body;
    body["error"] = message;
    return crow::response(403, body.dump());
}

inline crow::response too_many_requests(const std::string& message = "Rate limit exceeded", int retryAfter = 60) {
    json body;
    body["error"] = message;
    crow::response res(429, body.dump());
    res.set_header("Retry-After", std::to_string(retryAfter));
    return res;
}

void setupAuthRoutes(MediFindApp& app, AuthService& authService, UserService& userService);
void setupProductRoutes(MediFindApp& app, ProductService& productService,
                        MedicineService& medicineService, BatchService& batchService,
                        InventoryService& inventoryService, ExpiryService& expiryService,
                        IAuditRepository& auditRepo);
void setupOrderRoutes(MediFindApp& app, OrderService& orderService,
                      ProductService& productService, InventoryService& inventoryService,
                      ExpiryService& expiryService, PrescriptionService& rxService);

// Rate limiters - very high limits for testing
RateLimiter authLoginLimiter(RateLimitConfig{10000, std::chrono::minutes(1), "auth:login:"});
RateLimiter authRegisterLimiter(RateLimitConfig{10000, std::chrono::minutes(1), "auth:register:"});
RateLimiter authRefreshLimiter(RateLimitConfig{10000, std::chrono::minutes(1), "auth:refresh:"});
RateLimiter apiGeneralLimiter(RateLimitPresets::API_GENERAL);
RateLimiter apiSearchLimiter(RateLimitPresets::API_SEARCH);
RateLimiter apiOrdersLimiter(RateLimitPresets::API_ORDERS);

// Helper to get client identifier for rate limiting
std::string getClientIdentifier(const crow::request& req) {
    auto forwarded = req.get_header_value("X-Forwarded-For");
    if (!forwarded.empty()) {
        size_t comma = forwarded.find(',');
        if (comma != std::string::npos) forwarded = forwarded.substr(0, comma);
        return forwarded;
    }
    return req.remote_ip_address;
}

// Rate limit middleware wrapper
template<typename Limiter>
auto makeRateLimitMiddleware(Limiter& limiter) {
    return [&](const crow::request& req, crow::response& res) {
        auto identifier = getClientIdentifier(req);
        auto result = limiter.check(identifier);
        res.set_header("X-Rate-Limit-Limit", std::to_string(limiter.getMaxRequests()));
        res.set_header("X-Rate-Limit-Remaining", std::to_string(result.remaining));
        res.set_header("X-Rate-Limit-Reset", std::to_string(result.resetSeconds));
        if (!result.allowed) {
            res = too_many_requests("Rate limit exceeded", result.resetSeconds);
            res.end();
            return false;
        }
        return true;
    };
}

static std::string currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

// Seed sample products and batches
void seedSampleData(ProductService& productService, BatchService& batchService) {
    // Medicines
    int p1 = productService.createProduct(
        "Paracetamol 500mg", "MediCare", ProductCategory::Medicine,
        "MediCare Pharmaceuticals", "500mg", "Tablet", false,
        "Pain relief and fever reduction medication.", "/images/products/blister-tablet.svg");
    int p2 = productService.createProduct(
        "Amoxicillin 250mg", "PharmaCo", ProductCategory::Medicine,
        "PharmaCo Labs", "250mg", "Capsule", true,
        "Antibiotic for bacterial infections. Requires prescription.", "/images/products/rx-bottle.svg");
    int p3 = productService.createProduct(
        "Omeprazole 20mg", "GutHealth", ProductCategory::Medicine,
        "GutHealth Pharma", "20mg", "Tablet", false,
        "Proton pump inhibitor for acid reflux.", "/images/products/blister-tablet.svg");
    int p4 = productService.createProduct(
        "Ibuprofen 400mg", "PainAway", ProductCategory::Medicine,
        "PainAway Inc", "400mg", "Tablet", false,
        "Non-steroidal anti-inflammatory drug for pain relief.", "/images/products/blister-tablet.svg");
    int p5 = productService.createProduct(
        "Cetirizine 10mg", "AllerFree", ProductCategory::Medicine,
        "AllerFree Labs", "10mg", "Tablet", false,
        "Antihistamine for allergy relief.", "/images/products/blister-tablet.svg");

    // Healthcare products
    int p6 = productService.createProduct(
        "Vitamin C 1000mg", "HealthPlus", ProductCategory::Healthcare,
        "HealthPlus Nutrition", "", "", false,
        "Immune support supplement.", "/images/products/nutrition-jar.svg");
    int p7 = productService.createProduct(
        "Digital Blood Pressure Monitor", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "", "", false,
        "Automatic digital blood pressure monitor.", "/images/products/bp-monitor.svg");
    int p8 = productService.createProduct(
        "Multivitamin Tablets", "DailyWell", ProductCategory::Healthcare,
        "DailyWell Health", "", "", false,
        "Daily multivitamin supplement.", "/images/products/nutrition-jar.svg");
    int p9 = productService.createProduct(
        "First Aid Kit", "SafeCare", ProductCategory::Healthcare,
        "SafeCare Supplies", "", "", false,
        "Comprehensive first aid kit for home and travel.", "/images/products/first-aid-kit.svg");
    int p10 = productService.createProduct(
        "Digital Thermometer", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "", "", false,
        "Digital infrared thermometer.", "/images/products/thermometer.svg");

    // Additional medicines
    int p11 = productService.createProduct(
        "Aspirin 81mg", "MediCare", ProductCategory::Medicine,
        "MediCare Pharmaceuticals", "81mg", "Tablet", false,
        "Low-dose aspirin for heart health and pain relief.", "/images/products/blister-tablet.svg");
    int p12 = productService.createProduct(
        "Cough Syrup 100ml", "PharmaCo", ProductCategory::Medicine,
        "PharmaCo Labs", "100ml", "Syrup", false,
        "Cough suppressant and expectorant syrup.", "/images/products/rx-bottle.svg");
    int p13 = productService.createProduct(
        "Salbutamol Inhaler 100mcg", "LungCare", ProductCategory::Medicine,
        "LungCare Pharma", "100mcg", "Inhaler", true,
        "Bronchodilator inhaler for asthma relief. Requires prescription.", "/images/products/rx-bottle.svg");
    int p14 = productService.createProduct(
        "Loratadine 10mg", "AllerFree", ProductCategory::Medicine,
        "AllerFree Labs", "10mg", "Tablet", false,
        "Non-drowsy antihistamine for allergy relief.", "/images/products/blister-tablet.svg");
    int p15 = productService.createProduct(
        "Metformin 500mg", "SugarCare", ProductCategory::Medicine,
        "SugarCare Pharma", "500mg", "Tablet", true,
        "Oral diabetes medication. Requires prescription.", "/images/products/blister-tablet.svg");

    // Additional healthcare products
    int p16 = productService.createProduct(
        "Adhesive Bandages 100pcs", "SafeCare", ProductCategory::Healthcare,
        "SafeCare Supplies", "", "", false,
        "Sterile adhesive bandages for minor cuts and wounds.", "/images/products/first-aid-kit.svg");
    int p17 = productService.createProduct(
        "Hand Sanitizer 500ml", "CleanCare", ProductCategory::Healthcare,
        "CleanCare Hygiene", "", "", false,
        "Alcohol-based hand sanitizer gel with moisturizer.", "/images/products/nutrition-jar.svg");
    int p18 = productService.createProduct(
        "Surgical Face Masks 50pcs", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "", "", false,
        "3-ply disposable surgical face masks, breathable and comfortable.", "/images/products/first-aid-kit.svg");
    int p19 = productService.createProduct(
        "Glucose Test Strips 50pcs", "MediTech", ProductCategory::Healthcare,
        "MediTech Devices", "", "", false,
        "Blood glucose test strips compatible with standard glucometers.", "/images/products/oximeter.svg");
    int p20 = productService.createProduct(
        "Antiseptic Cream 30g", "SafeCare", ProductCategory::Medicine,
        "SafeCare Supplies", "30g", "Cream", false,
        "Antiseptic cream for minor skin infections and wounds.", "/images/products/blister-tablet.svg");

    // Batches for Paracetamol (p1) - FEFO test data
    batchService.createBatch(p1, "2025-01-01", "2027-06-01", 2.00, 4.99, 150, 101);
    batchService.createBatch(p1, "2025-03-01", "2027-12-01", 2.10, 4.99, 200, 102);

    // Batches for Amoxicillin (p2) - prescription required
    batchService.createBatch(p2, "2025-02-01", "2027-03-15", 10.00, 18.99, 80, 103);
    batchService.createBatch(p2, "2025-04-01", "2028-01-01", 10.50, 18.99, 120, 104);

    // Batches for Omeprazole (p3)
    batchService.createBatch(p3, "2025-01-15", "2027-09-01", 5.00, 14.50, 100, 105);
    batchService.createBatch(p3, "2025-05-01", "2028-06-01", 5.20, 14.50, 90, 106);

    // Batches for Ibuprofen (p4) - one low stock
    batchService.createBatch(p4, "2025-02-15", "2027-08-01", 3.00, 7.99, 5, 107);  // low stock
    batchService.createBatch(p4, "2025-06-01", "2028-03-01", 3.10, 7.99, 200, 108);

    // Batches for Cetirizine (p5) - one near expiry
    batchService.createBatch(p5, "2025-01-01", "2026-12-01", 2.50, 6.25, 60, 109);  // near expiry
    batchService.createBatch(p5, "2025-07-01", "2028-09-01", 2.60, 6.25, 100, 110);

    // Batches for healthcare products
    batchService.createBatch(p6, "2025-03-01", "2028-03-01", 6.00, 12.50, 200, 111);
    batchService.createBatch(p7, "2025-04-01", "2029-04-01", 30.00, 45.00, 50, 112);
    batchService.createBatch(p8, "2025-05-01", "2028-05-01", 8.00, 15.99, 150, 113);
    batchService.createBatch(p9, "2025-06-01", "2029-06-01", 15.00, 25.00, 80, 114);
    batchService.createBatch(p10, "2025-07-01", "2028-07-01", 5.00, 12.00, 120, 115);

    // Batches for additional medicines
    batchService.createBatch(p11, "2025-02-01", "2028-02-01", 1.50, 3.99, 300, 116);
    batchService.createBatch(p12, "2025-03-01", "2027-03-01", 4.00, 8.50, 100, 117);
    batchService.createBatch(p13, "2025-04-01", "2027-04-01", 12.00, 22.00, 60, 118);
    batchService.createBatch(p14, "2025-05-01", "2028-05-01", 2.00, 5.25, 250, 119);
    batchService.createBatch(p15, "2025-06-01", "2028-06-01", 3.50, 7.99, 180, 120);  // prescription required

    // Batches for additional healthcare products
    batchService.createBatch(p16, "2025-07-01", "2029-07-01", 8.00, 14.99, 200, 121);
    batchService.createBatch(p17, "2025-08-01", "2028-08-01", 3.00, 6.50, 300, 122);
    batchService.createBatch(p18, "2025-09-01", "2029-09-01", 12.00, 18.99, 150, 123);
    batchService.createBatch(p19, "2025-10-01", "2028-10-01", 5.00, 9.99, 100, 124);
    batchService.createBatch(p20, "2025-11-01", "2028-11-01", 4.50, 8.99, 120, 125);

    std::cout << "[seed] Sample products and batches created\n";
}

int main() {
    std::fprintf(stderr, "DEBUG: main() entered\n");
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // Load configuration
    AppConfig config = AppConfig::fromEnv();

    // Initialize structured logger
    LogLevel logLevel = LogLevel::INFO;
    if (config.logLevel == "trace") logLevel = LogLevel::TRACE;
    else if (config.logLevel == "debug") logLevel = LogLevel::DEBUG;
    else if (config.logLevel == "warn") logLevel = LogLevel::WARN;
    else if (config.logLevel == "error") logLevel = LogLevel::ERR;

    StructuredLogger logger("medifind-backend", logLevel, config.isProduction, "");
    auto& log = getLogger(); // Initialize global logger

    log.info("main", "Starting MediFind backend", {
        {"version", "1.0.0"},
        {"environment", config.isProduction ? "production" : "development"},
        {"port", config.port}
    });

    // Repositories (SQLite)
    fs::create_directories("data");
    SqliteDatabase db("data/medifind.db");
    SqliteUserRepository userRepo(db);
    SqliteProductRepository productRepo(db);
    SqliteBatchRepository batchRepo(db);
    SqliteOrderRepository orderRepo(db);
    SqliteOrderItemRepository itemRepo(db);
    SqlitePrescriptionRepository prescriptionRepo(db);
    SqliteAuditRepository auditRepo(db);
    log.info("main", "SQLite repositories initialized");

    // JWT Handler
    JWTHandler jwtHandler(config.jwtSecret, config.jwtIssuer, config.accessTokenTTL, config.refreshTokenTTL);

    // Services
    AuthService authService(userRepo, jwtHandler);
    UserService userService(userRepo);
    ProductService productService(productRepo);
    MedicineService medicineService(productRepo);
    BatchService batchService(batchRepo);
    InventoryService inventoryService(productRepo, batchRepo);
    ExpiryService expiryService(productRepo, batchRepo);
    OrderService orderService(orderRepo, itemRepo, batchRepo, productRepo, inventoryService);
    PrescriptionService rxService(prescriptionRepo, productRepo, inventoryService, &auditRepo);
    log.info("main", "Services initialized");

    // Seed default users with strong passwords
    if (!userRepo.emailExists("admin@medifind.demo")) {
        authService.registerUser("admin@medifind.demo", "Admin@123!", "System Administrator",
                                 "+1 000 000 0000", UserRole::Admin);
    }
    if (!userRepo.emailExists("employee@medifind.demo")) {
        authService.registerUser("employee@medifind.demo", "Emp@123!", "Pharmacy Employee",
                                 "+1 000 000 0001", UserRole::Employee);
    }
    if (!userRepo.emailExists("customer@medifind.demo")) {
        authService.registerUser("customer@medifind.demo", "Cust@123!", "Demo Customer",
                                 "+1 000 000 0002", UserRole::Customer);
    }
    log.info("main", "Default users seeded");

    // Seed sample products/batches (only if products table is empty)
    auto existing = productRepo.findAll();
    if (existing.empty()) {
        seedSampleData(productService, batchService);
    }
    log.info("main", "Sample data seeded");

    // Simple crow app without middleware for now
    MediFindApp app;

    // Health check
    CROW_ROUTE(app, "/api/health").methods(crow::HTTPMethod::Get)([]() {
        json body;
        body["status"] = "ok";
        body["service"] = "medifind-backend";
        body["version"] = "1.0.0";
        body["timestamp"] = currentTimeIso();
        return ok_response(body);
    });

    // Readiness check (for k8s)
    CROW_ROUTE(app, "/api/ready").methods(crow::HTTPMethod::Get)([]() {
        json body;
        body["status"] = "ready";
        return ok_response(body);
    });

    // Static file serving for frontend (SPA)
    // API routes take precedence, everything else serves static files or index.html for SPA routing
    auto serve_static = [](const crow::request& req, crow::response& res, const std::string& filepath) {
        std::string fullpath = "static/" + filepath;
        std::cout << "[static] Request: " << req.url << " -> " << fullpath << std::endl;
        
        // Debug: show current working directory
        std::cout << "[static] CWD: " << fs::current_path().string() << std::endl;
        std::cout << "[static] fullpath exists: " << (fs::exists(fullpath) ? "true" : "false") << std::endl;
        
        if (!fs::exists(fullpath)) {
            // For SPA routing: if not an API call and not a file, serve index.html
            if (filepath.find("api/") != 0 && filepath.find(".") == std::string::npos) {
                fullpath = "static/index.html";
                std::cout << "[static] Fallback to index.html: " << fullpath << " exists: " << (fs::exists(fullpath) ? "true" : "false") << std::endl;
            } else {
                res.code = 404;
                res.write("Not found");
                res.end();
                return;
            }
        }
        
        if (fs::is_directory(fullpath)) {
            fullpath += "/index.html";
        }
        
        // Determine content type
        std::string content_type = "text/plain";
        if (ends_with(fullpath, ".html")) content_type = "text/html";
        else if (ends_with(fullpath, ".js")) content_type = "application/javascript";
        else if (ends_with(fullpath, ".css")) content_type = "text/css";
        else if (ends_with(fullpath, ".png")) content_type = "image/png";
        else if (ends_with(fullpath, ".jpg") || ends_with(fullpath, ".jpeg")) content_type = "image/jpeg";
        else if (ends_with(fullpath, ".svg")) content_type = "image/svg+xml";
        else if (ends_with(fullpath, ".ico")) content_type = "image/x-icon";
        else if (ends_with(fullpath, ".json")) content_type = "application/json";
        else if (ends_with(fullpath, ".woff")) content_type = "font/woff";
        else if (ends_with(fullpath, ".woff2")) content_type = "font/woff2";
        else if (ends_with(fullpath, ".ttf")) content_type = "font/ttf";
        
        std::ifstream file(fullpath, std::ios::binary);
        if (!file) {
            std::cout << "[static] Failed to open file: " << fullpath << std::endl;
            res.code = 404;
            res.write("File not found");
            res.end();
            return;
        }
        
        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);
        
        std::string content(size, '\0');
        file.read(&content[0], size);
        std::cout << "[static] Serving " << fullpath << " (" << size << " bytes)" << std::endl;
        
        res.set_header("Content-Type", content_type);
        res.set_header("Cache-Control", ends_with(fullpath, ".html") ? "no-cache" : "public, max-age=31536000");
        res.write(content);
        res.end();
    };

    // Delegate to existing route setup (which includes rate limiting internally) - API routes FIRST
    setupAuthRoutes(app, authService, userService);

    // Product routes
    setupProductRoutes(app, productService, medicineService, batchService, inventoryService, expiryService, auditRepo);

    // Order routes
    setupOrderRoutes(app, orderService, productService, inventoryService, expiryService, rxService);

    // Prescription routes
    setupPrescriptionRoutes(app, rxService);

    // Catch-all route for static files and SPA routing (must be AFTER API routes)
    // This is a catch-all that will be tried last
    CROW_ROUTE(app, "/<path>")
    .methods(crow::HTTPMethod::Get)([&serve_static](const crow::request& req, crow::response& res, std::string path) {
        serve_static(req, res, path);
    });
    
    // Root route - serve index.html
    CROW_ROUTE(app, "/").methods(crow::HTTPMethod::Get)([&serve_static](const crow::request& req, crow::response& res) {
        serve_static(req, res, "index.html");
    });

    log.info("main", "MediFind backend starting", {
        {"address", "0.0.0.0"},
        {"port", config.port}
    });

    try {
        app.port(config.port).multithreaded().run();
    } catch (const std::exception& e) {
        log.fatal("main", "Crow run() exception", {{"error", e.what()}});
        return 1;
    } catch (...) {
        log.fatal("main", "Unknown exception in Crow run()");
        return 1;
    }

    return 0;
}
