#include <iostream>
#include <cstdio>
int main() {
    std::fprintf(stderr, "DEBUG: main() started\n");
    std::cout << "hello from cout" << std::endl;
    std::fprintf(stderr, "DEBUG: about to return\n");
    return 0;
}
