#include "app_types.h"
#include "auth_service.h"
#include "user_service.h"
#include "repositories/repository_interfaces.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

static std::string authNowIso() {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&t), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

void setupAuthRoutes(MediFindApp& app, AuthService& authService, UserService& userService,
                     IAddressRepository& addressRepo, IAuditRepository& auditRepo) {

    // POST /api/auth/register (public: strictly Customer role)
    CROW_ROUTE(app, "/api/auth/register").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            json payload;
            crow::response errRes;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string email = payload.value("email", "");
            std::string password = payload.value("password", "");
            std::string fullName = payload.value("fullName", "");
            std::string phone = payload.value("phone", "");

            auto result = authService.registerUser(email, password, fullName, phone, UserRole::Customer);
            if (!result.success) {
                return errorResponse(400, result.error);
            }

            auditRepo.log({0, result.user.id(), "USER_REGISTERED", "user", result.user.id(),
                           "Customer registration: " + email, authNowIso()});

            return jsonResponse(201, json{
                {"token", result.token},
                {"user", result.user.toJson()},
                {"message", "Registration successful"}
            });
        }
    );

    // POST /api/auth/staff (Admin-only: create Employee or Admin user)
    CROW_ROUTE(app, "/api/auth/staff").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAdmin(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string email = payload.value("email", "");
            std::string password = payload.value("password", "");
            std::string fullName = payload.value("fullName", "");
            std::string phone = payload.value("phone", "");
            std::string roleStr = payload.value("role", "employee");
            UserRole role = (roleStr == "admin") ? UserRole::Admin : UserRole::Employee;

            auto result = authService.registerUser(email, password, fullName, phone, role);
            if (!result.success) {
                return errorResponse(400, result.error);
            }

            auditRepo.log({0, ctx.auth->user.id(), "STAFF_CREATED", "user", result.user.id(),
                           "Created " + roleToString(role) + ": " + email, authNowIso()});

            return jsonResponse(201, json{
                {"user", result.user.toJson()},
                {"message", "Staff account created"}
            });
        }
    );

    // POST /api/auth/login
    CROW_ROUTE(app, "/api/auth/login").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            json payload;
            crow::response errRes;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string email = payload.value("email", "");
            std::string password = payload.value("password", "");

            auto result = authService.login(email, password);
            if (!result.success) {
                return errorResponse(401, result.error);
            }

            return jsonResponse(200, json{
                {"token", result.token},
                {"user", result.user.toJson()},
                {"message", "Login successful"}
            });
        }
    );

    // GET /api/auth/me
    CROW_ROUTE(app, "/api/auth/me").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            return jsonResponse(200, json{{"user", ctx.auth->user.toJson()}});
        }
    );

    // POST /api/auth/logout
    CROW_ROUTE(app, "/api/auth/logout").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto authHeader = req.get_header_value("Authorization");
            const std::string prefix = "Bearer ";
            if (authHeader.rfind(prefix, 0) == 0) {
                authService.logout(authHeader.substr(prefix.size()));
            }
            return jsonResponse(200, json{{"message", "Logged out"}});
        }
    );

    // GET /api/addresses
    CROW_ROUTE(app, "/api/addresses").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            auto addrs = addressRepo.findByCustomer(ctx.auth->user.id());
            json arr = json::array();
            for (const auto& a : addrs) arr.push_back(a.toJson());
            return jsonResponse(200, json{{"addresses", arr}});
        }
    );

    // POST /api/addresses
    CROW_ROUTE(app, "/api/addresses").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            Address addr;
            addr.customerId = ctx.auth->user.id();
            addr.label = payload.value("label", "Home");
            addr.street = payload.value("street", "");
            addr.city = payload.value("city", "");
            addr.state = payload.value("state", "");
            addr.postalCode = payload.value("postalCode", "");
            addr.phone = payload.value("phone", ctx.auth->user.phone);
            addr.isDefault = payload.value("isDefault", true);

            if (addr.street.empty() || addr.city.empty() || addr.state.empty() || addr.postalCode.empty()) {
                return errorResponse(400, "Street, city, state, and postal code are required");
            }

            addr.id = addressRepo.create(addr);
            return jsonResponse(201, json{{"address", addr.toJson()}, {"message", "Address saved"}});
        }
    );

    // DELETE /api/addresses/<int>
    CROW_ROUTE(app, "/api/addresses/<int>").methods(crow::HTTPMethod::Delete)(
        [&](const crow::request& req, int addressId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            if (!addressRepo.remove(addressId, ctx.auth->user.id())) {
                return errorResponse(404, "Address not found");
            }
            return jsonResponse(200, json{{"message", "Address deleted"}});
        }
    );

    // GET /api/users (Admin only)
    CROW_ROUTE(app, "/api/users").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAdmin(ctx, errRes)) return errRes;

            json arr = json::array();
            for (const auto& u : userService.listUsers()) {
                arr.push_back(u.toJson());
            }
            return jsonResponse(200, json{{"users", arr}});
        }
    );

    // GET /api/audit-logs (Admin only)
    CROW_ROUTE(app, "/api/audit-logs").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAdmin(ctx, errRes)) return errRes;

            auto logs = auditRepo.findRecent(50);
            json arr = json::array();
            for (const auto& l : logs) arr.push_back(l.toJson());
            return jsonResponse(200, json{{"logs", arr}});
        }
    );
}
