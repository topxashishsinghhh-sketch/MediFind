#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

std::vector<std::string> splitArgs(const std::string& argsStr) {
    std::vector<std::string> args;
    std::string current;
    int parenDepth = 0;
    bool inString = false;
    char stringChar = 0;
    
    for (size_t i = 0; i < argsStr.size(); i++) {
        char c = argsStr[i];
        
        if (!inString && (c == '"' || c == '\'')) {
            inString = true;
            stringChar = c;
            current += c;
        } else if (inString && c == stringChar) {
            // Check for escaped quote
            if (i + 1 < argsStr.size() && argsStr[i + 1] == stringChar) {
                current += c;
                current += argsStr[i + 1];
                i++;
            } else {
                inString = false;
                current += c;
            }
        } else if (!inString && c == '(') {
            parenDepth++;
            current += c;
        } else if (!inString && c == ')') {
            parenDepth--;
            current += c;
        } else if (!inString && c == ',' && parenDepth == 0) {
            args.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    if (!current.empty()) {
        args.push_back(current);
    }
    
    // Trim whitespace
    for (auto& arg : args) {
        size_t start = arg.find_first_not_of(" \t\r\n");
        if (start != std::string::npos) {
            arg = arg.substr(start);
        } else {
            arg = "";
        }
        size_t end = arg.find_last_not_of(" \t\r\n");
        if (end != std::string::npos) {
            arg = arg.substr(0, end + 1);
        }
    }
    return args;
}

int main() {
    std::ifstream infile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!infile) {
        std::cerr << "Cannot open input file" << std::endl;
        return 1;
    }
    
    std::string content((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());
    infile.close();
    
    // Find the Paracetamol createProduct call (around line 462)
    size_t searchPos = content.find("Paracetamol 500mg");
    if (searchPos == std::string::npos) {
        std::cerr << "Paracetamol not found" << std::endl;
        return 1;
    }
    // Go back to find the createProduct call
    size_t callStart = content.rfind("productService.createProduct(", searchPos);
    if (callStart == std::string::npos) {
        std::cerr << "createProduct call not found before Paracetamol" << std::endl;
        return 1;
    }
    size_t found = callStart;
    std::cout << "Found at position: " << found << std::endl;
    std::cout << "Context: " << content.substr(found > 50 ? found - 50 : 0, 100) << std::endl;
    
    // Find the first opening parenthesis after "createProduct"
    size_t firstOpenParen = content.find('(', found);
    if (firstOpenParen == std::string::npos) {
        std::cerr << "No opening parenthesis found after createProduct" << std::endl;
        return 1;
    }
    
    // Find the matching closing parenthesis
    int parenCount = 0;
    size_t i = firstOpenParen;
    for (; i < content.size(); i++) {
        char c = content[i];
        if (c == '(') parenCount++;
        else if (c == ')') parenCount--;
        if (parenCount == 0) break;
    }
    
    if (i >= content.size()) {
        std::cerr << "No matching parenthesis found, stopped at i=" << i << ", parenCount=" << parenCount << std::endl;
        return 1;
    }
    
    size_t callEnd = i + 1;
    std::string call = content.substr(found, callEnd - found);
    
    std::cout << "Call length: " << call.size() << std::endl;
    std::cout << "Call first 200: " << call.substr(0, 200) << std::endl;
    
    // Extract the arguments part
    size_t firstParen = call.find('(');
    size_t lastParen = call.rfind(')');
    std::cout << "firstParen: " << firstParen << ", lastParen: " << lastParen << std::endl;
    
    if (firstParen == std::string::npos || lastParen == std::string::npos || lastParen <= firstParen) {
        std::cerr << "Invalid paren positions" << std::endl;
        return 1;
    }
    
    std::string argsStr = call.substr(firstParen + 1, lastParen - firstParen - 1);
    
    std::cout << "Args string length: " << argsStr.size() << std::endl;
    std::cout << "First 200 chars of args: " << argsStr.substr(0, 200) << std::endl;
    std::cout << "Last 200 chars of args: " << argsStr.substr(argsStr.size() - 200) << std::endl;
    
    // Parse arguments
    std::vector<std::string> args = splitArgs(argsStr);
    
    std::cout << "Number of args parsed: " << args.size() << std::endl;
    for (size_t j = 0; j < args.size(); j++) {
        std::cout << "Arg " << j << ": [" << args[j] << "]" << std::endl;
    }
    
    return 0;
}