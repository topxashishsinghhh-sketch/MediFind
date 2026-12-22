@echo off
set PATH=C:\msys64\msys64\usr\bin;C:\msys64\mingw64\bin;%PATH%

echo "=== Test g++ version ==="
bash --login -c "/mingw64/bin/g++ --version 2>&1"
echo "EXIT: %ERRORLEVEL%"

echo "=== Test simple compile ==="
bash --login -c "/mingw64/bin/g++ /c/Users/AV/MediFind/test_hello.c -o /c/Users/AV/MediFind/test_hello.exe 2>&1"
echo "EXIT: %ERRORLEVEL%"

if exist C:\Users\AV\MediFind\test_hello.exe (
  echo "=== hello.exe exists, running ==="
  C:\Users\AV\MediFind\test_hello.exe
) else (
  echo "hello.exe NOT created"
)
