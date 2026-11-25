@echo off
setlocal EnableExtensions
set "ROOT=D:\Melati COC"
set "DEV=%ROOT%\build\Release"
set "FINAL=D:\Final Bot"
set "TESS_SRC="

if exist "%ROOT%\tesseract\tesseract.exe" if exist "%ROOT%\tesseract\tessdata\eng.traineddata" set "TESS_SRC=%ROOT%\tesseract"
if not defined TESS_SRC if exist "%ProgramFiles%\Tesseract-OCR\tesseract.exe" if exist "%ProgramFiles%\Tesseract-OCR\tessdata\eng.traineddata" set "TESS_SRC=%ProgramFiles%\Tesseract-OCR"
if not defined TESS_SRC if exist "C:\Program Files (x86)\Tesseract-OCR\tesseract.exe" if exist "C:\Program Files (x86)\Tesseract-OCR\tessdata\eng.traineddata" set "TESS_SRC=C:\Program Files (x86)\Tesseract-OCR"
if not defined TESS_SRC goto :missing
if not exist "%TESS_SRC%\tessdata\eng.traineddata" goto :missingeng

echo Tesseract source: %TESS_SRC%

taskkill /F /IM Melati.exe >nul 2>nul

if not exist "%DEV%\Melati.exe" (
  echo ERROR: Development Melati.exe tidak ditemukan: %DEV%\Melati.exe
  goto :fatal
)

if exist "%DEV%\tesseract" rmdir /S /Q "%DEV%\tesseract"
xcopy /E /I /Y /Q "%TESS_SRC%" "%DEV%\tesseract\" >nul || goto :copyfail

if exist "%FINAL%\Melati.exe" (
  if exist "%FINAL%\tesseract" rmdir /S /Q "%FINAL%\tesseract"
  xcopy /E /I /Y /Q "%TESS_SRC%" "%FINAL%\tesseract\" >nul || goto :copyfail
)

if not exist "%DEV%\tesseract\tesseract.exe" goto :verify
if not exist "%DEV%\tesseract\tessdata\eng.traineddata" goto :verify
"%DEV%\tesseract\tesseract.exe" --version >nul 2>nul
if errorlevel 1 goto :verify

if exist "%FINAL%\Melati.exe" (
  if not exist "%FINAL%\tesseract\tesseract.exe" goto :verify
  if not exist "%FINAL%\tesseract\tessdata\eng.traineddata" goto :verify
  "%FINAL%\tesseract\tesseract.exe" --version >nul 2>nul
  if errorlevel 1 goto :verify
)

echo.
echo OK: Development Tesseract bundle diperbaiki.
if exist "%FINAL%\Melati.exe" echo OK: D:\Final Bot Tesseract bundle juga diperbaiki.
echo.
pause
exit /b 0

:missing
echo ERROR: Tesseract tidak ditemukan di project atau Program Files.
goto :fatal
:missingeng
echo ERROR: eng.traineddata tidak ditemukan di %TESS_SRC%\tessdata.
goto :fatal
:copyfail
echo ERROR: Copy Tesseract gagal.
goto :fatal
:verify
echo ERROR: Bundle tercopy tetapi verifikasi Tesseract gagal.
goto :fatal
:fatal
echo.
pause
exit /b 1
