#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>

// Properly parse C++ function call arguments, handling strings, comments, and nested parens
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
        
        // Handle comment start/end
        if (!inString && !inBlockComment && c == '/' && next == '/') {
            inLineComment = true;
            i++; // skip next /
            continue;
        }
        if (!inString && !inLineComment && c == '/' && next == '*') {
            inBlockComment = true;
            i++; // skip next *
            continue;
        }
        if (inBlockComment && c == '*' && next == '/') {
            inBlockComment = false;
            i++; // skip next /
            continue;
        }
        if (inLineComment && c == '\n') {
            inLineComment = false;
            // Keep the newline as it might be significant for formatting
            current += c;
            continue;
        }
        
        // Skip comment content
        if (inLineComment || inBlockComment) {
            continue;
        }
        
        // Handle string literals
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
    
    // Trim whitespace from each argument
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
        } else {
            arg = "";
        }
    }
    
    // Remove empty arguments (from comments that were on their own lines)
    std::vector<std::string> filtered;
    for (const auto& arg : args) {
        if (!arg.empty()) {
            filtered.push_back(arg);
        }
    }
    
    return filtered;
}

std::string joinArgs(const std::vector<std::string>& args) {
    std::string result;
    for (size_t i = 0; i < args.size(); i++) {
        if (i > 0) result += ", ";
        result += args[i];
    }
    return result;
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
    int callCount = 0;
    
    while (pos < content.size()) {
        size_t found = content.find("productService.createProduct(", pos);
        if (found == std::string::npos) {
            result += content.substr(pos);
            break;
        }
        
        // Copy everything before the call
        result += content.substr(pos, found - pos);
        
        // Find the first opening parenthesis
        size_t firstOpenParen = content.find('(', found);
        if (firstOpenParen == std::string::npos) {
            result += content.substr(found);
            break;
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
            result += content.substr(found);
            break;
        }
        
        size_t callEnd = i + 1;
        std::string call = content.substr(found, callEnd - found);
        
        // Extract the arguments part
        size_t callFirstParen = call.find('(');
        size_t callLastParen = call.rfind(')');
        std::string argsStr = call.substr(callFirstParen + 1, callLastParen - callFirstParen - 1);
        
        // Parse arguments
        std::vector<std::string> args = parseArguments(argsStr);
        
        // The function expects 23 arguments
        if (args.size() > 23) {
            std::cout << "Call " << callCount << ": has " << args.size() << " args, truncating to 23" << std::endl;
            args.resize(23);
            
            // Rebuild the call
            std::string newCall = "productService.createProduct(";
            newCall += joinArgs(args);
            newCall += ")";
            result += newCall;
        } else if (args.size() < 23) {
            std::cout << "Call " << callCount << ": has only " << args.size() << " args (expected 23)" << std::endl;
            result += call;
        } else {
            result += call;
        }
        
        callCount++;
        pos = callEnd;
    }
    
    std::cout << "Total calls processed: " << callCount << std::endl;
    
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