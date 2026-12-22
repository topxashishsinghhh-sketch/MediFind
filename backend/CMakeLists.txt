cmake_minimum_required(VERSION 3.20)
project(MediFindBackend VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Wnull-dereference)
    # Prevent large stack frames that cause ___chkstk_ms issues on Windows
    add_compile_options(-fno-stack-clash-protection -fno-stack-protector)
endif()

# Find dependencies
find_package(OpenSSL REQUIRED)

# SQLite3
set(SQLITE3_INCLUDE_DIR "C:/msys64/msys64/mingw64/include")
set(SQLITE3_LIBRARY_DIR "C:/msys64/msys64/mingw64/lib")
set(SQLITE3_LIBRARIES sqlite3)

# Use pkg-config for Argon2 (doesn't provide CMake config)
find_program(PKG_CONFIG_EXECUTABLE pkg-config)
if(PKG_CONFIG_EXECUTABLE)
    execute_process(
        COMMAND ${PKG_CONFIG_EXECUTABLE} --cflags --libs argon2
        OUTPUT_VARIABLE ARGON2_PKG_CONFIG_OUTPUT
        ERROR_QUIET
        RESULT_VARIABLE ARGON2_PKG_CONFIG_RESULT
    )
    if(ARGON2_PKG_CONFIG_RESULT EQUAL 0)
        string(REGEX MATCHALL "-I[^ ]+" ARGON2_INCLUDE_DIRS "${ARGON2_PKG_CONFIG_OUTPUT}")
        string(REGEX REPLACE "-I" "" ARGON2_INCLUDE_DIRS "${ARGON2_INCLUDE_DIRS}")
        string(REGEX MATCHALL "-L[^ ]+" ARGON2_LIBRARY_DIRS "${ARGON2_PKG_CONFIG_OUTPUT}")
        string(REGEX REPLACE "-L" "" ARGON2_LIBRARY_DIRS "${ARGON2_LIBRARY_DIRS}")
        string(REGEX MATCHALL "-l[^ ]+" ARGON2_LIBRARIES "${ARGON2_PKG_CONFIG_OUTPUT}")
        string(REGEX REPLACE "-l" "" ARGON2_LIBRARIES "${ARGON2_LIBRARIES}")
        message(STATUS "Found Argon2 via pkg-config: ${ARGON2_INCLUDE_DIRS} ${ARGON2_LIBRARIES}")
    else()
        message(WARNING "Argon2 not found via pkg-config, trying default paths")
        # Fallback paths for MSYS2
        set(ARGON2_INCLUDE_DIRS "C:/msys64/msys64/ucrt64/include")
        set(ARGON2_LIBRARY_DIRS "C:/msys64/msys64/ucrt64/lib")
        set(ARGON2_LIBRARIES "argon2")
    endif()
else()
    message(WARNING "pkg-config not found, using fallback paths for Argon2")
    set(ARGON2_INCLUDE_DIRS "C:/msys64/msys64/ucrt64/include")
    set(ARGON2_LIBRARY_DIRS "C:/msys64/msys64/ucrt64/lib")
    set(ARGON2_LIBRARIES "argon2")
endif()

# Include directories
include_directories(
    include
    include/vendor
    include/vendor/crow/include
    include/vendor/asio/include
    include/vendor
    src
    ${OPENSSL_INCLUDE_DIR}
    ${ARGON2_INCLUDE_DIRS}
    ${SQLITE3_INCLUDE_DIR}
)

