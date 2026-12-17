#include "test_framework.h"

namespace test {
int tests_passed = 0;
int tests_failed = 0;
}

void HashTableInsertAndSearchInt();
void HashTableSearchMissing();
void HashTableUpdateExistingKey();
void HashTableRemove();
void HashTableRemoveMissing();
void HashTableStringKeys();
void HashTableRehash();
void HashTableEmpty();

void BSTInsertAndSearch();
void BSTSearchMissing();
void BSTFEFOOrder();
void BSTRemove();
void BSTEmpty();

void MinHeapInsertAndRemoveMin();
void MinHeapOrdering();
void MinHeapPeek();
void MinHeapEmpty();

void UserRepositoryCreateAndFind();
void UserRepositoryUpdate();
void UserRepositoryRemove();
void UserRepositoryFindAll();
void SqliteRepositoryCRUDAndConstraints();

void PasswordHasherRoundtrip();
void PasswordHasherWrongPassword();
void PasswordHasherDifferentSalts();
void AuthServiceSessionPersistence();
void InventoryServiceFEFOAllocation();
void InventoryServiceInsufficientStock();
void OrderServiceTransactionalFlowAndRollback();
void ExpiryServiceMinHeapAlerts();
void PrescriptionConsentAndSupplyCalculation();

int main() {
    std::cout << "MediFind Backend Test Suite" << std::endl;
    std::cout << "==========================" << std::endl;

    TEST_SUITE(HashTable);
    RUN_TEST(HashTableInsertAndSearchInt);
    RUN_TEST(HashTableSearchMissing);
    RUN_TEST(HashTableUpdateExistingKey);
    RUN_TEST(HashTableRemove);
    RUN_TEST(HashTableRemoveMissing);
    RUN_TEST(HashTableStringKeys);
    RUN_TEST(HashTableRehash);
    RUN_TEST(HashTableEmpty);

    TEST_SUITE(BST);
    RUN_TEST(BSTInsertAndSearch);
    RUN_TEST(BSTSearchMissing);
    RUN_TEST(BSTFEFOOrder);
    RUN_TEST(BSTRemove);
    RUN_TEST(BSTEmpty);

    TEST_SUITE(MinHeap);
    RUN_TEST(MinHeapInsertAndRemoveMin);
    RUN_TEST(MinHeapOrdering);
    RUN_TEST(MinHeapPeek);
    RUN_TEST(MinHeapEmpty);

    TEST_SUITE(Repositories);
    RUN_TEST(UserRepositoryCreateAndFind);
    RUN_TEST(UserRepositoryUpdate);
    RUN_TEST(UserRepositoryRemove);
    RUN_TEST(UserRepositoryFindAll);
    RUN_TEST(SqliteRepositoryCRUDAndConstraints);

    TEST_SUITE(Services);
    RUN_TEST(PasswordHasherRoundtrip);
    RUN_TEST(PasswordHasherWrongPassword);
    RUN_TEST(PasswordHasherDifferentSalts);
    RUN_TEST(AuthServiceSessionPersistence);
    RUN_TEST(InventoryServiceFEFOAllocation);
    RUN_TEST(InventoryServiceInsufficientStock);
    RUN_TEST(OrderServiceTransactionalFlowAndRollback);
    RUN_TEST(ExpiryServiceMinHeapAlerts);
    RUN_TEST(PrescriptionConsentAndSupplyCalculation);

    test::printSummary();
    return test::tests_failed == 0 ? 0 : 1;
}
