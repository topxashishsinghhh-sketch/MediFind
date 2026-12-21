#include <iostream>
#include <string>
#include "password_hasher.h"

int main() {
    std::string password = "Cust@123!";
    std::string hash = PasswordHasher::hash(password);
    std::cout << "Hash: " << hash << std::endl;
    
    bool verify = PasswordHasher::verify(password, hash);
    std::cout << "Verify new: " << (verify ? "true" : "false") << std::endl;
    
    // Test with stored hash from CSV
    std::string storedHash = "5f97b24b72049630870f0720fc0f24a5:10000:c7efb232ad73c717";
    bool verify2 = PasswordHasher::verify("Cust@123!", storedHash);
    std::cout << "Verify stored: " << (verify2 ? "true" : "false") << std::endl;
    
    return 0;
}