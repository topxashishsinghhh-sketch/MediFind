@echo off
set PATH=C:\msys64\msys64\usr\bin;C:\msys64\mingw64\bin;C:\msys64\msys64\bin;%PATH%
echo "=== g++ location ==="
where g++.exe 2>&1
echo "=== g++ version ==="
g++.exe --version 2>&1
echo "EXIT: %ERRORLEVEL%"
