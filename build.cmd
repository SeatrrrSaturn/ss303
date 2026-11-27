@echo off
setlocal
call "D:\work\_tools\msvc\VC\Auxiliary\Build\vcvars64.bat" >nul
set TMP=D:\work\_tools\tmp
set TEMP=D:\work\_tools\tmp
set PATH=D:\work\_tools\pylibs\cmake\data\bin;D:\work\_tools\pylibs\bin;%PATH%
if not exist "%TMP%" mkdir "%TMP%"
cmake -S D:\work\ss303 -B D:\work\ss303\build -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build D:\work\ss303\build --parallel
