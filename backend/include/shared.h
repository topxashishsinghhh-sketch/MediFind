#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct CartItem {
    int productId = 0;
    int quantity = 0;
};

struct Cart {
    int customerId = 0;
    std::vector<CartItem> items;
};

struct Address {
    int id = 0;
    int customerId = 0;
    std::string label;           // Home, Office, etc.
    std::string street;
    std::string city;
    std::string state;
    std::string postalCode;
    std::string phone;
    bool isDefault = false;

    json toJson() const {
        return json{
            {"id", id},
            {"customerId", customerId},
            {"label", label},
            {"street", street},
            {"city", city},
            {"state", state},
            {"postalCode", postalCode},
            {"phone", phone},
            {"isDefault", isDefault}
        };
    }
};

struct PrescriptionItem {
    int id = 0;
    int prescriptionId = 0;
    int productId = 0;
    int dosePerIntake = 1;
    int intakesPerDay = 1;
    int maxDays = 7;

    json toJson() const {
        return json{
            {"id", id},
            {"prescriptionId", prescriptionId},
            {"productId", productId},
            {"dosePerIntake", dosePerIntake},
            {"intakesPerDay", intakesPerDay},
            {"maxDays", maxDays}
        };
    }
};

struct Prescription {
    int id = 0;
    int customerId = 0;
    int orderId = 0;
    std::string doctorName;
    std::string notes;
    std::string filePath;
    std::string fileName;
    std::string mimeType;
    std::string fileData; // base64-encoded medical file stored in SQLite
    bool consentGiven = false;
    std::string consentTimestamp;
    std::string status = "pending"; // pending, approved, rejected
    int reviewerId = 0;
    std::string decisionReason;
    std::string createdAt;
    std::string reviewedAt;
    std::vector<PrescriptionItem> items;

    json toJson() const {
        json arr = json::array();
        for (const auto& it : items) arr.push_back(it.toJson());
        return json{
            {"id", id},
            {"customerId", customerId},
            {"orderId", orderId},
            {"doctorName", doctorName},
            {"notes", notes},
            {"filePath", filePath},
            {"fileName", fileName},
            {"mimeType", mimeType},
            {"hasFile", !fileData.empty()},
            {"consentGiven", consentGiven},
            {"consentTimestamp", consentTimestamp},
            {"status", status},
            {"reviewerId", reviewerId},
            {"decisionReason", decisionReason},
            {"createdAt", createdAt},
            {"reviewedAt", reviewedAt},
            {"items", arr}
        };
    }
};

struct Supplier {
    int id = 0;
    std::string name;
    std::string contactPerson;
    std::string phone;
    std::string email;
    std::string address;
};

struct Notification {
    int id = 0;
    int userId = 0;
    std::string title;
    std::string message;
    std::string type;
    bool isRead = false;
    std::string createdAt;
};

struct AuditLog {
    int id = 0;
    int userId = 0;
    std::string action;
    std::string entityType;
    int entityId = 0;
    std::string details;
    std::string createdAt;

    json toJson() const {
        return json{
            {"id", id},
            {"userId", userId},
            {"action", action},
            {"entityType", entityType},
            {"entityId", entityId},
            {"details", details},
            {"createdAt", createdAt}
        };
    }
};
