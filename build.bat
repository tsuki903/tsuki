@echo off
REM ===========================================================================
REM  build.bat -- 不依赖 vcvars 的手工编译脚本
REM  本机 Windows SDK 装在 D:\Windows Kits\10（非标准路径），vcvars64.bat 靠
REM  reg.exe 查注册表定位 SDK 会失败，因此这里直接补 INCLUDE / LIB。
REM  用法：在工程根目录执行 build.bat
REM ===========================================================================
setlocal

set VSDIR=D:\Program Files\Microsoft Visual Studio\18\Community
set MSVCVER=14.51.36231
set SDKVER=10.0.26100.0
set SDKROOT=D:\Windows Kits\10

set PATH=%VSDIR%\VC\Tools\MSVC\%MSVCVER%\bin\Hostx64\x64;%PATH%
set INCLUDE=%VSDIR%\VC\Tools\MSVC\%MSVCVER%\include;%SDKROOT%\Include\%SDKVER%\ucrt;%SDKROOT%\Include\%SDKVER%\um;%SDKROOT%\Include\%SDKVER%\shared;%SDKROOT%\Include\%SDKVER%\winrt
set LIB=%VSDIR%\VC\Tools\MSVC\%MSVCVER%\lib\x64;%SDKROOT%\Lib\%SDKVER%\ucrt\x64;%SDKROOT%\Lib\%SDKVER%\um\x64

if not exist build mkdir build
if not exist build\obj mkdir build\obj

REM /utf-8 配合源码的 UTF-8 BOM，保证源码里的中文字面量正确进入可执行文件
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /O2 /MD ^
   /Iinclude ^
   /Fobuild\obj\ /Febuild\LibrarySystem.exe ^
   src\book\*.cpp src\reader\*.cpp src\library\*.cpp src\main.cpp ^
   /link /SUBSYSTEM:CONSOLE

if errorlevel 1 (
    echo.
    echo [FAILED] 编译失败
    exit /b 1
)
echo.
echo [OK] build\LibrarySystem.exe
