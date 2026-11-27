@echo off
setlocal
call "D:\work\_tools\msvc\VC\Auxiliary\Build\vcvars64.bat" >nul
set TMP=D:\work\_tools\tmp
set TEMP=D:\work\_tools\tmp
set PATH=D:\work\_tools\pylibs\cmake\data\bin;D:\work\_tools\pylibs\bin;%PATH%
cmake --build D:\work\ss303\build --parallel
