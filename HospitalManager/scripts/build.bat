@echo off
rem ---------------------------------------------------------------------------
rem  构建脚本：配置 + 编译（默认 Debug）
rem  用法：scripts\build.bat [Qt 安装路径] [Debug^|Release]
rem  例：  scripts\build.bat D:\Qt\6.11.2\msvc2022_64 Debug
rem ---------------------------------------------------------------------------
setlocal
set QT_DIR=%~1
if "%QT_DIR%"=="" set QT_DIR=D:\Qt\6.11.2\msvc2022_64
set CONFIG=%~2
if "%CONFIG%"=="" set CONFIG=Debug

cd /d "%~dp0.."

echo [1/2] CMake 配置 ...
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT_DIR%"
if errorlevel 1 goto :fail

echo [2/2] 编译 (%CONFIG%) ...
cmake --build build --config %CONFIG% --parallel
if errorlevel 1 goto :fail

echo.
echo 编译完成：build\%CONFIG%\HospitalManager.exe
echo 若提示缺少 Qt DLL，请执行：
echo   windeployqt --%CONFIG% build\%CONFIG%\HospitalManager.exe
exit /b 0

:fail
echo.
echo 构建失败，请检查上面的错误信息。
exit /b 1
