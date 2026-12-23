#include <fstream>
#include <string>
#include <regex>
#include <vector>
#include <iostream>
#include <sstream>

int main() {
    std::ifstream infile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!infile) {
        std::cerr << "Cannot open input file" << std::endl;
        return 1;
    }
    
    std::string content((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());
    infile.close();
    
    // The createProduct function takes 23 parameters
    // But the calls have 24-28 arguments - the last 4-5 are extra (duplicate restrictionLevel + empty strings)
    // Let's fix by removing the last 4 arguments from each createProduct call
    
    // Pattern 1: ..., "rx", "", "", "", ""  )  -> remove last 4
    content = std::regex_replace(content, 
        std::regex(R"(,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), 
        ")");
    
    // Pattern 2: ..., "otc", "", "", "", ""  )  -> remove last 4
    content = std::regex_replace(content, 
        std::regex(R"(,\s*"otc"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), 
        ")");
    
    // Pattern 3: ..., "", "", "", ""  )  -> remove last 4
    content = std::regex_replace(content, 
        std::regex(R"(,\s*""\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), 
        ")");
    
    // Pattern 4: ..., "rx", "", "", ""  )  -> remove last 3 (for calls that only have 3 extra)
    content = std::regex_replace(content, 
        std::regex(R"(,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), 
        ")");
    
    // Pattern 5: ..., "otc", "", "", ""  )  -> remove last 3
    content = std::regex_replace(content, 
        std::regex(R"(,\s*"otc"\s*,\s*""\s*,\s*""\s*,\s*""\s*\))"), 
        ")");
    
    // Pattern 6: ..., "", "", ""  )  -> remove last 3
    content = std::regex_replace(content, 
        std::regex(R"(,\s*""\s*,\s*""\s*,\s*""\s*\))"), 
        ")");
    
    // More aggressive: Remove last 4 arguments from any createProduct call that has too many
    // We need a more precise approach - find each createProduct call and count args
    
    // Let's do a line-by-line fix for the specific problem calls
    std::vector<std::string> lines;
    std::string line;
    std::istringstream iss(content);
    while (std::getline(iss, line)) {
        lines.push_back(line);
    }
    
    // Join back and do another pass
    content = "";
    for (size_t i = 0; i < lines.size(); i++) {
        content += lines[i];
        if (i + 1 < lines.size()) content += "\n";
    }
    
    // One more aggressive pass - handle cases where there are 4+ extra args at end
    // Match: createProduct( ... , "rx", "", "", "", "" )  - remove the last 4 comma-args
    content = std::regex_replace(content, 
        std::regex(R"((,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*"")\s*\))"), 
        ")");
    content = std::regex_replace(content, 
        std::regex(R"((,\s*"otc"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*"")\s*\))"), 
        ")");
    content = std::regex_replace(content, 
        std::regex(R"((,\s*""\s*,\s*""\s*,\s*""\s*,\s*"")\s*\))"), 
        ")");
    
    // Now handle the case where there are exactly 4 args extra (like "rx", "", "", "")
    content = std::regex_replace(content, 
        std::regex(R"((,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*"")\s*\))"), 
        ")");
    content = std::regex_replace(content, 
        std::regex(R"((,\s*"otc"\s*,\s*""\s*,\s*""\s*,\s*"")\s*\))"), 
        ")");
    content = std::regex_replace(content, 
        std::regex(R"((,\s*""\s*,\s*""\s*,\s*"")\s*\))"), 
        ")");
    
    std::ofstream outfile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!outfile) {
        std::cerr << "Cannot open output file" << std::endl;
        return 1;
    }
    outfile << content;
    outfile.close();
    
    std::cout << "Fixed main.cpp" << std::endl;
    return 0;
}