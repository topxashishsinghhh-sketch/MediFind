@echo off
echo Starting MediFind unified server...
echo.
echo Frontend: http://localhost:8080/
echo API: http://localhost:8080/api/
echo.
cd /d C:\Users\AV\MediFind\backend\build\bin
medifind-server.exe
