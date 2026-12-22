#!/bin/bash
set -e
cd /c/Users/AV/MediFind/backend
echo "Compiling MediFind backend with MSYS2 GCC 16.2..."
/mingw64/bin/g++ -std=c++17 -O2 -DCROW_USE_BOOST \
  -Iinclude \
  -Iinclude/vendor \
  -Iinclude/vendor/crow/include \
  -I/c/msys64/msys64/mingw64/include \
  src/main.cpp \
  src/controllers/auth_controller.cpp \
  src/controllers/order_controller.cpp \
  src/controllers/prescription_controller.cpp \
  src/controllers/product_controller.cpp \
  src/services/auth_service.cpp \
  src/services/batch_service.cpp \
  src/services/expiry_service.cpp \
  src/services/inventory_service.cpp \
  src/services/medicine_service.cpp \
  src/services/order_service.cpp \
  src/services/password_hasher.cpp \
  src/services/prescription_service.cpp \
  src/services/product_service.cpp \
  src/services/user_service.cpp \
  src/repositories/sqlite_database.cpp \
  src/repositories/sqlite_repositories.cpp \
  src/repositories/order_repository.cpp \
  src/repositories/product_repository.cpp \
  src/models/user.cpp \
  src/models/product.cpp \
  src/dsa/hash_table.cpp \
  src/dsa/bst.cpp \
  src/dsa/min_heap.cpp \
  src/security/argon2_hasher.cpp \
  src/security/jwt_handler.cpp \
  src/security/rate_limiter.cpp \
  src/security/structured_logger.cpp \
  -L/c/msys64/msys64/mingw64/lib \
  -lsqlite3 -lssl -lcrypto -largon2 -lws2_32 -lmswsock -lpthread \
  -o bin/medifind-server.exe 2>&1

echo "BUILD SUCCESS"
ls -la bin/medifind-server.exe
