#pragma once
#include "product.h"
#include "repositories/repository_interfaces.h"
#include <vector>

class MedicineService {
private:
    IProductRepository& productRepo;

public:
    explicit MedicineService(IProductRepository& repo);

    std::vector<Product> listPrescriptionRequired();
    std::vector<Product> listOverTheCounter();
    bool isPrescriptionRequired(int productId);
    bool isMedicine(int productId);
};
