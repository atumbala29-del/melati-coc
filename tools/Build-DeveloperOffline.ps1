#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$SourceRoot,
    [string]$OutputRoot = 'D:\Final Bot Developer',
    [string]$QtRoot = 'C:\Qt\6.11.2\msvc2022_64',
    [string]$CMakePath = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Require-File([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "File tidak ditemukan: $Path"
    }
}

function Invoke-Logged([string]$Program, [string[]]$Arguments, [string]$Log, [int]$SuccessMax = 0) {
    if (-not (Get-Command -Name $Program -CommandType Application -ErrorAction SilentlyContinue)) {
        throw "Program tidak ditemukan: $Program"
    }
    # Windows PowerShell 5.1 treats native stderr as ErrorRecords. The process
    # exit code remains authoritative; warnings must not terminate the build.
    $oldPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $Program @Arguments > $Log 2>&1
        $code = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $oldPreference
    }
    if ($code -lt 0 -or $code -gt $SuccessMax) {
        Get-Content -LiteralPath $Log -Tail 50 | Out-Host
        throw "Proses gagal (exit $code). Log: $Log"
    }
}

function Copy-Tree([string]$From, [string]$To, [string]$Log, [switch]$UserData) {
    $copyArgs = @($From, $To, '/E', '/R:1', '/W:1', '/XJ', '/NP', '/NFL', '/NDL')
    if ($UserData) {
        # Only the copied data is filtered; the original license cache is untouched.
        $copyArgs += @('/XD', (Join-Path $From 'license'), '/XF', '*.lock')
    }
    Invoke-Logged -Program 'robocopy.exe' -Arguments $copyArgs -Log $Log -SuccessMax 7
}

function Require-Cache([string]$Name, [string]$Value) {
    $cache = Get-Content -LiteralPath (Join-Path $buildRoot 'CMakeCache.txt')
    if ($cache -notcontains "$($Name):BOOL=$Value") {
        throw "CMake option salah: $Name harus $Value. Build tidak diteruskan."
    }
}

