@echo off
setlocal EnableExtensions

rem v1.0.0: build directory unik + log terpisah mencegah sharing violation dari MSBuild.
if /I not "%~1"=="__INNER__" (
    start "MELATI PUBLIC RELEASE SHARE v1.0.0" %ComSpec% /D /K call "%~f0" __INNER__
    exit /b 0
)

set "ROOT=D:\Melati COC"
set "FINAL=D:\Final Bot"
set "RUN_ID=%RANDOM%_%RANDOM%"
set "SHARE_BUILD=%ROOT%\build-public-v1_0_0_%RUN_ID%"
set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
set "CMAKE=C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "QT=C:\Qt\6.11.2\msvc2022_64"
set "VCPKG=%ROOT%\tools\vcpkg"
set "VCPKG_BIN=%VCPKG%\installed\x64-windows-v143\bin"
set "EXE=%SHARE_BUILD%\Release\Melati.exe"
set "STATUS_LOG=%ROOT%\BUILD_V1_0_0.log"
set "CONFIG_LOG=%ROOT%\BUILD_V1_0_0_CONFIGURE.log"
set "COMPILE_LOG=%ROOT%\BUILD_V1_0_0_COMPILE.log"
set "DEPLOY_LOG=%ROOT%\BUILD_V1_0_0_DEPLOY.log"
set "TESS_SRC="
set "TESS_ROOT=%ROOT%\tesseract"

>>"%STATUS_LOG%" echo.
>>"%STATUS_LOG%" echo PUBLIC RELEASE SHARE v1.0.0 START %DATE% %TIME%
>>"%STATUS_LOG%" echo SHARE_BUILD=%SHARE_BUILD%

echo.
echo ------------------------------------------------------------
echo MELATI PUBLIC RELEASE SHARE v1.0.0
echo Base behavior v33.3 - Hardened v34.6 - License ON
echo Build dir: %SHARE_BUILD%
echo ------------------------------------------------------------

if not exist "%ROOT%\CMakeLists.txt" goto :missing_project
if not exist "%ROOT%\data\profiles.json" goto :missing_profiles
if not exist "%ROOT%\data\global\asset_library.json" goto :missing_global
if not exist "%ROOT%\logo.png" goto :missing_logo_png
if not exist "%ROOT%\logo.ico" goto :missing_logo_ico
if not exist "%VCVARS%" goto :missing_vs
if not exist "%CMAKE%" goto :missing_cmake
if not exist "%QT%\bin\windeployqt.exe" goto :missing_qt
if not exist "%VCPKG%\scripts\buildsystems\vcpkg.cmake" goto :missing_vcpkg
if not exist "%VCPKG_BIN%\opencv_core4.dll" goto :missing_opencv
if not exist "%VCPKG_BIN%\opencv_imgproc4.dll" goto :missing_opencv
if not exist "%VCPKG_BIN%\opencv_imgcodecs4.dll" goto :missing_opencv
if not exist "%VCPKG_BIN%\libsodium.dll" goto :missing_sodium

if exist "%ROOT%\tesseract\tesseract.exe" if exist "%ROOT%\tesseract\tessdata\eng.traineddata" set "TESS_SRC=%ROOT%\tesseract"
if not defined TESS_SRC if exist "%ROOT%\build\Release\tesseract\tesseract.exe" if exist "%ROOT%\build\Release\tesseract\tessdata\eng.traineddata" set "TESS_SRC=%ROOT%\build\Release\tesseract"
if not defined TESS_SRC if exist "%ProgramFiles%\Tesseract-OCR\tesseract.exe" if exist "%ProgramFiles%\Tesseract-OCR\tessdata\eng.traineddata" set "TESS_SRC=%ProgramFiles%\Tesseract-OCR"
if not defined TESS_SRC if exist "C:\Program Files (x86)\Tesseract-OCR\tesseract.exe" if exist "C:\Program Files (x86)\Tesseract-OCR\tessdata\eng.traineddata" set "TESS_SRC=C:\Program Files (x86)\Tesseract-OCR"
if not defined TESS_SRC goto :missing_tesseract

rem Simpan satu bundle Tesseract tetap di project agar build berikutnya tidak
rem bergantung pada build lama atau instalasi global Windows.
if /I not "%TESS_SRC%"=="%TESS_ROOT%" (
    echo [TESS] Menyiapkan bundle tetap di %TESS_ROOT%...
    if not exist "%TESS_ROOT%" mkdir "%TESS_ROOT%"
    if errorlevel 1 goto :tesscopyfail
    xcopy /E /I /Y /Q "%TESS_SRC%" "%TESS_ROOT%\" >nul
    if errorlevel 1 goto :tesscopyfail
    if not exist "%TESS_ROOT%\tesseract.exe" goto :tesscopyfail
    if not exist "%TESS_ROOT%\tessdata\eng.traineddata" goto :tesscopyfail
    set "TESS_SRC=%TESS_ROOT%"
)

