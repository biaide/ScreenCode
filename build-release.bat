@echo off
setlocal EnableExtensions
title ScreenCode x64 Release Build

cd /d "%~dp0"

echo ==========================================
echo   ScreenCode - Windows x64 Release Build
echo ==========================================
echo.

if not exist "CMakeLists.txt" (
  echo [ERROR] CMakeLists.txt not found next to this BAT.
  goto :failed
)

set "VSROOT=C:\Program Files\Microsoft Visual Studio\18\Community"
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" set "VSROOT=C:\Program Files\Microsoft Visual Studio\18\Professional"
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" set "VSROOT=C:\Program Files\Microsoft Visual Studio\18\Enterprise"
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" set "VSROOT=C:\Program Files\Microsoft Visual Studio\18\BuildTools"

if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" (
  echo [ERROR] Visual Studio 2026 C++ x64 tools not found.
  goto :failed
)

set "CMAKE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "NINJA=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"

if not exist "%CMAKE%" (
  echo [ERROR] Visual Studio CMake not found.
  goto :failed
)
if not exist "%NINJA%" (
  echo [ERROR] Visual Studio Ninja not found.
  goto :failed
)

echo [OK] Visual Studio: %VSROOT%
echo [INFO] Initializing native x64 compiler...
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto :failed

where cl.exe >nul 2>nul
if errorlevel 1 (
  echo [ERROR] cl.exe not found after vcvars64.bat.
  goto :failed
)

echo [OK] MSVC x64 ready.
echo.

if exist "build" rmdir /s /q "build"
if exist "dist" rmdir /s /q "dist"

echo ==========================================
echo   STEP 1/2 - CONFIGURE
echo ==========================================
echo.
"%CMAKE%" -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM="%NINJA%"
if errorlevel 1 (
  echo.
  echo [ERROR] CONFIGURE failed.
  goto :failed
)

echo.
echo ==========================================
echo   STEP 2/2 - BUILD
echo ==========================================
echo.
"%CMAKE%" --build build --target ScreenCode
if errorlevel 1 (
  echo.
  echo [ERROR] BUILD failed.
  goto :failed
)

if not exist "build\ScreenCode.exe" (
  echo [ERROR] build\ScreenCode.exe was not created.
  goto :failed
)

mkdir "dist" >nul 2>nul
copy /y "build\ScreenCode.exe" "dist\ScreenCode.exe" >nul
if errorlevel 1 goto :failed

echo.
dumpbin /headers "dist\ScreenCode.exe" 2>nul | findstr /i "8664 machine" >nul
if errorlevel 1 (
  echo [WARNING] Could not automatically verify PE machine type.
) else (
  echo [OK] ScreenCode.exe is x64.
)

echo.
echo ==========================================
echo   BUILD SUCCESSFUL
echo ==========================================
echo.
echo %CD%\dist\ScreenCode.exe
echo.
pause
exit /b 0

:failed
echo.
echo ==========================================
echo   BUILD FAILED
echo ==========================================
echo.
echo The window will stay open. Send the last error lines.
echo.
pause
exit /b 1