try {
    $SourceRoot = [IO.Path]::GetFullPath($SourceRoot).TrimEnd([char]92)
    if ($env:MELATI_DEVELOPER_OUTPUT) { $OutputRoot = $env:MELATI_DEVELOPER_OUTPUT }
    if ($env:MELATI_QT) { $QtRoot = $env:MELATI_QT }
    if ($env:MELATI_CMAKE) { $CMakePath = $env:MELATI_CMAKE }
    $OutputRoot = [IO.Path]::GetFullPath($OutputRoot).TrimEnd([char]92)
    $vcpkgRoot = Join-Path $SourceRoot 'tools\vcpkg'
    if ($env:MELATI_VCPKG) { $vcpkgRoot = $env:MELATI_VCPKG }
    $vcpkgBin = Join-Path $vcpkgRoot 'installed\x64-windows-v143\bin'
    $toolchain = Join-Path $vcpkgRoot 'scripts\buildsystems\vcpkg.cmake'
    $qtDeploy = Join-Path $QtRoot 'bin\windeployqt.exe'
    $publicRoot = 'D:\Final Bot'
    $runId = Get-Date -Format 'yyyyMMdd_HHmmss_fff'
    $buildRoot = Join-Path $SourceRoot "build-developer-$runId"
    $logRoot = Join-Path $SourceRoot "logs\developer\$runId"
    $stageRoot = "$OutputRoot.staging_$runId"
    $backupRoot = "$OutputRoot.previous_$runId"

    # Keep portable data out of the source tree (the app searches ancestors for
    # CMakeLists.txt), and never publish over the public distribution.
    $sourcePrefix = $SourceRoot + [IO.Path]::DirectorySeparatorChar
    $outputPrefix = $OutputRoot + [IO.Path]::DirectorySeparatorChar
    $publicPrefix = $publicRoot + [IO.Path]::DirectorySeparatorChar
    if ($OutputRoot -ieq $publicRoot -or $OutputRoot -ieq $SourceRoot -or
        $OutputRoot.StartsWith($publicPrefix, [StringComparison]::OrdinalIgnoreCase) -or
        $OutputRoot.StartsWith($sourcePrefix, [StringComparison]::OrdinalIgnoreCase) -or
        $SourceRoot.StartsWith($outputPrefix, [StringComparison]::OrdinalIgnoreCase) -or
        $OutputRoot -eq [IO.Path]::GetPathRoot($OutputRoot)) {
        throw 'Output developer harus berupa folder tersendiri di luar project dan D:\Final Bot.'
    }
    if (Test-Path -LiteralPath $OutputRoot) {
        $info = Join-Path $OutputRoot 'BUILD_INFO.txt'
        Require-File $info
        if ((Get-Content -LiteralPath $info) -notcontains 'RELEASE_CHANNEL=DEVELOPER_OFFLINE') {
            throw 'Folder output sudah ada tetapi bukan paket Developer Offline. Gunakan folder lain.'
        }
    }
    if (Get-Process -Name 'MelatiDeveloper' -ErrorAction SilentlyContinue) {
        throw 'Tutup MelatiDeveloper.exe terlebih dahulu, lalu jalankan build lagi.'
    }
    if (Test-Path -LiteralPath $stageRoot) { throw "Folder staging sudah ada: $stageRoot" }

    Write-Host 'MELATI v1.0.0 - Developer Offline'
    Write-Host "Output: $OutputRoot"
    Write-Host 'Build memakai SDK dan dependency lokal yang sudah terpasang.'
    foreach ($file in @('CMakeLists.txt', 'logo.png', 'logo.ico', 'README_DEVELOPER.txt', 'README_AUTOMATION.txt', 'README_WORKER_OCR_FIX.txt')) {
        Require-File (Join-Path $SourceRoot $file)
    }
    foreach ($file in @($CMakePath, $qtDeploy, $toolchain,
        (Join-Path $vcpkgRoot 'installed\x64-windows-v143\share\opencv4\OpenCVConfig.cmake'))) {
        Require-File $file
    }
    $runtimeDlls = @('opencv_core4.dll', 'opencv_imgproc4.dll', 'opencv_imgcodecs4.dll', 'z.dll', 'libpng16.dll')
    foreach ($name in $runtimeDlls) { Require-File (Join-Path $vcpkgBin $name) }
    if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'Gunakan BUILD_DEVELOPER_OFFLINE.bat agar environment VS2022 siap.' }

    # Rebuilds keep the developer profile. First build uses current public data,
    # with the source workspace as the fallback. An incomplete first match stops
    # with an error instead of silently substituting older data.
    $dataSource = $null
    foreach ($root in @($OutputRoot, $publicRoot, $SourceRoot)) {
        $candidate = Join-Path $root 'data'
        if (Test-Path -LiteralPath $candidate -PathType Container) { $dataSource = $candidate; break }
    }
    if (-not $dataSource) { throw 'Folder data tidak ditemukan. Pertahankan data dari instalasi Melati yang sudah ada.' }
    Require-File (Join-Path $dataSource 'profiles.json')
    Require-File (Join-Path $dataSource 'global\asset_library.json')

    $tessSource = $null
    $tessCandidates = @(
        (Join-Path $SourceRoot 'tesseract'), (Join-Path $OutputRoot 'tesseract'),
        (Join-Path $publicRoot 'tesseract'), (Join-Path $SourceRoot 'build\Release\tesseract'),
        (Join-Path $env:ProgramFiles 'Tesseract-OCR'), 'C:\Program Files (x86)\Tesseract-OCR'
    )
    foreach ($candidate in $tessCandidates) {
        if ((Test-Path -LiteralPath (Join-Path $candidate 'tesseract.exe')) -and
            (Test-Path -LiteralPath (Join-Path $candidate 'tessdata\eng.traineddata'))) {
            $tessSource = $candidate; break
        }
    }
    if (-not $tessSource) { throw 'Bundle Tesseract lokal beserta eng.traineddata tidak ditemukan.' }

    New-Item -ItemType Directory -Path $logRoot -Force | Out-Null
    $env:VCPKG_DISABLE_METRICS = '1'
    $env:MSBUILDDISABLENODEREUSE = '1'
    $configureArgs = @('-S', $SourceRoot, '-B', $buildRoot, '-G', 'Visual Studio 17 2022', '-A', 'x64',
        "-DCMAKE_PREFIX_PATH=$QtRoot", "-DCMAKE_TOOLCHAIN_FILE=$toolchain",
        '-DVCPKG_TARGET_TRIPLET=x64-windows-v143', '-DVCPKG_MANIFEST_INSTALL=OFF',
        '-DMELATI_HARDENED_RELEASE=ON', '-DMELATI_DEVELOPER_OFFLINE=ON', '-DMELATI_LICENSE_ENFORCEMENT=OFF')
    Write-Host '[1/5] Configure Developer Offline...'
    Invoke-Logged $CMakePath $configureArgs (Join-Path $logRoot 'configure.log')
    Require-Cache 'MELATI_DEVELOPER_OFFLINE' 'ON'
    Require-Cache 'MELATI_LICENSE_ENFORCEMENT' 'OFF'
    Require-Cache 'MELATI_HARDENED_RELEASE' 'ON'

    Write-Host '[2/5] Compile dan link Release...'
    Invoke-Logged $CMakePath @('--build', $buildRoot, '--config', 'Release', '--', '/m', '/nodeReuse:false') (Join-Path $logRoot 'compile.log')
    $exe = Join-Path $buildRoot 'Release\MelatiDeveloper.exe'
    Require-File $exe
    # Verify direct imports before publishing. The license client is excluded
    # entirely, including its Network/Ed25519 dependencies.
    $importsLog = Join-Path $logRoot 'imports.log'
    Invoke-Logged 'dumpbin.exe' @('/DEPENDENTS', $exe) $importsLog
    if ((Get-Content -LiteralPath $importsLog -Raw) -match '(?i)Qt6Network|libsodium') {
        throw 'Dependency lisensi masih tertaut ke Developer EXE. Paket tidak diterbitkan.'
    }

    Write-Host '[3/5] Siapkan paket dan salin data...'
    New-Item -ItemType Directory -Path $stageRoot | Out-Null
    $stagedExe = Join-Path $stageRoot 'MelatiDeveloper.exe'
    Copy-Item -LiteralPath $exe -Destination $stagedExe
    foreach ($name in @('logo.png', 'logo.ico')) { Copy-Item -LiteralPath (Join-Path $SourceRoot $name) -Destination $stageRoot }
    Invoke-Logged $qtDeploy @('--release', '--no-translations', $stagedExe) (Join-Path $logRoot 'qt-deploy.log')
    foreach ($name in $runtimeDlls) { Copy-Item -LiteralPath (Join-Path $vcpkgBin $name) -Destination $stageRoot }
    Copy-Tree $tessSource (Join-Path $stageRoot 'tesseract') (Join-Path $logRoot 'copy-tesseract.log')
    Copy-Tree -From $dataSource -To (Join-Path $stageRoot 'data') -Log (Join-Path $logRoot 'copy-data.log') -UserData
    Copy-Item -LiteralPath (Join-Path $SourceRoot 'README_DEVELOPER.txt') -Destination (Join-Path $stageRoot 'README.txt')
    Copy-Item -LiteralPath (Join-Path $SourceRoot 'README_AUTOMATION.txt') -Destination (Join-Path $stageRoot 'README_AUTOMATION.txt')
    Copy-Item -LiteralPath (Join-Path $SourceRoot 'README_WORKER_OCR_FIX.txt') -Destination (Join-Path $stageRoot 'README_WORKER_OCR_FIX.txt')

    Copy-Item -LiteralPath (Join-Path $SourceRoot 'README_UPGRADE_MORE.txt') -Destination (Join-Path $stageRoot 'README_UPGRADE_MORE.txt')

    Write-Host '[4/5] Verifikasi paket...'
    foreach ($file in @('MelatiDeveloper.exe', 'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll',
        'platforms\qwindows.dll', 'tesseract\tesseract.exe', 'tesseract\tessdata\eng.traineddata',
        'data\profiles.json', 'data\global\asset_library.json')) { Require-File (Join-Path $stageRoot $file) }
    if (Test-Path -LiteralPath (Join-Path $stageRoot 'data\license')) { throw 'License cache masuk ke paket developer.' }
    Invoke-Logged (Join-Path $stageRoot 'tesseract\tesseract.exe') @('--version') (Join-Path $logRoot 'tesseract-check.log')
    @(
        'MELATI_VERSION=1.0.0', 'RELEASE_CHANNEL=DEVELOPER_OFFLINE',
        'UI_REVISION=COMPACT_GARDEN_2026_09_29', 'DEVELOPER_OFFLINE=ON',
        'ASSET_IMAGES=GALLERY_PER_IMAGE_DELETE',
        'PROFILE_STATUS=ACTIVE_AND_SAVE_RESULT', 'ASSET_EDIT=METADATA_AND_PRIMARY',
        'SESSION_SUMMARY=EVENT_COUNTERS',
        'FLOW_REVISION=WALL_CLOSE_POPUP_2026_11_10',
        'PRICE_REVISION=LIVE_BUTTON_ROI_2026_11_10',
        'UPGRADE_TARGETS=WALL_BUILDING_HERO_TROOPS', 'WORKER_GATES=BUILDER_AND_RESEARCH',
        'WORKER_OCR_REVISION=COUNTER_2026_11_02_R2',
        'LICENSE_ENFORCEMENT=OFF', 'LICENSE_CLIENT=NOT_COMPILED',
        'LICENSE_HEARTBEAT=NONE', 'HARDENING_STATUS=ON',
        'OCR_PIPELINE=SHARPENED_VOTING_PSM_8_13_7',
        "DATA_COPIED_FROM=$dataSource", "BUILD_TARGET=$OutputRoot\MelatiDeveloper.exe",
        "BUILT_AT=$([DateTimeOffset]::Now.ToString('o'))",
        "EXE_SHA256=$((Get-FileHash -LiteralPath $stagedExe -Algorithm SHA256).Hash)"
    ) | Set-Content -LiteralPath (Join-Path $stageRoot 'BUILD_INFO.txt') -Encoding UTF8
    $hashes = @(Get-ChildItem -LiteralPath $stageRoot -File -Recurse | Sort-Object FullName | ForEach-Object {
        $relative = $_.FullName.Substring($stageRoot.Length + 1)
        "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant())  $relative"
    })
    $hashes | Set-Content -LiteralPath (Join-Path $stageRoot 'SHA256SUMS.txt') -Encoding UTF8

    Write-Host '[5/5] Pasang paket Developer Offline...'
    # No process is killed; move failure leaves the existing installation intact.
    $hadPrevious = Test-Path -LiteralPath $OutputRoot
    if ($hadPrevious) { Move-Item -LiteralPath $OutputRoot -Destination $backupRoot }
    try {
        Move-Item -LiteralPath $stageRoot -Destination $OutputRoot
    } catch {
        if ($hadPrevious -and -not (Test-Path -LiteralPath $OutputRoot)) {
            Move-Item -LiteralPath $backupRoot -Destination $OutputRoot
        }
        throw
    }
    # This run's build directory only; no wildcard cleanup of other projects.
    try { Remove-Item -LiteralPath $buildRoot -Recurse -Force }
    catch { Write-Warning "Build berhasil; cache masih terkunci: $buildRoot" }
    Write-Host ''
    Write-Host "SELESAI: $OutputRoot\MelatiDeveloper.exe"
    Write-Host "Log: $logRoot"
    if ($hadPrevious) { Write-Host "Backup: $backupRoot" }
    Write-Host 'Jalankan MelatiDeveloper.exe. Aktivasi dan koneksi server lisensi tidak diperlukan.'
    exit 0
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    if (Get-Variable logRoot -ErrorAction SilentlyContinue) { Write-Host "Log: $logRoot" }
    Write-Host 'Hasil build/staging yang gagal dipertahankan untuk diperiksa.'
    exit 1
}
