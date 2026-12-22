#pragma once
#include "product.h"
#include "repositories/repository_interfaces.h"
#include "dsa/hash_table.h"
#include <mutex>
#include <optional>
#include <string>
#include <vector>

class ProductService {
private:
    IProductRepository& productRepo;
    HashTable<int, Product> productCache; // O(1) product lookup cache
    mutable std::mutex cacheMutex;

    static std::string currentTimeIso();

public:
    explicit ProductService(IProductRepository& repo);

    std::vector<Product> listAvailableProducts();
    std::vector<Product> listHealthcareProducts();
    std::optional<Product> getProduct(int id);
    int createProduct(const Product& product);
    int createProduct(const std::string& name, const std::string& brand,
                      ProductCategory category, const std::string& manufacturer,
                      const std::string& strength, const std::string& dosageForm,
                      bool prescriptionRequired, const std::string& description,
                      const std::string& imageUrl,
                      const std::string& whereToUse = "",
                      const std::string& howWhenToUse = "",
                      const std::string& safeAgeGroup = "",
                      const std::string& restrictedAgeGroup = "",
                      const std::string& restrictionLevel = "",
                      const std::string& suitableFor = "",
                      const std::string& contraindications = "",
                      const std::string& pregnancyCategory = "",
                      const std::string& lactationSafety = "",
                      const std::string& renalImpairment = "",
                      const std::string& hepaticImpairment = "",
                      const std::string& drugInteractions = "",
                      const std::string& sideEffects = "",
                      const std::string& storageInstructions = "");
    bool archiveProduct(int id);
    bool unarchiveProduct(int id);
    bool updateProduct(int id, const std::string& name, const std::string& brand,
                       const std::string& manufacturer, const std::string& strength,
                       const std::string& dosageForm, bool prescriptionRequired,
                       const std::string& description, const std::string& imageUrl);
};
