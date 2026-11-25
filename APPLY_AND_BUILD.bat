@echo off
setlocal EnableExtensions

rem v1.0.0: buka console /K supaya hasil/error tidak pernah hilang.
if /I not "%~1"=="__INNER__" (
    start "MELATI BUILD v1.0.0" %ComSpec% /D /K call "%~f0" __INNER__
    exit /b 0
)

set "ROOT=D:\Melati COC"
set "PATCH=%~dp0"
set "FINAL=D:\Final Bot"
set "LOG=%ROOT%\BUILD_V1_0_0.log"
set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
set "CMAKE=C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "QT=C:\Qt\6.11.2\msvc2022_64"
set "VCPKG=%ROOT%\tools\vcpkg"
set "TRIPLETS=%ROOT%\tools\vcpkg-triplets"
set "OVERLAY_PORTS=%ROOT%\tools\vcpkg-overlays"
set "OPENCV_OVERLAY=%OVERLAY_PORTS%\opencv4"
set "OPENCV_CONFIG=%VCPKG%\installed\x64-windows-v143\share\opencv4\OpenCVConfig.cmake"
set "VCPKG_LOG=%ROOT%\BUILD_V1_0_0_VCPKG.log"
set "MELATI_BUILD_LOG=%LOG%"

>"%LOG%" echo ============================================================
>>"%LOG%" echo MELATI PUBLIC RELEASE v1.0.0 STATUS LOG
>>"%LOG%" echo Started: %DATE% %TIME%
>>"%LOG%" echo ROOT=%ROOT%
>>"%LOG%" echo PATCH=%PATCH%
>>"%LOG%" echo ============================================================

echo.
echo ============================================================
echo MELATI - PUBLIC RELEASE v1.0.0
echo COMPACT DESKTOP UI - V33.3 GOLDEN BEHAVIOR
echo ============================================================
echo Status log : %LOG%
echo Compiler log dibuat terpisah agar tidak terkunci MSBuild.
echo Console ini memakai CMD /K dan TIDAK akan menutup sendiri.
echo.

if not exist "%ROOT%\CMakeLists.txt" goto :missing_project
if not exist "%ROOT%\data\global\asset_library.json" goto :missing_global
if not exist "%ROOT%\data\profiles.json" goto :missing_profiles
if not exist "%ROOT%\logo.png" goto :missing_logo_png
if not exist "%ROOT%\logo.ico" goto :missing_logo_ico
if not exist "%VCVARS%" goto :missing_vs
if not exist "%CMAKE%" goto :missing_cmake
if not exist "%QT%\bin\windeployqt.exe" goto :missing_qt
if not exist "%VCPKG%\scripts\buildsystems\vcpkg.cmake" goto :missing_vcpkg

echo [1/8] Tutup runtime Melati/Tesseract yang mungkin mengunci Final Bot...
taskkill /F /IM Melati.exe >nul 2>&1
taskkill /F /IM tesseract.exe >nul 2>&1
timeout /t 1 /nobreak >nul
>>"%LOG%" echo Runtime processes cleanup done.

echo [2/8] Pastikan source patch v1.0.0 terpasang...
if /I "%PATCH%"=="%ROOT%\" goto :copy_in_place
copy /Y "%PATCH%CMakeLists.txt" "%ROOT%\CMakeLists.txt" >nul || goto :copyfail
copy /Y "%PATCH%Melati.rc" "%ROOT%\Melati.rc" >nul || goto :copyfail
copy /Y "%PATCH%BUILD_SHARE_ONLY.bat" "%ROOT%\BUILD_SHARE_ONLY.bat" >nul || goto :copyfail
copy /Y "%PATCH%CLEAN_LEGACY_PYTHON.bat" "%ROOT%\CLEAN_LEGACY_PYTHON.bat" >nul || goto :copyfail
copy /Y "%PATCH%PATCH_OPENCV_PORT.ps1" "%ROOT%\PATCH_OPENCV_PORT.ps1" >nul || goto :copyfail
if exist "%PATCH%RELEASE_NOTES_V1.0.0.txt" copy /Y "%PATCH%RELEASE_NOTES_V1.0.0.txt" "%ROOT%\RELEASE_NOTES_V1.0.0.txt" >nul || goto :copyfail
xcopy /E /I /Y /Q "%PATCH%src" "%ROOT%\src\" >nul || goto :copyfail
goto :copy_done

:copy_in_place
echo       Patch sudah diekstrak langsung di %ROOT%.
>>"%LOG%" echo Patch in-place: source copy skipped.

:copy_done

