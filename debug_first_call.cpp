#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

std::vector<std::string> splitArgsSimple(const std::string& argsStr) {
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
        } else {
            arg = "";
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
    
    // Find first createProduct call
    size_t found = content.find("productService.createProduct(");
    if (found == std::string::npos) {
        std::cerr << "No createProduct call found" << std::endl;
        return 1;
    }
    
    // Find the first opening parenthesis
    size_t firstOpenParen = content.find('(', found);
    if (firstOpenParen == std::string::npos) {
        std::cerr << "No opening parenthesis" << std::endl;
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
        std::cerr << "No matching parenthesis" << std::endl;
        return 1;
    }
    
    size_t callEnd = i + 1;
    std::string call = content.substr(found, callEnd - found);
    
    std::cout << "Full call length: " << call.size() << std::endl;
    std::cout << "Full call:\n" << call << std::endl;
    
    // Extract the arguments part
    size_t callFirstParen = call.find('(');
    size_t callLastParen = call.rfind(')');
    std::string argsStr = call.substr(callFirstParen + 1, callLastParen - callFirstParen - 1);
    
    std::cout << "\nArgs string length: " << argsStr.size() << std::endl;
    std::cout << "Args string:\n" << argsStr << std::endl;
    
    // Parse arguments
    std::vector<std::string> args = splitArgsSimple(argsStr);
    
    std::cout << "\nNumber of args parsed: " << args.size() << std::endl;
    for (size_t j = 0; j < args.size(); j++) {
        std::cout << "Arg " << j << ": [" << args[j] << "]" << std::endl;
    }
    
    return 0;
}