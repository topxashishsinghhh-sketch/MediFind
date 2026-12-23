#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

std::vector<std::string> parseArguments(const std::string& argsStr) {
    std::vector<std::string> args;
    std::string current;
    int parenDepth = 0;
    bool inString = false;
    char stringChar = 0;
    bool inLineComment = false;
    bool inBlockComment = false;
    
    for (size_t i = 0; i < argsStr.size(); i++) {
        char c = argsStr[i];
        char next = (i + 1 < argsStr.size()) ? argsStr[i + 1] : 0;
        
        if (!inString && !inBlockComment && c == '/' && next == '/') {
            inLineComment = true;
            i++;
            continue;
        }
        if (!inString && !inLineComment && c == '/' && next == '*') {
            inBlockComment = true;
            i++;
            continue;
        }
        if (inBlockComment && c == '*' && next == '/') {
            inBlockComment = false;
            i++;
            continue;
        }
        if (inLineComment && c == '\n') {
            inLineComment = false;
            current += c;
            continue;
        }
        
        if (inLineComment || inBlockComment) {
            continue;
        }
        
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
    
    std::vector<std::string> filtered;
    for (const auto& arg : args) {
        if (!arg.empty()) {
            filtered.push_back(arg);
        }
    }
    
    return filtered;
}

int main() {
    std::ifstream infile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!infile) {
        std::cerr << "Cannot open input file" << std::endl;
        return 1;
    }
    
    std::string content((std::istreambuf_iterator<char>(infile)), std::istreambuf_iterator<char>());
    infile.close();
    
    // Find the Paracetamol createProduct call
    size_t searchPos = content.find("Paracetamol 500mg");
    if (searchPos == std::string::npos) {
        std::cerr << "Paracetamol not found" << std::endl;
        return 1;
    }
    size_t callStart = content.rfind("productService.createProduct(", searchPos);
    if (callStart == std::string::npos) {
        std::cerr << "createProduct call not found before Paracetamol" << std::endl;
        return 1;
    }
    size_t found = callStart;
    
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
    
    // Extract the arguments part
    size_t callFirstParen = call.find('(');
    size_t callLastParen = call.rfind(')');
    std::string argsStr = call.substr(callFirstParen + 1, callLastParen - callFirstParen - 1);
    
    std::cout << "Args string (first 500 chars):\n" << argsStr.substr(0, 500) << "\n\n";
    std::cout << "Args string (last 500 chars):\n" << argsStr.substr(argsStr.size() - 500) << "\n\n";
    
    // Parse arguments
    std::vector<std::string> args = parseArguments(argsStr);
    
    std::cout << "Number of args parsed: " << args.size() << std::endl;
    for (size_t j = 0; j < args.size(); j++) {
        std::cout << "Arg " << j << ": [" << args[j] << "]" << std::endl;
    }
    
    return 0;
}