echo [3/8] Verifikasi golden behavior + license identity...
if not exist "%ROOT%\src\main.cpp" goto :sourcefail
if not exist "%ROOT%\src\widgets\ToggleSwitch.h" goto :sourcefail
if not exist "%ROOT%\src\widgets\ToggleSwitch.cpp" goto :sourcefail
if not exist "%ROOT%\src\UiLanguage.h" goto :sourcefail
if not exist "%ROOT%\src\UiLanguage.cpp" goto :sourcefail
if not exist "%ROOT%\src\widgets\Studio.h" goto :sourcefail
if not exist "%ROOT%\src\assets\studio_down.png" goto :sourcefail
if not exist "%ROOT%\src\assets\studio_up.png" goto :sourcefail
if not exist "%ROOT%\src\assets\studio_check.png" goto :sourcefail
findstr /C:"Melati v1.0.0" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"Melati v1.0.0 - Public Release" "%ROOT%\src\core\RuntimeEngine.cpp" >nul || goto :sourcefail
findstr /C:"Rank full battle: Surrender Time OFF." "%ROOT%\src\core\BattleEngine.cpp" >nul || goto :sourcefail
findstr /C:"Battle TIDAK dianggap selesai; lanjut monitor battle." "%ROOT%\src\core\BattleEngine.cpp" >nul || goto :sourcefail
findstr /C:"duplicate-slot ownership hanya berlaku untuk SPELL" "%ROOT%\src\core\BattleEngine.cpp" >nul || goto :sourcefail
findstr /C:"spell_delay_seconds" "%ROOT%\src\core\ProfileManager.cpp" >nul || goto :sourcefail
findstr /C:"SKIPPABLE" "%ROOT%\src\pages\ToolsPage.cpp" >nul || goto :sourcefail
findstr /C:"setGeometry(restoredX, restoredY, restoredWidth, restoredHeight)" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"option(MELATI_HARDENED_RELEASE" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"/GUARD:CF" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"MELATI_HARDENED_RELEASE=ON" "%ROOT%\BUILD_SHARE_ONLY.bat" >nul || goto :sourcefail
findstr /C:"MELATI_VERSION=1.0.0" "%ROOT%\BUILD_SHARE_ONLY.bat" >nul || goto :sourcefail
findstr /C:"src/license/LicenseManager.cpp" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"MELATI_LICENSE_ENFORCEMENT" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"Qt6::Network" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"unofficial-sodium::sodium" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"https://monitor.errdev.my.id/coc/api/license" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"I0nPJ7TgcAkqQ5+Lf//unwX5NY/hc0bLuPf1VsQHM7Y=" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"refreshExpiryCountdown" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"serverUtc.secsTo(expiryUtc)" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"setInterval(kStatusWatchMs)" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"emitInvalidationOnce" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"currentInstallationId != expectedInstallationId" "%ROOT%\src\license\LicenseManager.cpp" >nul || goto :sourcefail
findstr /C:"src/core/RecoveryButtonStore.cpp" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"RecoveryButtonStore::buttons" "%ROOT%\src\core\RuntimeEngine.cpp" >nul || goto :sourcefail
findstr /C:"buildRecoveryPage" "%ROOT%\src\pages\ToolsPage.cpp" >nul || goto :sourcefail
findstr /C:"const int kHomeFlowRetryLimit = 3;" "%ROOT%\src\core\RuntimeEngine.cpp" >nul || goto :sourcefail
findstr /C:"Counter retry direset" "%ROOT%\src\core\RuntimeEngine.cpp" >nul || goto :sourcefail
findstr /C:"SISA DURASI" "%ROOT%\src\pages\DashboardPage.cpp" >nul || goto :sourcefail
findstr /C:"Kontrol Bot" "%ROOT%\src\pages\DashboardPage.cpp" >nul || goto :sourcefail
findstr /C:"'WIB'" "%ROOT%\src\pages\DashboardPage.cpp" >nul || goto :sourcefail
findstr /C:"Log Runtime" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"setMinimumSize(720, 520)" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"stateVersion < 5" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"#16995F" "%ROOT%\src\widgets\ToggleSwitch.cpp" >nul || goto :sourcefail
findstr /C:"rowAssetCombo->setFixedHeight(29);" "%ROOT%\src\pages\LineupPage.cpp" >nul || goto :sourcefail
findstr /C:"LicenseStatusBadge" "%ROOT%\src\pages\DashboardPage.cpp" >nul || goto :sourcefail
findstr /C:"secondaryModeGrid" "%ROOT%\src\pages\DashboardPage.cpp" >nul || goto :sourcefail
findstr /C:"SkillStepButton" "%ROOT%\src\pages\LineupPage.cpp" >nul || goto :sourcefail
findstr /C:"metaLabel->setWordWrap(true)" "%ROOT%\src\pages\ToolsPage.cpp" >nul || goto :sourcefail
findstr /C:"AssetTree" "%ROOT%\src\pages\ToolsPage.cpp" >nul || goto :sourcefail
findstr /C:"assetCategoryOrder" "%ROOT%\src\pages\ToolsPage.cpp" >nul || goto :sourcefail
findstr /C:"ui_settings.json" "%ROOT%\src\UiLanguage.cpp" >nul || goto :sourcefail
findstr /C:"setSkin(Skin skin)" "%ROOT%\src\UiLanguage.cpp" >nul || goto :sourcefail
findstr /C:"modernStyle" "%ROOT%\src\Theme.h" >nul || goto :sourcefail
findstr /C:"Theme::styleFor" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"createNavigationBar" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"createCommandBar" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"DesktopNavButton" "%ROOT%\src\Theme.h" >nul || goto :sourcefail
findstr /C:"DesktopCommandBar" "%ROOT%\src\Theme.h" >nul || goto :sourcefail
findstr /C:"ComboBox" "%ROOT%\src\widgets\Studio.h" >nul || goto :sourcefail
findstr /C:"studio_down.png" "%ROOT%\src\resources.qrc" >nul || goto :sourcefail
findstr /C:"kSwipeTopRatio = 0.27" "%ROOT%\src\core\RuntimeEngine.cpp" >nul || goto :sourcefail
findstr /C:"kSwipeTopRatio=0.27" "%ROOT%\src\core\BattleEngine.cpp" >nul || goto :sourcefail
findstr /C:"src/UiLanguage.cpp" "%ROOT%\CMakeLists.txt" >nul || goto :sourcefail
findstr /C:"Masukkan License Key baru" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"activationReason, false" "%ROOT%\src\MainWindow.cpp" >nul || goto :sourcefail
findstr /C:"const int scale = 4;" "%ROOT%\src\core\OcrEngine.cpp" >nul || goto :sourcefail
findstr /C:"pageSegmentationModes" "%ROOT%\src\core\OcrEngine.cpp" >nul || goto :sourcefail
findstr /C:"berdasarkan voting" "%ROOT%\src\core\OcrEngine.cpp" >nul || goto :sourcefail
findstr /C:"TESS_ROOT" "%ROOT%\BUILD_SHARE_ONLY.bat" >nul || goto :sourcefail
findstr /C:"Temporary build cleanup PASS." "%ROOT%\BUILD_SHARE_ONLY.bat" >nul || goto :sourcefail
echo       Public v1.0.0 source + v33.3 behavior + v34.6 hardening + v35.4 license stabilization OK.
>>"%LOG%" echo Source verification PASS.

