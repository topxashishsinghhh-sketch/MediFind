@echo off
set MSYS2=C:\msys64\msys64
set BACKEND=C:\Users\AV\MediFind\backend

echo "Compiling MediFind backend with MSYS2 GCC 16.2..."
"%MSYS2%\bin\g++.exe" -std=c++17 -O2 -DCROW_USE_BOOST ^
  -I"%BACKEND%/include" ^
  -I"%BACKEND%/include/vendor" ^
  -I"%BACKEND%/include/vendor/crow/include" ^
  -I"C:/msys64/mingw64/include" ^
  "%BACKEND%/src/main.cpp" ^
  "%BACKEND%/src/controllers/auth_controller.cpp" ^
  "%BACKEND%/src/controllers/order_controller.cpp" ^
  "%BACKEND%/src/controllers/prescription_controller.cpp" ^
  "%BACKEND%/src/controllers/product_controller.cpp" ^
  "%BACKEND%/src/services/auth_service.cpp" ^
  "%BACKEND%/src/services/batch_service.cpp" ^
  "%BACKEND%/src/services/expiry_service.cpp" ^
  "%BACKEND%/src/services/inventory_service.cpp" ^
  "%BACKEND%/src/services/medicine_service.cpp" ^
  "%BACKEND%/src/services/order_service.cpp" ^
  "%BACKEND%/src/services/password_hasher.cpp" ^
  "%BACKEND%/src/services/prescription_service.cpp" ^
  "%BACKEND%/src/services/product_service.cpp" ^
  "%BACKEND%/src/services/user_service.cpp" ^
  "%BACKEND%/src/repositories/sqlite_database.cpp" ^
  "%BACKEND%/src/repositories/sqlite_repositories.cpp" ^
  "%BACKEND%/src/repositories/order_repository.cpp" ^
  "%BACKEND%/src/repositories/product_repository.cpp" ^
  "%BACKEND%/src/models/user.cpp" ^
  "%BACKEND%/src/models/product.cpp" ^
  "%BACKEND%/src/dsa/hash_table.cpp" ^
  "%BACKEND%/src/dsa/bst.cpp" ^
  "%BACKEND%/src/dsa/min_heap.cpp" ^
  "%BACKEND%/src/security/argon2_hasher.cpp" ^
  "%BACKEND%/src/security/jwt_handler.cpp" ^
  "%BACKEND%/src/security/rate_limiter.cpp" ^
  "%BACKEND%/src/security/structured_logger.cpp" ^
  -L"C:/msys64/mingw64/lib" ^
  -lsqlite3 -lssl -lcrypto -largon2 -lws2_32 -lmswsock -lpthread ^
  -o "%BACKEND%/bin/medifind-server.exe"

if errorlevel 1 (
  echo BUILD FAILED
  exit /b 1
) else (
  echo BUILD SUCCESS
  dir "%BACKEND%/bin/medifind-server.exe"
)
