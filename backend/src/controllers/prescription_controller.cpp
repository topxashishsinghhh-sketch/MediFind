#include "app_types.h"
#include "prescription_service.h"
#include <vector>

void setupPrescriptionRoutes(MediFindApp& app, PrescriptionService& rxService) {

    // GET /api/prescriptions (Customer sees own; Staff/Admin sees all or ?status=pending)
    CROW_ROUTE(app, "/api/prescriptions").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            const User& caller = ctx.auth->user;
            std::vector<Prescription> list;
            if (caller.role == UserRole::Employee || caller.role == UserRole::Admin) {
                std::string statusFilter;
                if (auto s = req.url_params.get("status")) statusFilter = s;
                list = rxService.listAll(statusFilter);
            } else {
                list = rxService.listForCustomer(caller.id());
            }

            json arr = json::array();
            for (const auto& rx : list) arr.push_back(rx.toJson());
            return jsonResponse(200, json{{"prescriptions", arr}});
        }
    );

    // POST /api/prescriptions (Authenticated customer submits consensual prescription)
    CROW_ROUTE(app, "/api/prescriptions").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string doctorName = payload.value("doctorName", "");
            std::string notes = payload.value("notes", "");
            std::string filePath = payload.value("filePath", "");
            bool consentGiven = payload.value("consentGiven", false);

            std::vector<PrescriptionItem> items;
            if (payload.contains("items") && payload["items"].is_array()) {
                for (const auto& it : payload["items"]) {
                    if (!it.is_object()) continue;
                    PrescriptionItem pi;
                    pi.productId = it.value("productId", 0);
                    pi.dosePerIntake = it.value("dosePerIntake", 1);
                    pi.intakesPerDay = it.value("intakesPerDay", 1);
                    pi.maxDays = it.value("maxDays", 7);
                    items.push_back(pi);
                }
            }

            std::string err;
            int id = rxService.submitPrescription(
                ctx.auth->user.id(), doctorName, notes, filePath, consentGiven, items, err);
            if (id < 0) {
                return errorResponse(400, err);
            }

            auto created = rxService.getPrescription(id);
            return jsonResponse(201, json{
                {"id", id},
                {"prescription", created.has_value() ? created->toJson() : json{}},
                {"message", "Prescription submitted for pharmacist verification"}
            });
        }
    );

    // POST /api/prescriptions/<int>/review (Staff/Admin approves or rejects)
    CROW_ROUTE(app, "/api/prescriptions/<int>/review").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int rxId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireStaff(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            std::string decision = payload.value("status", "");
            if (decision != "approved" && decision != "rejected") {
                return errorResponse(400, "Status must be 'approved' or 'rejected'");
            }
            std::string reason = payload.value("decisionReason", "");

            if (!rxService.reviewPrescription(rxId, decision == "approved", ctx.auth->user.id(), reason)) {
                return errorResponse(404, "Prescription not found");
            }
            return jsonResponse(200, json{{"message", "Prescription " + decision}});
        }
    );

    // POST /api/prescriptions/<int>/calculate-supply (Owner calculates 1d/2d/7d quantity)
    CROW_ROUTE(app, "/api/prescriptions/<int>/calculate-supply").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, int rxId) {
            auto& ctx = app.get_context<AuthMiddleware>(req);
            crow::response errRes;
            if (!requireAuthenticated(ctx, errRes)) return errRes;

            json payload;
            if (!parseJsonBody(req, payload, errRes)) return errRes;

            int productId = payload.value("productId", 0);
            int days = payload.value("days", 1);

            auto res = rxService.calculateSupply(rxId, ctx.auth->user.id(), productId, days);
            if (!res.success) {
                return errorResponse(400, res.error);
            }
            return jsonResponse(200, res.toJson());
        }
    );
}
