#include "app_types.h"
#include "order_service.h"
#include "inventory_service.h"
#include "product_service.h"
#include "expiry_service.h"
#include "prescription_service.h"
#include <vector>

void setupOrderRoutes(MediFindApp& app, OrderService& orderService,
                      ProductService& productService, InventoryService& inventoryService,
                      ExpiryService& expiryService, PrescriptionService& rxService) {

    // GET /api/orders (Authenticated: customers see own orders; staff/admin see all or ?customerId=N)
    CROW_ROUTE(app, "/api/orders").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            const User& caller = ctx.auth->user;
            int filterCustomerId = caller.id();
            if (caller.role == UserRole::Employee || caller.role == UserRole::Admin) {
                filterCustomerId = -1;
                if (auto cid = req.url_params.get("customerId")) {
                    try { filterCustomerId = std::stoi(cid); } catch (...) {}
                }
            }

            auto orders = orderService.listOrders(filterCustomerId);
            json arr = json::array();
            for (const auto& o : orders) arr.push_back(o.toJson());
            return jsonResponse(200, json{{"orders", arr}});
        }
    );

    // GET /api/orders/<int> (Authenticated: owner or staff/admin)
    CROW_ROUTE(app, "/api/orders/<int>").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req, int orderId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            auto opt = orderService.getOrder(orderId);
            if (!opt.has_value()) {
                return errorResponse(404, "Order not found");
            }
            const User& caller = ctx.auth->user;
            if (opt->customerId != caller.id() &&
                caller.role != UserRole::Employee &&
                caller.role != UserRole::Admin) {
                return errorResponse(403, "Access denied");
            }
            return jsonResponse(200, opt.value().toJson());
        }
    );

    // POST /api/orders (Authenticated: binds order to authenticated user ID)
    CROW_ROUTE(app, "/api/orders").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string deliveryAddress = payload.value("deliveryAddress", "");
            if (deliveryAddress.empty()) {
                return errorResponse(400, "Delivery address is required");
            }
            if (!payload.contains("items") || !payload["items"].is_array() || payload["items"].empty()) {
                return errorResponse(400, "No items in order");
            }

            std::vector<CartItemRequest> cartItems;
            auto customerPrescriptions = rxService.listForCustomer(ctx.auth->user.id());
            for (const auto& item : payload["items"]) {
                if (!item.is_object()) return errorResponse(400, "Invalid item format");
                int pid = item.value("productId", 0);
                int qty = item.value("quantity", 0);
                if (pid <= 0 || qty <= 0) return errorResponse(400, "Invalid item productId or quantity");

                auto prodOpt = productService.getProduct(pid);
                if (prodOpt.has_value() && prodOpt->restrictionLevel == "extreme_rx") {
                    bool hasApprovedRx = false;
                    for (const auto& rx : customerPrescriptions) {
                        if (rx.status == "approved" && rx.consentGiven) {
                            for (const auto& rxItem : rx.items) {
                                if (rxItem.productId == pid) {
                                    hasApprovedRx = true;
                                    break;
                                }
                            }
                        }
                        if (hasApprovedRx) break;
                    }
                    if (!hasApprovedRx) {
                        return errorResponse(
                            403,
                            "Doctor permission required: '" + prodOpt->name +
                            "' is an extreme-condition medication and cannot be ordered without a pharmacist-approved prescription.");
                    }
                }

                cartItems.push_back({pid, qty});
            }

            int orderId = orderService.createOrder(ctx.auth->user.id(), cartItems, deliveryAddress);
            if (orderId == -1) return errorResponse(400, "No items in order");
            if (orderId == -2) return errorResponse(400, "Delivery address is required");
            if (orderId == -3) return errorResponse(400, "Invalid item data");
            if (orderId == -4) return errorResponse(404, "Product not found");
            if (orderId == -5) return errorResponse(400, "Insufficient stock");

            auto created = orderService.getOrder(orderId);
            return jsonResponse(201, json{
                {"id", orderId},
                {"order", created.has_value() ? created->toJson() : json{}},
                {"message", "Order created successfully"}
            });
        }
    );

    // POST /api/orders/<int>/cancel (Owner or Staff/Admin)
    CROW_ROUTE(app, "/api/orders/<int>/cancel").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int orderId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            auto opt = orderService.getOrder(orderId);
            if (!opt.has_value()) return errorResponse(404, "Order not found");
            const User& caller = ctx.auth->user;
            if (opt->customerId != caller.id() &&
                caller.role != UserRole::Employee &&
                caller.role != UserRole::Admin) {
                return errorResponse(403, "Access denied");
            }

            if (orderService.cancelOrder(orderId, caller.id())) {
                return jsonResponse(200, json{{"message", "Order cancelled"}});
            }
            return errorResponse(400, "Cannot cancel order in its current state");
        }
    );

    // POST /api/orders/<int>/pay (Owner or Admin; supports optional {"simulateFailure": true})
    CROW_ROUTE(app, "/api/orders/<int>/pay").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int orderId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            auto opt = orderService.getOrder(orderId);
            if (!opt.has_value()) return errorResponse(404, "Order not found");
            const User& caller = ctx.auth->user;
            if (opt->customerId != caller.id() && caller.role != UserRole::Admin) {
                return errorResponse(403, "Access denied");
            }

            bool simulateFailure = false;
            if (!req.body.empty()) {
                try {
                    auto payload = json::parse(req.body);
                    if (payload.is_object()) {
                        simulateFailure = payload.value("simulateFailure", false);
                    }
                } catch (...) {}
            }

            if (!orderService.markPaid(orderId, simulateFailure, caller.id())) {
                return errorResponse(400, "Cannot process payment for this order");
            }
            if (simulateFailure) {
                return jsonResponse(402, json{
                    {"error", "Simulated payment declined. Reserved stock has been released."},
                    {"status", "payment_failed"}
                });
            }
            return jsonResponse(200, json{{"message", "Payment successful"}, {"status", "paid"}});
        }
    );

    // POST /api/orders/<int>/processing (Staff/Admin)
    CROW_ROUTE(app, "/api/orders/<int>/processing").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int orderId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            if (orderService.markProcessing(orderId, ctx.auth->user.id())) {
                return jsonResponse(200, json{{"message", "Order moved to processing"}});
            }
            return errorResponse(400, "Cannot update order status");
        }
    );

    // POST /api/orders/<int>/dispatched (Staff/Admin)
    CROW_ROUTE(app, "/api/orders/<int>/dispatched").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int orderId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            if (orderService.markDispatched(orderId, ctx.auth->user.id())) {
                return jsonResponse(200, json{{"message", "Order dispatched"}});
            }
            return errorResponse(400, "Cannot update order status");
        }
    );

    // POST /api/orders/<int>/delivered (Staff/Admin)
    CROW_ROUTE(app, "/api/orders/<int>/delivered").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int orderId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            if (orderService.markDelivered(orderId, ctx.auth->user.id())) {
                return jsonResponse(200, json{{"message", "Order delivered"}});
            }
            return errorResponse(400, "Cannot update order status");
        }
    );

    // GET /api/staff/stats (Staff/Admin dashboard summary)
    CROW_ROUTE(app, "/api/staff/stats").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            auto meds = productService.listAvailableProducts();
            auto hcs = productService.listHealthcareProducts();
            auto allOrders = orderService.listOrders(-1);
            auto expiryAlerts = expiryService.getExpiryAlerts(90);
            auto lowStockAlerts = expiryService.getLowStockAlerts(10);

            double totalRevenue = 0.0;
            int pendingCount = 0;
            for (const auto& o : allOrders) {
                if (o.paymentStatus == "success") totalRevenue += o.totalAmount;
                if (o.status == "pending" || o.status == "paid" || o.status == "processing") {
                    ++pendingCount;
                }
            }

            return jsonResponse(200, json{
                {"productCount", meds.size() + hcs.size()},
                {"orderCount", allOrders.size()},
                {"activeOrders", pendingCount},
                {"inventoryValue", inventoryService.getInventoryValue(-1)},
                {"revenue", totalRevenue},
                {"expiryAlertCount", expiryAlerts.size()},
                {"lowStockAlertCount", lowStockAlerts.size()}
            });
        }
    );
}