echo [H1/8] Aktifkan VS2022 x64...
rem Jangan redirect vcvarsall ke persistent log. Child process VS dapat mewarisi handle file Windows.
call "%VCVARS%" amd64
if errorlevel 1 goto :buildfail
set "VCPKG_VISUAL_STUDIO_PATH=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
set "VCPKG_DISABLE_METRICS=1"
set "VCPKG_ROOT="
rem Cegah MSBuild node reuse meninggalkan handle pada build directory/log.
set "MSBUILDDISABLENODEREUSE=1"

echo [H2/8] Buat build directory BARU...
mkdir "%SHARE_BUILD%"
if errorlevel 1 goto :builddirfail
if not exist "%SHARE_BUILD%" goto :builddirfail

echo [H3/8] Configure HARDENED Release...
echo        Configure log: %CONFIG_LOG%
"%CMAKE%" -S "%ROOT%" -B "%SHARE_BUILD%" -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT%" -DCMAKE_TOOLCHAIN_FILE="%VCPKG%\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-v143 -DMELATI_HARDENED_RELEASE=ON -DMELATI_LICENSE_ENFORCEMENT=ON -DMELATI_DEVELOPER_OFFLINE=OFF >"%CONFIG_LOG%" 2>&1
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" goto :configurefail
if not exist "%SHARE_BUILD%\CMakeCache.txt" goto :hardeningfail
findstr /C:"MELATI_HARDENED_RELEASE:BOOL=ON" "%SHARE_BUILD%\CMakeCache.txt" >nul || goto :hardeningfail
findstr /C:"MELATI_LICENSE_ENFORCEMENT:BOOL=ON" "%SHARE_BUILD%\CMakeCache.txt" >nul || goto :licensebuildfail
findstr /C:"MELATI_DEVELOPER_OFFLINE:BOOL=OFF" "%SHARE_BUILD%\CMakeCache.txt" >nul || goto :licensebuildfail

echo [H4/8] Compile + link Hardened Release...
echo        Compile log: %COMPILE_LOG%
echo        Proses ini bisa beberapa menit.
"%CMAKE%" --build "%SHARE_BUILD%" --config Release -- /m /nodeReuse:false >"%COMPILE_LOG%" 2>&1
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" goto :compilefail
if not exist "%EXE%" goto :missing_exe

echo [H5/8] Siapkan D:\Final Bot...
taskkill /F /IM Melati.exe >nul 2>&1
taskkill /F /IM tesseract.exe >nul 2>&1
timeout /t 1 /nobreak >nul
if exist "%FINAL%" rmdir /S /Q "%FINAL%"
if exist "%FINAL%" goto :final_locked
mkdir "%FINAL%"
if errorlevel 1 goto :copyfail

echo [H6/8] Copy runtime + deploy Qt/OpenCV/Tesseract...
copy /Y "%EXE%" "%FINAL%\Melati.exe" >nul || goto :copyfail
copy /Y "%ROOT%\logo.png" "%FINAL%\logo.png" >nul || goto :copyfail
copy /Y "%ROOT%\logo.ico" "%FINAL%\logo.ico" >nul || goto :copyfail
xcopy /E /I /Y /Q "%ROOT%\data" "%FINAL%\data\" >nul || goto :copyfail
if exist "%FINAL%\data\license" rmdir /S /Q "%FINAL%\data\license"
if exist "%FINAL%\data\global\window_state.json" del /F /Q "%FINAL%\data\global\window_state.json"
if exist "%FINAL%\data\global\window_state.json.lock" del /F /Q "%FINAL%\data\global\window_state.json.lock"
"%QT%\bin\windeployqt.exe" --release --no-translations "%FINAL%\Melati.exe" >"%DEPLOY_LOG%" 2>&1
if errorlevel 1 goto :deployfail
for %%F in (opencv_core4.dll opencv_imgproc4.dll opencv_imgcodecs4.dll z.dll libpng16.dll libsodium.dll) do (
    if exist "%VCPKG_BIN%\%%F" (
        copy /Y "%VCPKG_BIN%\%%F" "%FINAL%\%%F" >nul || goto :copyfail
    ) else (
        set "ERR=Runtime dependency tidak ditemukan: %%F"
        goto :fatal
    )
)
if exist "%FINAL%\tesseract" rmdir /S /Q "%FINAL%\tesseract"
xcopy /E /I /Y /Q "%TESS_SRC%" "%FINAL%\tesseract\" >nul || goto :copyfail

