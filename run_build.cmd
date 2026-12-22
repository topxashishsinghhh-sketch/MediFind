@echo off
set PATH=C:\msys64\msys64\usr\bin;C:\msys64\mingw64\bin;%PATH%
bash --login -c "cd /c/Users/AV/MediFind && bash build_backend.sh"
