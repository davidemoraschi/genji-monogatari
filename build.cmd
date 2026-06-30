@echo off
REM Genji Monogatari - Windows build script
REM Requirements: CMake 3.10+, Visual Studio 2019+, vcpkg with static wxWidgets

setlocal enabledelayedexpansion

REM Check for CMake
where cmake >nul 2>nul
if errorlevel 1 (
    echo Error: CMake not found. Please install CMake 3.10 or later.
    exit /b 1
)

REM Check for vcpkg
if not defined VCPKG_ROOT (
    if exist C:\vcpkg (
        set VCPKG_ROOT=C:\vcpkg
    ) else (
        echo Error: vcpkg not found. Set VCPKG_ROOT or install vcpkg to C:\vcpkg
        exit /b 1
    )
)

echo [*] Build Configuration
echo     VCPKG_ROOT: !VCPKG_ROOT!
echo     Build Type: %1
echo.

REM Set build type (default Release)
set BUILD_TYPE=Release
if not "%1"=="" set BUILD_TYPE=%1

REM Clean previous build if requested
if "%2"=="--clean" (
    echo [*] Cleaning previous build...
    if exist build (
        rmdir /s /q build
    )
    if exist CMakeCache.txt (
        del CMakeCache.txt
    )
)

REM Create build directory
if not exist build (
    mkdir build
)

cd build

REM Configure with CMake
echo [*] Configuring CMake...
cmake -G "Visual Studio 17 2022" ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DVCPKG_ROOT=%VCPKG_ROOT% ^
    -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake ^
    -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
    ..

if errorlevel 1 (
    echo Error: CMake configuration failed
    cd ..
    exit /b 1
)

REM Build
echo [*] Building...
cmake --build . --config %BUILD_TYPE% --parallel 4

if errorlevel 1 (
    echo Error: Build failed
    cd ..
    exit /b 1
)

cd ..

echo [*] Build completed successfully!
echo [*] Output: build\%BUILD_TYPE%\genji-monogatari.exe
echo.
echo Usage:
echo   build.cmd           - Release build
echo   build.cmd Debug     - Debug build
echo   build.cmd Release --clean - Clean rebuild