echo [H7/8] Scrub source/symbol artifacts dari Final Bot...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$badExt=@('.py','.pyw','.pyc','.pyo','.spec','.pdb','.ilk','.exp','.lib','.obj','.map','.cpp','.cc','.c','.h','.hpp','.cmake','.ps1','.bat'); $files=@(Get-ChildItem -LiteralPath '%FINAL%' -Recurse -Force -File -ErrorAction SilentlyContinue); foreach($f in $files){ if($badExt -contains $f.Extension.ToLowerInvariant()){ Remove-Item -LiteralPath $f.FullName -Force -ErrorAction Stop } }; $dirs=@(Get-ChildItem -LiteralPath '%FINAL%' -Recurse -Force -Directory -Filter '__pycache__' -ErrorAction SilentlyContinue | Sort-Object { $_.FullName.Length } -Descending); foreach($d in $dirs){ if(Test-Path -LiteralPath $d.FullName){ Remove-Item -LiteralPath $d.FullName -Recurse -Force -ErrorAction Stop } }"
if errorlevel 1 goto :scrubfail

echo [H8/8] Verifikasi package + tulis BUILD_INFO...
if exist "%ROOT%\RELEASE_NOTES_V1.0.0.txt" copy /Y "%ROOT%\RELEASE_NOTES_V1.0.0.txt" "%FINAL%\RELEASE_NOTES.txt" >nul
if not exist "%FINAL%\Melati.exe" goto :verifyfail
if not exist "%FINAL%\Qt6Core.dll" goto :verifyfail
if not exist "%FINAL%\Qt6Gui.dll" goto :verifyfail
if not exist "%FINAL%\Qt6Widgets.dll" goto :verifyfail
if not exist "%FINAL%\Qt6Network.dll" goto :verifyfail
if not exist "%FINAL%\platforms\qwindows.dll" goto :verifyfail
if not exist "%FINAL%\opencv_core4.dll" goto :verifyfail
if not exist "%FINAL%\opencv_imgproc4.dll" goto :verifyfail
if not exist "%FINAL%\opencv_imgcodecs4.dll" goto :verifyfail
if not exist "%FINAL%\libsodium.dll" goto :verifyfail
if not exist "%FINAL%\tesseract\tesseract.exe" goto :verifyfail
if not exist "%FINAL%\tesseract\tessdata\eng.traineddata" goto :verifyfail
if not exist "%FINAL%\data\profiles.json" goto :verifyfail
if not exist "%FINAL%\data\global\asset_library.json" goto :verifyfail
if exist "%FINAL%\data\license" goto :verifyfail
if exist "%FINAL%\data\global\window_state.json" goto :verifyfail

powershell -NoProfile -ExecutionPolicy Bypass -Command "$badExt=@('.py','.pyw','.pyc','.pyo','.spec','.pdb','.ilk','.exp','.lib','.obj','.map','.cpp','.cc','.c','.h','.hpp','.cmake','.ps1','.bat'); $bad=@(Get-ChildItem -LiteralPath '%FINAL%' -Recurse -Force -File -ErrorAction SilentlyContinue | Where-Object { $badExt -contains $_.Extension.ToLowerInvariant() }); $pycache=@(Get-ChildItem -LiteralPath '%FINAL%' -Recurse -Force -Directory -Filter '__pycache__' -ErrorAction SilentlyContinue); if($bad.Count -gt 0 -or $pycache.Count -gt 0){ exit 9 }"
if errorlevel 1 goto :sourceartifactfail

