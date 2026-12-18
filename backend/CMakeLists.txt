cmake_minimum_required(VERSION 3.20)
project(MediFindBackend VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

include(FetchContent)

# Standalone Asio (header-only)
FetchContent_Declare(
    asio
    URL https://github.com/chriskohlhoff/asio/archive/refs/tags/asio-1-30-2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR _none
)

# Crow HTTP framework (header-only)
FetchContent_Declare(
    crow
    URL https://github.com/CrowCpp/Crow/archive/refs/tags/v1.2.1.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR _none
)

# SQLite3 amalgamation
FetchContent_Declare(
    sqlite_amalgamation
    URL https://www.sqlite.org/2025/sqlite-amalgamation-3490100.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR _none
)

FetchContent_MakeAvailable(asio crow sqlite_amalgamation)

add_library(sqlite3 STATIC
    ${sqlite_amalgamation_SOURCE_DIR}/sqlite3.c
)
target_include_directories(sqlite3 PUBLIC ${sqlite_amalgamation_SOURCE_DIR})
target_compile_definitions(sqlite3 PRIVATE SQLITE_THREADSAFE=1)

find_package(Threads REQUIRED)

# Common include directories
set(MEDIFIND_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/vendor
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${crow_SOURCE_DIR}/include
    ${asio_SOURCE_DIR}/asio/include
)

# Core domain, DSA, persistence, and services library (shared by server and tests)
set(CORE_SOURCES
    src/models/user.cpp
    src/models/product.cpp
    src/repositories/csv_repository.cpp
    src/repositories/product_repository.cpp
    src/repositories/order_repository.cpp
    src/repositories/sqlite_database.cpp
    src/repositories/sqlite_repositories.cpp
    src/services/password_hasher.cpp
    src/services/auth_service.cpp
    src/services/user_service.cpp
    src/services/product_service.cpp
    src/services/medicine_service.cpp
    src/services/batch_service.cpp
    src/services/inventory_service.cpp
    src/services/expiry_service.cpp
    src/services/order_service.cpp
    src/services/prescription_service.cpp
    src/dsa/hash_table.cpp
    src/dsa/bst.cpp
    src/dsa/min_heap.cpp
)

add_library(medifind-core STATIC ${CORE_SOURCES})
target_include_directories(medifind-core PUBLIC ${MEDIFIND_INCLUDE_DIRS})
target_compile_definitions(medifind-core PUBLIC ASIO_STANDALONE)
target_link_libraries(medifind-core PUBLIC sqlite3 Threads::Threads)

# Server executable
add_executable(medifind-server
    src/main.cpp
    src/seed_catalog.cpp
    src/controllers/auth_controller.cpp
    src/controllers/product_controller.cpp
    src/controllers/order_controller.cpp
    src/controllers/prescription_controller.cpp
)
target_link_libraries(medifind-server PRIVATE medifind-core)
if(WIN32)
    target_link_libraries(medifind-server PRIVATE ws2_32 mswsock)
    if(MINGW)
        target_link_options(medifind-server PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Test executable
set(TEST_SOURCES
    tests/test_main.cpp
    tests/test_hash_table.cpp
    tests/test_bst.cpp
    tests/test_min_heap.cpp
    tests/test_repository.cpp
    tests/test_services.cpp
)

add_executable(medifind-tests ${TEST_SOURCES})
target_link_libraries(medifind-tests PRIVATE medifind-core)
if(WIN32)
    target_link_libraries(medifind-tests PRIVATE ws2_32 mswsock)
    if(MINGW)
        target_link_options(medifind-tests PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

enable_testing()
add_test(NAME medifind-tests COMMAND medifind-tests)
