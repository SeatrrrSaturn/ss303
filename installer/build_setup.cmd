@echo off
setlocal
set MAKENSIS=D:\work\_tools\nsis\nsis-3.11\makensis.exe
if not exist "D:\work\ss303\dist" mkdir "D:\work\ss303\dist"
"%MAKENSIS%" /V2 "D:\work\ss303\installer\installer.nsi"
if errorlevel 1 exit /b 1
echo.
echo built: D:\work\ss303\dist\ss303-Setup-1.0.0.exe
