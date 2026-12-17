#pragma once
#include <iostream>
#include <stdexcept>
#include <string>
#include <sstream>

namespace test {

extern int tests_passed;
extern int tests_failed;

inline void fail(const std::string& msg) {
    throw std::runtime_error(msg);
}

#define ASSERT(cond) do { if (!(cond)) { std::ostringstream os; os << "Assertion failed at line " << __LINE__ << ": " #cond; test::fail(os.str()); } } while(0)

#define ASSERT_EQ(expected, actual) do { \
    auto _e = (expected); auto _a = (actual); \
    if (!(_e == _a)) { \
        std::ostringstream os; \
        os << "Expected " #expected " == " #actual " at line " << __LINE__; \
        test::fail(os.str()); \
    } \
} while(0)

#define ASSERT_NE(expected, actual) do { \
    auto&& _e = (expected); auto&& _a = (actual); \
    if (!(_e != _a)) { \
        std::ostringstream os; \
        os << "Expected " #expected " != " #actual " at line " << __LINE__; \
        test::fail(os.str()); \
    } \
} while(0)

#define ASSERT_TRUE(cond) ASSERT(cond)
#define ASSERT_FALSE(cond) ASSERT(!(cond))

#define TEST(name) void name()
#define RUN_TEST(name) do { \
    std::cout << "    " #name "... "; \
    try { name(); std::cout << "PASSED" << std::endl; test::tests_passed++; } \
    catch (const std::exception& e) { std::cout << "FAILED: " << e.what() << std::endl; test::tests_failed++; } \
    catch (...) { std::cout << "FAILED: unknown error" << std::endl; test::tests_failed++; } \
} while(0)

#define TEST_SUITE(name) do { \
    std::cout << "\n  == " #name " ==" << std::endl; \
} while(0)

inline void printSummary() {
    std::cout << "\n===============================" << std::endl;
    std::cout << "Passed: " << tests_passed << std::endl;
    std::cout << "Failed: " << tests_failed << std::endl;
    std::cout << "===============================" << std::endl;
}

} // namespace test
