#pragma once
#include "shared.h"
#include "inventory_service.h"
#include "repositories/repository_interfaces.h"
#include <optional>
#include <string>
#include <vector>

struct SupplyCalculationResult {
    bool success = false;
    int prescriptionId = 0;
    int productId = 0;
    std::string productName;
    int days = 0;
    int dosePerIntake = 0;
    int intakesPerDay = 0;
    int maxDays = 0;
    int unitsNeeded = 0;
    int availableStock = 0;
    bool canFulfill = false;
    std::string error;

    json toJson() const {
        return json{
            {"prescriptionId", prescriptionId},
            {"productId", productId},
            {"productName", productName},
            {"days", days},
            {"dosePerIntake", dosePerIntake},
            {"intakesPerDay", intakesPerDay},
            {"maxDays", maxDays},
            {"unitsNeeded", unitsNeeded},
            {"availableStock", availableStock},
            {"canFulfill", canFulfill}
        };
    }
};

class PrescriptionService {
private:
    IPrescriptionRepository& rxRepo;
    IProductRepository& productRepo;
    InventoryService& inventoryService;
    IAuditRepository* auditRepo;

    static std::string currentTimeIso();
    void recordAudit(int userId, const std::string& action, int rxId, const std::string& details);

public:
    PrescriptionService(IPrescriptionRepository& rxR,
                        IProductRepository& prodR,
                        InventoryService& invSvc,
                        IAuditRepository* audR = nullptr);

    int submitPrescription(int customerId, const std::string& doctorName,
                           const std::string& notes, const std::string& filePath,
                           bool consentGiven, const std::vector<PrescriptionItem>& items,
                           std::string& outError,
                           const std::string& fileName = "",
                           const std::string& mimeType = "",
                           const std::string& fileData = "");

    std::optional<Prescription> getPrescription(int id);
    std::vector<Prescription> listForCustomer(int customerId);
    std::vector<Prescription> listAll(const std::string& statusFilter = "");

    bool reviewPrescription(int id, bool approve, int reviewerId, const std::string& reason);

    // Deterministic supply calculation strictly bound to an approved, consensual prescription.
    // Never substitutes or recommends unprescribed medicines.
    SupplyCalculationResult calculateSupply(int prescriptionId, int callerUserId,
                                            int productId, int days);
};
