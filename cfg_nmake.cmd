@echo off
call "D:\work\_tools\msvc\VC\Auxiliary\Build\vcvars64.bat" >nul
set TMP=D:\work\_tools\tmp
set TEMP=D:\work\_tools\tmp
set PATH=D:\work\_tools\pylibs\cmake\data\bin;D:\work\_tools\pylibs\bin;%PATH%
cmake -S D:\work\ss303 -B D:\work\ss303\build2 -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