echo [4/8] Bersihkan Python/PyInstaller legacy milik project...
call "%ROOT%\CLEAN_LEGACY_PYTHON.bat"
if errorlevel 1 goto :pythoncleanfail
>>"%LOG%" echo Legacy Python cleanup PASS.
echo       Cleanup legacy Python selesai.

echo [5/8] Pastikan OpenCV dependency siap...
if exist "%OPENCV_CONFIG%" goto :opencv_ready

echo       OpenCV belum siap. Menjalankan dependency setup...
call "%VCVARS%" amd64
if errorlevel 1 goto :buildfail
set "VCPKG_VISUAL_STUDIO_PATH=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
set "VCPKG_DISABLE_METRICS=1"
set "VCPKG_ROOT="
if not exist "%VCPKG%\vcpkg.exe" goto :missing_vcpkg
if not exist "%VCPKG%\ports\opencv4\portfile.cmake" goto :missing_opencv_port
if exist "%OPENCV_OVERLAY%" rmdir /S /Q "%OPENCV_OVERLAY%"
if not exist "%OVERLAY_PORTS%" mkdir "%OVERLAY_PORTS%"
xcopy /E /I /Y /Q "%VCPKG%\ports\opencv4" "%OPENCV_OVERLAY%\" >nul
if errorlevel 1 goto :overlayfail
powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%\PATCH_OPENCV_PORT.ps1" -PortFile "%OPENCV_OVERLAY%\portfile.cmake"
if errorlevel 1 goto :overlayfail
"%VCPKG%\vcpkg.exe" install opencv4[core,png]:x64-windows-v143 --overlay-triplets="%TRIPLETS%" --overlay-ports="%OVERLAY_PORTS%" >"%VCPKG_LOG%" 2>&1
if errorlevel 1 goto :vcpkgfail

:opencv_ready
echo       OpenCV ready.
>>"%LOG%" echo OpenCV ready.

echo [6/8] Pastikan libsodium Ed25519 dependency siap...
if exist "%VCPKG%\installed\x64-windows-v143\bin\libsodium.dll" goto :sodium_ready
call "%VCVARS%" amd64
if errorlevel 1 goto :buildfail
set "VCPKG_VISUAL_STUDIO_PATH=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
set "VCPKG_DISABLE_METRICS=1"
set "VCPKG_ROOT="
"%VCPKG%\vcpkg.exe" install libsodium:x64-windows-v143 --overlay-triplets="%TRIPLETS%" >"%ROOT%\BUILD_V1_0_0_SODIUM.log" 2>&1
if errorlevel 1 goto :sodiumfail
:sodium_ready
if not exist "%VCPKG%\installed\x64-windows-v143\bin\libsodium.dll" goto :sodiumfail
echo       libsodium ready.
>>"%LOG%" echo libsodium ready.

