#include "medicine_service.h"

MedicineService::MedicineService(IProductRepository& repo) : productRepo(repo) {}

std::vector<Product> MedicineService::listPrescriptionRequired() {
    std::vector<Product> result;
    for (auto& p : productRepo.findByCategory(ProductCategory::Medicine)) {
        if (p.prescriptionRequired && !p.isArchived) {
            result.push_back(p);
        }
    }
    return result;
}

std::vector<Product> MedicineService::listOverTheCounter() {
    std::vector<Product> result;
    for (auto& p : productRepo.findByCategory(ProductCategory::Medicine)) {
        if (!p.prescriptionRequired && !p.isArchived) {
            result.push_back(p);
        }
    }
    return result;
}

bool MedicineService::isPrescriptionRequired(int productId) {
    auto opt = productRepo.findById(productId);
    return opt.has_value() && opt.value().prescriptionRequired;
}

bool MedicineService::isMedicine(int productId) {
    auto opt = productRepo.findById(productId);
    return opt.has_value() && opt.value().category == ProductCategory::Medicine;
}
