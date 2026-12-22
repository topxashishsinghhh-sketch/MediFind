#include "product_service.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

ProductService::ProductService(IProductRepository& repo) : productRepo(repo) {
    // Warm up O(1) HashTable cache
    for (const auto& p : productRepo.findAll()) {
        productCache.insert(p.id(), p);
    }
}

std::string ProductService::currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

std::vector<Product> ProductService::listAvailableProducts() {
    return productRepo.findByCategory(ProductCategory::Medicine);
}

std::vector<Product> ProductService::listHealthcareProducts() {
    return productRepo.findByCategory(ProductCategory::Healthcare);
}

std::optional<Product> ProductService::getProduct(int id) {
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto cached = productCache.search(id);
        if (cached.has_value()) return cached;
    }
    auto fromRepo = productRepo.findById(id);
    if (fromRepo.has_value()) {
        std::lock_guard<std::mutex> lock(cacheMutex);
        productCache.insert(id, fromRepo.value());
    }
    return fromRepo;
}

int ProductService::createProduct(const std::string& name, const std::string& brand,
                                  ProductCategory category, const std::string& manufacturer,
                                  const std::string& strength, const std::string& dosageForm,
                                  bool prescriptionRequired, const std::string& description,
                                  const std::string& imageUrl,
                                  const std::string& whereToUse,
                                  const std::string& howWhenToUse,
                                  const std::string& safeAgeGroup,
                                  const std::string& restrictedAgeGroup,
                                  const std::string& restrictionLevel,
                                  const std::string& suitableFor,
                                  const std::string& contraindications,
                                  const std::string& pregnancyCategory,
                                  const std::string& lactationSafety,
                                  const std::string& renalImpairment,
                                  const std::string& hepaticImpairment,
                                  const std::string& drugInteractions,
                                  const std::string& sideEffects,
                                  const std::string& storageInstructions) {
    if (name.empty() || brand.empty() || manufacturer.empty()) {
        return -1;
    }
    if (productRepo.existsByNameAndBrand(name, brand)) {
        return -2;
    }
    Product p;
    p.setId(0);
    p.name = name;
    p.brand = brand;
    p.category = category;
    p.manufacturer = manufacturer;
    p.strength = strength;
    p.dosageForm = dosageForm;
    p.prescriptionRequired = prescriptionRequired;
    p.description = description;
    p.imageUrl = imageUrl;
    p.whereToUse = whereToUse;
    p.howWhenToUse = howWhenToUse;
    p.safeAgeGroup = safeAgeGroup;
    p.restrictedAgeGroup = restrictedAgeGroup;
    p.restrictionLevel = restrictionLevel.empty() ? (prescriptionRequired ? "rx" : "otc") : restrictionLevel;
    
    // New beneficiary information fields
    p.suitableFor = suitableFor;
    p.contraindications = contraindications;
    p.pregnancyCategory = pregnancyCategory;
    p.lactationSafety = lactationSafety;
    p.renalImpairment = renalImpairment;
    p.hepaticImpairment = hepaticImpairment;
    p.drugInteractions = drugInteractions;
    p.sideEffects = sideEffects;
    p.storageInstructions = storageInstructions;
    
    p.isArchived = false;
    p.createdAt = currentTimeIso();

    int id = productRepo.create(p);
    p.setId(id);
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        productCache.insert(id, p);
    }
    return id;
}

int ProductService::createProduct(const Product& product) {
    if (product.name.empty() || product.brand.empty() || product.manufacturer.empty()) {
        return -1;
    }
    if (productRepo.existsByNameAndBrand(product.name, product.brand)) {
        return -2;
    }
    Product p = product;
    p.setId(0);
    p.isArchived = false;
    p.createdAt = currentTimeIso();
    if (p.restrictionLevel.empty()) {
        p.restrictionLevel = p.prescriptionRequired ? "rx" : "otc";
    }

    int id = productRepo.create(p);
    p.setId(id);
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        productCache.insert(id, p);
    }
    return id;
}

bool ProductService::archiveProduct(int id) {
    auto opt = productRepo.findById(id);
    if (!opt.has_value()) return false;
    Product p = opt.value();
    p.isArchived = true;
    if (!productRepo.update(id, p)) return false;
    std::lock_guard<std::mutex> lock(cacheMutex);
    productCache.insert(id, p);
    return true;
}

bool ProductService::unarchiveProduct(int id) {
    auto opt = productRepo.findById(id);
    if (!opt.has_value()) return false;
    Product p = opt.value();
    p.isArchived = false;
    if (!productRepo.update(id, p)) return false;
    std::lock_guard<std::mutex> lock(cacheMutex);
    productCache.insert(id, p);
    return true;
}

bool ProductService::updateProduct(int id, const std::string& name, const std::string& brand,
                                   const std::string& manufacturer, const std::string& strength,
                                   const std::string& dosageForm, bool prescriptionRequired,
                                   const std::string& description, const std::string& imageUrl) {
    auto opt = productRepo.findById(id);
    if (!opt.has_value()) return false;
    Product p = opt.value();
    p.name = name;
    p.brand = brand;
    p.manufacturer = manufacturer;
    p.strength = strength;
    p.dosageForm = dosageForm;
    p.prescriptionRequired = prescriptionRequired;
    p.description = description;
    p.imageUrl = imageUrl;
    if (!productRepo.update(id, p)) return false;
    std::lock_guard<std::mutex> lock(cacheMutex);
    productCache.insert(id, p);
    return true;
}