echo [7/8] Build LANGSUNG hardened + license production v1.0.0...
echo       Build folder BARU dipakai setiap run. build-share lama tidak disentuh.
call "%ROOT%\BUILD_SHARE_ONLY.bat" __INNER__
if errorlevel 1 goto :sharefail

echo [8/8] Verifikasi hasil final...
if not exist "%FINAL%\Melati.exe" goto :sharefail
if not exist "%FINAL%\BUILD_INFO.txt" goto :sharefail
if not exist "%FINAL%\SHA256SUMS.txt" goto :sharefail
if not exist "%FINAL%\RELEASE_NOTES.txt" goto :sharefail
findstr /C:"MELATI_VERSION=1.0.0" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"RELEASE_CHANNEL=PUBLIC" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"BEHAVIOR_BASELINE=v33.3" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"HARDENING_STATUS=ON" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"LICENSE_ENFORCEMENT=ON" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"LICENSE_CLIENT_BASELINE=v35.4" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"LICENSE_STATUS_WATCH=5_SECONDS" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"LICENSE_COUNTDOWN=SERVER_TIME_MONOTONIC" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"LICENSE_EXPIRY_GATE=REACTIVATION_REQUIRED" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"OCR_PIPELINE=SHARPENED_VOTING_PSM_8_13_7" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"TESSERACT_SOURCE=PROJECT_PORTABLE" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail
findstr /C:"BUILD_CACHE_POLICY=CLEAN_AFTER_SUCCESS" "%FINAL%\BUILD_INFO.txt" >nul || goto :sharefail

>>"%LOG%" echo FINAL verification PASS.
>>"%LOG%" echo SUCCESS: %DATE% %TIME%
echo.
echo ============================================================
echo SUCCESS - PUBLIC RELEASE v1.0.0 SUDAH TERBENTUK
echo EXE  : D:\Final Bot\Melati.exe
echo INFO : D:\Final Bot\BUILD_INFO.txt
echo LOG  : %LOG%
echo ============================================================
echo.
echo Melati hardened akan dibuka. Title WAJIB mengandung:
echo Melati v1.0.0
echo.
start "" "%FINAL%\Melati.exe"
explorer "%FINAL%"
echo.
echo Build selesai. Window ini sengaja tetap terbuka.
echo Ketik EXIT jika sudah selesai.
exit /b 0

:missing_project
set "ERR=Project tidak ditemukan: %ROOT%"
goto :fatal
:missing_global
set "ERR=data\global\asset_library.json tidak ditemukan."
goto :fatal
:missing_profiles
set "ERR=data\profiles.json tidak ditemukan."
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
set "ERR=CMake tidak ditemukan: %CMAKE%"
goto :fatal
:missing_qt
set "ERR=Qt windeployqt tidak ditemukan: %QT%"
goto :fatal
:missing_vcpkg
set "ERR=vcpkg/toolchain tidak ditemukan."
goto :fatal
:missing_opencv_port
set "ERR=Official opencv4 port tidak ditemukan."
goto :fatal
:copyfail
set "ERR=Gagal copy source patch."
goto :fatal
:sourcefail
set "ERR=Verifikasi source/license v1.0.0 gagal."
goto :fatal
:pythoncleanfail
set "ERR=Cleanup Python legacy gagal."
goto :fatal
:overlayfail
set "ERR=OpenCV overlay gagal dibuat."
goto :fatal
:vcpkgfail
set "ERR=Install OpenCV via vcpkg gagal. Lihat %VCPKG_LOG%"
goto :fatal
:sodiumfail
set "ERR=Install/verify libsodium gagal. Lihat %ROOT%\BUILD_V1_0_0_SODIUM.log"
goto :fatal

:buildfail
set "ERR=Setup Visual Studio/build environment gagal."
goto :fatal
:sharefail
set "ERR=Hardened production build gagal atau Final Bot tidak lolos verifikasi."
goto :fatal

:fatal
>>"%LOG%" echo FAILED: %ERR%
echo.
echo ============================================================
echo BUILD GAGAL: %ERR%
echo STATUS LOG: %LOG%
echo ============================================================
echo.
echo Compiler/configure log terpisah akan ditampilkan oleh BUILD_SHARE_ONLY bila relevan.
echo Window ini TIDAK akan menutup sendiri.
echo Ketik EXIT setelah selesai membaca error.
exit /b 1
