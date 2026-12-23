#include <fstream>
#include <string>
#include <regex>
#include <vector>
#include <iostream>

int main() {
    std::ifstream infile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!infile) {
        std::cerr << "Cannot open input file" << std::endl;
        return 1;
    }
    
    std::string content((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());
    infile.close();
    
    // Fix createProduct calls with too many arguments
    // Pattern: ..., "rx", "", "", "", ""  -> remove last 4 args
    // Also: ..., "rx", "", "", "", ""  -> remove last 4 args
    // And: ..., "rx", "", "", ""  -> remove last 3 args
    
    std::regex pattern1(R"(,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))");
    std::string result = std::regex_replace(content, std::regex(R"(,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), ")");
    
    std::regex pattern2(R"(,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))");
    result = std::regex_replace(result, std::regex(R"(,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), ")");
    
    std::regex pattern3(R"(,\s*""\s*,\s*""\s*,\s*""\s*\))");
    result = std::regex_replace(result, std::regex(R"(,\s*""\s*,\s*""\s*,\s*""\s*\))"), ")");
    
    std::ofstream outfile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!outfile) {
        std::cerr << "Cannot open output file" << std::endl;
        return 1;
    }
    outfile << result;
    outfile.close();
    
    std::cout << "Fixed main.cpp" << std::endl;
    return 0;
}