>"%FINAL%\BUILD_INFO.txt" (
  echo MELATI_VERSION=1.0.0
  echo RELEASE_CHANNEL=PUBLIC
  echo UI_REVISION=COMPACT_GARDEN_2026_09_29
  echo ASSET_IMAGES=GALLERY_PER_IMAGE_DELETE
  echo PROFILE_STATUS=ACTIVE_AND_SAVE_RESULT
  echo ASSET_EDIT=METADATA_AND_PRIMARY
  echo SESSION_SUMMARY=EVENT_COUNTERS
  echo BEHAVIOR_BASELINE=v33.3
  echo HARDENING_BASELINE=v34.6
  echo LICENSE_SERVER_BASELINE=v35.1
  echo HARDENING_STATUS=ON
  echo LICENSE_ENFORCEMENT=ON
  echo LICENSE_CLIENT_BASELINE=v35.4
  echo LICENSE_API=https://monitor.errdev.my.id/coc/api/license
  echo LICENSE_SIGNATURE=Ed25519
  echo LICENSE_COUNTDOWN=SERVER_TIME_MONOTONIC
  echo LICENSE_EXPIRY_GATE=REACTIVATION_REQUIRED
  echo LICENSE_STATUS_WATCH=5_SECONDS
  echo LICENSE_INVALIDATION=DEDUPLICATED
  echo OCR_PIPELINE=SHARPENED_VOTING_PSM_8_13_7
  echo TESSERACT_SOURCE=PROJECT_PORTABLE
  echo BUILD_CACHE_POLICY=CLEAN_AFTER_SUCCESS
  echo BUILD_TARGET=D:\Final Bot\Melati.exe
  echo BUILD_DIRECTORY=%SHARE_BUILD%
  echo BUILT_AT=%DATE% %TIME%
)
powershell -NoProfile -ExecutionPolicy Bypass -Command "$h=(Get-FileHash -LiteralPath '%FINAL%\Melati.exe' -Algorithm SHA256).Hash; Add-Content -LiteralPath '%FINAL%\BUILD_INFO.txt' -Value ('EXE_SHA256='+$h)"
if errorlevel 1 goto :verifyfail
powershell -NoProfile -ExecutionPolicy Bypass -Command "$root='%FINAL%'; $out=Join-Path $root 'SHA256SUMS.txt'; $files=@(Get-ChildItem -LiteralPath $root -Recurse -File -ErrorAction Stop); $lines=@(); foreach($f in $files){ if($f.Name -eq 'SHA256SUMS.txt'){ continue }; $h=(Get-FileHash -Algorithm SHA256 -LiteralPath $f.FullName).Hash.ToLowerInvariant(); $rel=$f.FullName.Substring($root.Length).TrimStart([char]92); $lines += ($h+'  '+$rel) }; Set-Content -LiteralPath $out -Value $lines -Encoding ASCII"
if errorlevel 1 goto :verifyfail
if not exist "%FINAL%\SHA256SUMS.txt" goto :verifyfail
findstr /C:"MELATI_VERSION=1.0.0" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"RELEASE_CHANNEL=PUBLIC" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"HARDENING_STATUS=ON" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"LICENSE_ENFORCEMENT=ON" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"LICENSE_COUNTDOWN=SERVER_TIME_MONOTONIC" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"LICENSE_EXPIRY_GATE=REACTIVATION_REQUIRED" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"LICENSE_STATUS_WATCH=5_SECONDS" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"LICENSE_INVALIDATION=DEDUPLICATED" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"OCR_PIPELINE=SHARPENED_VOTING_PSM_8_13_7" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"TESSERACT_SOURCE=PROJECT_PORTABLE" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
findstr /C:"BUILD_CACHE_POLICY=CLEAN_AFTER_SUCCESS" "%FINAL%\BUILD_INFO.txt" >nul || goto :verifyfail
"%FINAL%\tesseract\tesseract.exe" --version >nul 2>&1
if errorlevel 1 goto :tessrunfail

>>"%STATUS_LOG%" echo PUBLIC RELEASE SHARE v1.0.0 SUCCESS %DATE% %TIME%
echo        Hardened package PASS.
echo        D:\Final Bot\Melati.exe

echo [CLEANUP] Menghapus build sementara yang sudah tidak dipakai...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$root=[IO.Path]::GetFullPath('%ROOT%'); $patterns=@('build-public-v1_0_0_*','build-license-v35_*','build-hardening-v34_6_*'); $targets=New-Object System.Collections.Generic.List[object]; foreach($pattern in $patterns){ foreach($dir in @(Get-ChildItem -LiteralPath $root -Directory -Filter $pattern -ErrorAction SilentlyContinue)){ [void]$targets.Add($dir) } }; $legacy=Join-Path $root 'build-share'; if(Test-Path -LiteralPath $legacy -PathType Container){ [void]$targets.Add((Get-Item -LiteralPath $legacy)) }; foreach($dir in @($targets | Sort-Object FullName -Unique)){ $full=[IO.Path]::GetFullPath($dir.FullName); if(-not $full.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){ exit 8 }; Remove-Item -LiteralPath $full -Recurse -Force -ErrorAction Stop }"
if errorlevel 1 (
    echo        WARNING: build final berhasil, tetapi sebagian cache build masih terkunci.
    >>"%STATUS_LOG%" echo WARNING: temporary build cleanup incomplete.
) else (
    echo        Cache build lama berhasil dibersihkan.
    >>"%STATUS_LOG%" echo Temporary build cleanup PASS.
)
exit /b 0

