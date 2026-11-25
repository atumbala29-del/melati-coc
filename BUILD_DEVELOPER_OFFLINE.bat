@echo off
setlocal EnableExtensions DisableDelayedExpansion
title MELATI v1.0.0 - Developer Offline Build

rem Use the same VS2022 compiler as the public build. Overrides are optional.
if not defined MELATI_VCVARS set "MELATI_VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%MELATI_VCVARS%" (
    echo ERROR: Visual Studio 2022 vcvarsall.bat tidak ditemukan.
    echo Atur MELATI_VCVARS ke lokasi toolchain VS2022 yang sudah terpasang.
    pause
    exit /b 1
)

call "%MELATI_VCVARS%" amd64
if errorlevel 1 goto :failed

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Build-DeveloperOffline.ps1" -SourceRoot "%~dp0."
if errorlevel 1 goto :failed

echo.
echo Build Developer Offline selesai. Lokasi EXE ditampilkan di atas.
pause
exit /b 0

:failed
echo.
echo Build gagal. Lihat pesan dan log di atas.
pause
exit /b 1
