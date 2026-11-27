@echo off
call "D:\work\_tools\msvc\VC\Auxiliary\Build\vcvars64.bat" >nul
set TMP=D:\work\_tools\tmp
set TEMP=D:\work\_tools\tmp
set PATH=D:\work\_tools\pylibs\bin;D:\work\_tools\pylibs\cmake\data\bin;%PATH%
cd /d D:\work\ss303\build
ninja -j 8