:show_config_log
echo.
echo ---------------- CONFIGURE LOG TAIL ----------------
powershell -NoProfile -ExecutionPolicy Bypass -Command "if(Test-Path -LiteralPath '%CONFIG_LOG%'){Get-Content -LiteralPath '%CONFIG_LOG%' -Tail 100}else{Write-Host 'Configure log tidak ada.'}"
echo ---------------- END CONFIGURE LOG -----------------
exit /b 0

:show_compile_log
echo.
echo ---------------- COMPILE LOG TAIL ----------------
powershell -NoProfile -ExecutionPolicy Bypass -Command "if(Test-Path -LiteralPath '%COMPILE_LOG%'){Get-Content -LiteralPath '%COMPILE_LOG%' -Tail 140}else{Write-Host 'Compile log tidak ada.'}"
echo ---------------- END COMPILE LOG -----------------
exit /b 0

:missing_project
set "ERR=Project tidak ditemukan."
goto :fatal
:missing_profiles
set "ERR=data\profiles.json tidak ditemukan."
goto :fatal
:missing_global
set "ERR=data\global\asset_library.json tidak ditemukan."
goto :fatal
:missing_logo_png
set "ERR=logo.png tidak ditemukan."
goto :fatal
:missing_logo_ico
set "ERR=logo.ico tidak ditemukan."
goto :fatal
:missing_vs
set "ERR=VS2022 BuildTools tidak ditemukan."
goto :fatal
:missing_cmake
set "ERR=CMake tidak ditemukan."
goto :fatal
:missing_qt
set "ERR=Qt/windeployqt tidak ditemukan."
goto :fatal
:missing_vcpkg
set "ERR=vcpkg toolchain tidak ditemukan."
goto :fatal
:missing_opencv
set "ERR=OpenCV runtime minimal tidak ditemukan."
goto :fatal
:missing_sodium
set "ERR=libsodium.dll belum tersedia di vcpkg. Jalankan APPLY_AND_BUILD.bat agar dependency di-install."
goto :fatal
:licensebuildfail
set "ERR=MELATI_LICENSE_ENFORCEMENT tidak aktif di CMakeCache. Lihat %CONFIG_LOG%"
call :show_config_log
goto :fatal

:missing_tesseract
set "ERR=Tesseract portable tidak ditemukan."
goto :fatal
:tesscopyfail
set "ERR=Gagal menyiapkan bundle Tesseract tetap di %TESS_ROOT%."
goto :fatal
:builddirfail
set "ERR=Gagal membuat build directory unik: %SHARE_BUILD%"
goto :fatal
:final_locked
set "ERR=D:\Final Bot masih terkunci setelah Melati/Tesseract ditutup."
goto :fatal
:configurefail
set "ERR=CMake configure HARDENED gagal. Lihat %CONFIG_LOG%"
call :show_config_log
goto :fatal
:hardeningfail
set "ERR=MELATI_HARDENED_RELEASE tidak aktif di CMakeCache. Lihat %CONFIG_LOG%"
call :show_config_log
goto :fatal
:compilefail
set "ERR=Compile/link HARDENED gagal. Lihat %COMPILE_LOG%"
call :show_compile_log
goto :fatal
:missing_exe
set "ERR=Hardened Melati.exe tidak terbentuk. Lihat %COMPILE_LOG%"
call :show_compile_log
goto :fatal
:copyfail
set "ERR=Copy runtime gagal."
goto :fatal
:deployfail
set "ERR=windeployqt gagal. Lihat %DEPLOY_LOG%"
goto :fatal
:scrubfail
set "ERR=Scrub source/symbol Final Bot gagal."
goto :fatal
:sourceartifactfail
set "ERR=Source/symbol artifact masih ada di Final Bot."
goto :fatal
:tessrunfail
set "ERR=Tesseract tercopy tapi gagal dijalankan."
goto :fatal
:verifyfail
set "ERR=Verifikasi D:\Final Bot gagal."
goto :fatal
:buildfail
set "ERR=Visual Studio environment gagal."
goto :fatal

:fatal
>>"%STATUS_LOG%" echo FAILED: %ERR%
echo.
echo ERROR HARDENED BUILD: %ERR%
echo Status: %STATUS_LOG%
echo Build folder ini sengaja TIDAK dihapus agar bisa diperiksa:
echo %SHARE_BUILD%
exit /b 1
