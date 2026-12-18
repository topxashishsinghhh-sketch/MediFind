#include "prescription_service.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

PrescriptionService::PrescriptionService(IPrescriptionRepository& rxR,
                                         IProductRepository& prodR,
                                         InventoryService& invSvc,
                                         IAuditRepository* audR)
    : rxRepo(rxR), productRepo(prodR), inventoryService(invSvc), auditRepo(audR) {}

std::string PrescriptionService::currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

void PrescriptionService::recordAudit(int userId, const std::string& action, int rxId, const std::string& details) {
    if (!auditRepo) return;
    AuditLog entry;
    entry.userId = userId;
    entry.action = action;
    entry.entityType = "prescription";
    entry.entityId = rxId;
    entry.details = details;
    entry.createdAt = currentTimeIso();
    auditRepo->log(entry);
}

int PrescriptionService::submitPrescription(int customerId, const std::string& doctorName,
                                            const std::string& notes, const std::string& filePath,
                                            bool consentGiven, const std::vector<PrescriptionItem>& items,
                                            std::string& outError,
                                            const std::string& fileName,
                                            const std::string& mimeType,
                                            const std::string& fileData) {
    if (!consentGiven) {
        outError = "Explicit patient consent is required to store and process a prescription.";
        return -1;
    }
    if (doctorName.empty()) {
        outError = "Prescribing doctor name is required.";
        return -2;
    }
    if (items.empty()) {
        outError = "At least one prescribed medication schedule is required.";
        return -3;
    }

    for (const auto& it : items) {
        if (it.productId <= 0 || it.dosePerIntake <= 0 || it.intakesPerDay <= 0 || it.maxDays <= 0) {
            outError = "Invalid dosage schedule values.";
            return -4;
        }
        auto prodOpt = productRepo.findById(it.productId);
        if (!prodOpt.has_value() || prodOpt->isArchived) {
            outError = "Prescribed product not found.";
            return -5;
        }
    }

    Prescription rx;
    rx.customerId = customerId;
    rx.doctorName = doctorName;
    rx.notes = notes;
    rx.filePath = !fileName.empty() ? fileName : filePath;
    rx.fileName = fileName;
    rx.mimeType = mimeType;
    rx.fileData = fileData;
    rx.consentGiven = true;
    rx.consentTimestamp = currentTimeIso();
    rx.status = "pending";
    rx.createdAt = rx.consentTimestamp;
    rx.items = items;

    int id = rxRepo.create(rx);
    recordAudit(customerId, "PRESCRIPTION_SUBMITTED", id,
                "Consent recorded; " + std::to_string(items.size()) + " prescribed item(s)");
    return id;
}

std::optional<Prescription> PrescriptionService::getPrescription(int id) {
    return rxRepo.findById(id);
}

std::vector<Prescription> PrescriptionService::listForCustomer(int customerId) {
    return rxRepo.findByCustomer(customerId);
}

std::vector<Prescription> PrescriptionService::listAll(const std::string& statusFilter) {
    return rxRepo.findAll(statusFilter);
}

bool PrescriptionService::reviewPrescription(int id, bool approve, int reviewerId, const std::string& reason) {
    auto opt = rxRepo.findById(id);
    if (!opt.has_value()) return false;
    std::string newStatus = approve ? "approved" : "rejected";
    bool ok = rxRepo.updateReview(id, newStatus, reviewerId, reason, currentTimeIso());
    if (ok) {
        recordAudit(reviewerId, approve ? "PRESCRIPTION_APPROVED" : "PRESCRIPTION_REJECTED",
                    id, reason.empty() ? newStatus : reason);
    }
    return ok;
}

SupplyCalculationResult PrescriptionService::calculateSupply(int prescriptionId, int callerUserId,
                                                             int productId, int days) {
    SupplyCalculationResult res;
    res.prescriptionId = prescriptionId;
    res.productId = productId;
    res.days = days;

    if (days <= 0) {
        res.error = "Requested supply duration must be at least 1 day.";
        return res;
    }

    auto rxOpt = rxRepo.findById(prescriptionId);
    if (!rxOpt.has_value()) {
        res.error = "Prescription not found.";
        return res;
    }

    const Prescription& rx = rxOpt.value();
    if (rx.customerId != callerUserId) {
        res.error = "Access denied: prescription belongs to another patient.";
        return res;
    }
    if (!rx.consentGiven) {
        res.error = "Patient consent is required before calculating dosage supply.";
        return res;
    }
    if (rx.status != "approved") {
        res.error = "Prescription must be verified and approved by a pharmacist before calculating supply.";
        return res;
    }

    const PrescriptionItem* matched = nullptr;
    for (const auto& it : rx.items) {
        if (it.productId == productId) {
            matched = &it;
            break;
        }
    }

    if (!matched) {
        res.error = "This medication is not listed on the selected prescription. Cross-drug recommendations are not permitted.";
        return res;
    }

    if (days > matched->maxDays) {
        res.error = "Requested duration (" + std::to_string(days) + " days) exceeds prescription limit of " +
                    std::to_string(matched->maxDays) + " days.";
        return res;
    }

    auto prodOpt = productRepo.findById(productId);
    res.productName = prodOpt.has_value() ? prodOpt->name : ("Product #" + std::to_string(productId));
    res.dosePerIntake = matched->dosePerIntake;
    res.intakesPerDay = matched->intakesPerDay;
    res.maxDays = matched->maxDays;
    res.unitsNeeded = matched->dosePerIntake * matched->intakesPerDay * days;
    res.availableStock = inventoryService.getAvailableStock(productId);
    res.canFulfill = res.availableStock >= res.unitsNeeded;
    res.success = true;

    recordAudit(callerUserId, "PRESCRIPTION_SUPPLY_CALCULATED", prescriptionId,
                "product=" + std::to_string(productId) + " days=" + std::to_string(days) +
                " units=" + std::to_string(res.unitsNeeded));
    return res;
}