# Source files
set(SERVER_SOURCES
    src/main.cpp
    src/controllers/auth_controller.cpp
    src/controllers/product_controller.cpp
    src/controllers/order_controller.cpp
    src/controllers/prescription_controller.cpp
    src/services/auth_service.cpp
    src/services/password_hasher.cpp
    src/services/product_service.cpp
    src/services/medicine_service.cpp
    src/services/order_service.cpp
    src/services/user_service.cpp
    src/services/batch_service.cpp
    src/services/inventory_service.cpp
    src/services/expiry_service.cpp
    src/services/prescription_service.cpp
    src/repositories/csv_repository.cpp
    src/repositories/product_repository.cpp
    src/repositories/order_repository.cpp
    src/repositories/sqlite_database.cpp
    src/repositories/sqlite_repositories.cpp
    src/models/user.cpp
    src/models/product.cpp
    src/dsa/hash_table.cpp
    src/dsa/bst.cpp
    src/dsa/min_heap.cpp
    src/security/jwt_handler.cpp
    src/security/rate_limiter.cpp
    src/security/structured_logger.cpp
    src/security/argon2_hasher.cpp
)

add_executable(medifind-server ${SERVER_SOURCES})

# Link libraries
target_link_libraries(medifind-server
    ${OPENSSL_LIBRARIES}
    ${ARGON2_LIBRARIES}
    ${SQLITE3_LIBRARIES}
    pthread
    ${CMAKE_DL_LIBS}
)

# Add library directories for Argon2
if(ARGON2_LIBRARY_DIRS)
    target_link_directories(medifind-server PRIVATE ${ARGON2_LIBRARY_DIRS})
endif()

# Add library directories for SQLite3
if(SQLITE3_LIBRARY_DIR)
    target_link_directories(medifind-server PRIVATE ${SQLITE3_LIBRARY_DIR})
endif()

# Platform-specific libraries
if(WIN32)
    target_link_libraries(medifind-server ws2_32 mswsock)
    # Fix for ___chkstk_ms undefined reference on Windows (large stack allocations)
    target_link_options(medifind-server PRIVATE -Wl,--stack,16777216)
    set_target_properties(medifind-server PROPERTIES
        LINK_FLAGS "-Wl,--stack,16777216"
    )
endif()

# Test executable
set(TEST_SOURCES
    tests/test_main.cpp
    tests/test_hash_table.cpp
    tests/test_bst.cpp
    tests/test_min_heap.cpp
    tests/test_repository.cpp
    tests/test_services.cpp
    ../src/services/password_hasher.cpp
    ../src/services/inventory_service.cpp
    ../src/services/auth_service.cpp
    ../src/services/order_service.cpp
    ../src/services/expiry_service.cpp
    ../src/services/prescription_service.cpp
    ../src/services/user_service.cpp
    ../src/services/product_service.cpp
    ../src/services/batch_service.cpp
    ../src/services/medicine_service.cpp
    ../src/models/user.cpp
    ../src/models/product.cpp
    ../src/repositories/sqlite_database.cpp
    ../src/repositories/sqlite_repositories.cpp
    ../src/dsa/hash_table.cpp
    ../src/dsa/bst.cpp
    ../src/dsa/min_heap.cpp
    ../src/security/jwt_handler.cpp
    ../src/security/rate_limiter.cpp
    ../src/security/argon2_hasher.cpp
    ../src/security/structured_logger.cpp
)

add_executable(medifind-tests ${TEST_SOURCES})
target_link_libraries(medifind-tests
    ${OPENSSL_LIBRARIES}
    ${ARGON2_LIBRARIES}
    ${SQLITE3_LIBRARIES}
    pthread
    ${CMAKE_DL_LIBS}
)
if(ARGON2_LIBRARY_DIRS)
    target_link_directories(medifind-tests PRIVATE ${ARGON2_LIBRARY_DIRS})
endif()
if(SQLITE3_LIBRARY_DIR)
    target_link_directories(medifind-tests PRIVATE ${SQLITE3_LIBRARY_DIR})
endif()
if(WIN32)
    target_link_libraries(medifind-tests ws2_32 mswsock)
    target_link_options(medifind-tests PRIVATE -Wl,--stack,16777216)
    set_target_properties(medifind-tests PROPERTIES
        LINK_FLAGS "-Wl,--stack,16777216"
    )
endif()

enable_testing()
add_test(NAME medifind-tests COMMAND medifind-tests)

# Install target (optional)
install(TARGETS medifind-server
    RUNTIME DESTINATION bin
)
