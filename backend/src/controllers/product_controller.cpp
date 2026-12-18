#include "app_types.h"
#include "product_service.h"
#include "medicine_service.h"
#include "batch_service.h"
#include "inventory_service.h"
#include "expiry_service.h"
#include "repositories/repository_interfaces.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

static std::string prodNowIso() {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&t), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

static std::string toLowerStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

static json enrichProductJson(const Product& p, InventoryService& inventoryService) {
    json j = p.toJson();
    j["availableStock"] = inventoryService.getAvailableStock(p.id());
    j["minPrice"] = inventoryService.getLowestActivePrice(p.id());
    return j;
}

void setupProductRoutes(MediFindApp& app, ProductService& productService,
                        MedicineService& /*medicineService*/, BatchService& batchService,
                        InventoryService& inventoryService, ExpiryService& expiryService,
                        IAuditRepository& auditRepo) {

    // GET /api/products (public; supports ?category=, ?search=, ?prescriptionRequired=)
    CROW_ROUTE(app, "/api/products").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto categoryParam = req.url_params.get("category");
            auto searchParam = req.url_params.get("search");
            auto rxParam = req.url_params.get("prescriptionRequired");

            std::string cat = categoryParam ? toLowerStr(categoryParam) : "";
            std::string searchQ = searchParam ? toLowerStr(searchParam) : "";

            std::vector<Product> list;
            if (cat == "medicine" || cat == "medicines") {
                list = productService.listAvailableProducts();
            } else if (cat == "healthcare") {
                list = productService.listHealthcareProducts();
            } else {
                list = productService.listAvailableProducts();
                auto hcs = productService.listHealthcareProducts();
                list.insert(list.end(), hcs.begin(), hcs.end());
            }

            json products = json::array();
            for (const auto& p : list) {
                if (!searchQ.empty()) {
                    bool matches = toLowerStr(p.name).find(searchQ) != std::string::npos ||
                                   toLowerStr(p.brand).find(searchQ) != std::string::npos ||
                                   toLowerStr(p.manufacturer).find(searchQ) != std::string::npos ||
                                   toLowerStr(p.description).find(searchQ) != std::string::npos;
                    if (!matches) continue;
                }
                if (rxParam) {
                    bool wantRx = (std::string(rxParam) == "true" || std::string(rxParam) == "1");
                    if (p.prescriptionRequired != wantRx) continue;
                }
                products.push_back(enrichProductJson(p, inventoryService));
            }

            return jsonResponse(200, json{{"products", products}});
        }
    );

    // GET /api/products/<int> (public; batches sorted in FEFO order via ExpiryBST)
    CROW_ROUTE(app, "/api/products/<int>").methods(crow::HTTPMethod::Get)(
        [&](int id) {
            auto opt = productService.getProduct(id);
            if (!opt.has_value()) {
                return errorResponse(404, "Product not found");
            }
            json body = enrichProductJson(opt.value(), inventoryService);
            body["product"] = body; // preserve nested compatibility if inspected

            auto batches = inventoryService.getBatchesFEFO(id);
            json batchArray = json::array();
            for (const auto& b : batches) batchArray.push_back(b.toJson());
            body["batches"] = batchArray;

            return jsonResponse(200, body);
        }
    );

    // POST /api/products (Admin only)
    CROW_ROUTE(app, "/api/products").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAdmin(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string name = payload.value("name", "");
            std::string brand = payload.value("brand", "");
            std::string category = payload.value("category", "healthcare");
            std::string manufacturer = payload.value("manufacturer", "");
            std::string strength = payload.value("strength", "");
            std::string dosageForm = payload.value("dosageForm", "");
            bool prescriptionRequired = payload.value("prescriptionRequired", false);
            std::string description = payload.value("description", "");
            std::string imageUrl = payload.value("imageUrl", "");
            std::string whereToUse = payload.value("whereToUse", "");
            std::string howWhenToUse = payload.value("howWhenToUse", "");
            std::string safeAgeGroup = payload.value("safeAgeGroup", "");
            std::string restrictedAgeGroup = payload.value("restrictedAgeGroup", "");
            std::string restrictionLevel = payload.value("restrictionLevel", prescriptionRequired ? "rx" : "otc");

            ProductCategory cat = (toLowerStr(category) == "medicine")
                ? ProductCategory::Medicine : ProductCategory::Healthcare;

            int result = productService.createProduct(name, brand, cat, manufacturer,
                strength, dosageForm, prescriptionRequired, description, imageUrl,
                whereToUse, howWhenToUse, safeAgeGroup, restrictedAgeGroup, restrictionLevel);

            if (result == -1) return errorResponse(400, "Name, brand, and manufacturer are required");
            if (result == -2) return errorResponse(409, "Product with this name and brand already exists");

            auditRepo.log({0, ctx.auth->user.id(), "PRODUCT_CREATED", "product", result,
                           name + " (" + brand + ")", prodNowIso()});

            return jsonResponse(201, json{
                {"id", result},
                {"message", "Product created successfully"}
            });
        }
    );

    // POST /api/batches (Admin only)
    CROW_ROUTE(app, "/api/batches").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAdmin(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            int productId = payload.value("productId", 0);
            std::string manufacturingDate = payload.value("manufacturingDate", "");
            std::string expiryDate = payload.value("expiryDate", "");
            double purchasePrice = payload.value("purchasePrice", 0.0);
            double sellingPrice = payload.value("sellingPrice", 0.0);
            int physicalQuantity = payload.value("physicalQuantity", 0);
            int supplierId = payload.value("supplierId", 0);

            if (!productService.getProduct(productId).has_value()) {
                return errorResponse(404, "Product not found");
            }

            int result = batchService.createBatch(productId, manufacturingDate, expiryDate,
                purchasePrice, sellingPrice, physicalQuantity, supplierId);

            if (result == -1) return errorResponse(400, "Invalid batch data");
            if (result == -2) return errorResponse(400, "Selling price must be >= purchase price");
            if (result == -3) return errorResponse(400, "Physical quantity cannot be negative");

            auditRepo.log({0, ctx.auth->user.id(), "BATCH_CREATED", "batch", result,
                           "Product #" + std::to_string(productId) + " qty=" + std::to_string(physicalQuantity),
                           prodNowIso()});

            return jsonResponse(201, json{
                {"id", result},
                {"message", "Batch created successfully"}
            });
        }
    );

    // GET /api/batches/product/<int> (Staff/Admin)
    CROW_ROUTE(app, "/api/batches/product/<int>").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req, int productId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            auto batches = inventoryService.getBatchesFEFO(productId);
            json batchArray = json::array();
            for (const auto& b : batches) batchArray.push_back(b.toJson());
            return jsonResponse(200, json{{"batches", batchArray}});
        }
    );

    // GET /api/inventory/stock/<int> (public)
    CROW_ROUTE(app, "/api/inventory/stock/<int>").methods(crow::HTTPMethod::Get)(
        [&](int productId) {
            int stock = inventoryService.getAvailableStock(productId);
            return jsonResponse(200, json{
                {"productId", productId},
                {"availableStock", stock}
            });
        }
    );

    // POST /api/inventory/reserve (Staff/Admin)
    CROW_ROUTE(app, "/api/inventory/reserve").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            int productId = payload.value("productId", 0);
            int quantity = payload.value("quantity", 0);
            if (productId <= 0 || quantity <= 0) {
                return errorResponse(400, "Invalid productId or quantity");
            }

            std::vector<InventoryService::BatchAllocation> allocations;
            if (!inventoryService.reserveStockFEFO(productId, quantity, allocations)) {
                return jsonResponse(400, json{
                    {"error", "Insufficient stock"},
                    {"availableStock", inventoryService.getAvailableStock(productId)}
                });
            }

            json allocArray = json::array();
            for (const auto& a : allocations) {
                allocArray.push_back(json{{"batchId", a.batchId}, {"quantity", a.quantity}});
            }

            return jsonResponse(200, json{
                {"message", "Stock reserved successfully"},
                {"allocations", allocArray}
            });
        }
    );

    // GET /api/inventory/expiry-alerts (Staff/Admin; powered by MinHeap via ExpiryService)
    CROW_ROUTE(app, "/api/inventory/expiry-alerts").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            int days = 90;
            if (auto p = req.url_params.get("days")) {
                try { days = std::stoi(p); } catch (...) {}
            }

            auto alerts = expiryService.getExpiryAlerts(days);
            json arr = json::array();
            for (const auto& a : alerts) {
                arr.push_back(json{
                    {"priority", a.priority},
                    {"batchId", a.batchId},
                    {"productId", a.productId},
                    {"type", a.type},
                    {"message", a.message}
                });
            }
            return jsonResponse(200, json{{"alerts", arr}});
        }
    );

    // GET /api/inventory/low-stock (Staff/Admin; powered by MinHeap via ExpiryService)
    CROW_ROUTE(app, "/api/inventory/low-stock").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            int threshold = 10;
            if (auto p = req.url_params.get("threshold")) {
                try { threshold = std::stoi(p); } catch (...) {}
            }

            auto alerts = expiryService.getLowStockAlerts(threshold);
            json arr = json::array();
            for (const auto& a : alerts) {
                arr.push_back(json{
                    {"priority", a.priority},
                    {"batchId", a.batchId},
                    {"productId", a.productId},
                    {"type", a.type},
                    {"message", a.message}
                });
            }
            return jsonResponse(200, json{{"alerts", arr}});
        }
    );
}
