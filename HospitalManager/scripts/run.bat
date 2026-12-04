@echo off
rem ---------------------------------------------------------------------------
rem  运行脚本：把 Qt 的 bin 目录加到 PATH 后启动程序，避免“缺少 Qt6Core.dll”
rem  用法：scripts\run.bat [Qt 安装路径] [Debug^|Release]
rem ---------------------------------------------------------------------------
setlocal
set QT_DIR=%~1
if "%QT_DIR%"=="" set QT_DIR=D:\Qt\6.11.2\msvc2022_64
set CONFIG=%~2
if "%CONFIG%"=="" set CONFIG=Debug

cd /d "%~dp0.."
set PATH=%QT_DIR%\bin;%PATH%

if not exist "build\%CONFIG%\HospitalManager.exe" (
    echo 未找到 build\%CONFIG%\HospitalManager.exe，请先运行 scripts\build.bat
    exit /b 1
)

start "" "build\%CONFIG%\HospitalManager.exe"
exit /b 0
