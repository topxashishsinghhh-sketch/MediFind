#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <algorithm>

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
        // Trim leading
        size_t start = arg.find_first_not_of(" \t\r\n");
        if (start != std::string::npos) {
            arg = arg.substr(start);
        } else {
            arg = "";
        }
        // Trim trailing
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
    
    // Find all createProduct calls and fix them
    std::string result;
    size_t pos = 0;
    
    while (pos < content.size()) {
        size_t found = content.find("productService.createProduct(", pos);
        if (found == std::string::npos) {
            result += content.substr(pos);
            break;
        }
        
        // Copy everything before the call
        result += content.substr(pos, found - pos);
        
        // Find the matching closing parenthesis
        size_t callStart = found;
        int parenCount = 0;
        size_t i = found;
        for (; i < content.size(); i++) {
            if (content[i] == '(') parenCount++;
            else if (content[i] == ')') parenCount--;
            if (parenCount == 0) break;
        }
        
        if (i >= content.size()) {
            // Malformed, just copy rest
            result += content.substr(found);
            break;
        }
        
        size_t callEnd = i + 1; // Include the closing )
        std::string call = content.substr(callStart, callEnd - callStart);
        
        // Extract the arguments part (between parentheses)
        size_t firstParen = call.find('(');
        size_t lastParen = call.rfind(')');
        std::string argsStr = call.substr(firstParen + 1, lastParen - firstParen - 1);
        
        // Parse arguments
        std::vector<std::string> args = splitArgs(argsStr);
        
        // The function expects 23 arguments
        // If we have more, we need to remove the extra ones at the end
        // The extra ones are typically: duplicate restrictionLevel + empty strings
        if (args.size() > 23) {
            // Keep first 23 arguments
            args.resize(23);
            
            // Rebuild the call
            std::string newCall = "productService.createProduct(";
            for (size_t j = 0; j < args.size(); j++) {
                if (j > 0) newCall += ", ";
                newCall += args[j];
            }
            newCall += ")";
            result += newCall;
        } else {
            result += call;
        }
        
        pos = callEnd;
    }
    
    std::ofstream outfile("C:/Users/AV/MediFind/backend/src/main.cpp");
    if (!outfile) {
        std::cerr << "Cannot open output file" << std::endl;
        return 1;
    }
    outfile << result;
    outfile.close();
    
    std::cout << "Fixed main.cpp - processed createProduct calls" << std::endl;
    return 0;
}