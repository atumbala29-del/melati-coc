@echo off
setlocal EnableExtensions
set "ROOT=D:\Melati COC"
rem PY-CLEAN-V34.6

if not exist "%ROOT%\CMakeLists.txt" (
  echo ERROR: Project Melati tidak ditemukan: %ROOT%
  exit /b 1
)

echo [PY-CLEAN] Menghapus source/artifact Python legacy milik project...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$root=[IO.Path]::GetFullPath('%ROOT%');" ^
  "$excluded=@((Join-Path $root 'tools'),(Join-Path $root 'data'),(Join-Path $root 'tesseract'),(Join-Path $root 'build'),(Join-Path $root 'build-share'));" ^
  "$extensions=@('.py','.pyw','.pyc','.pyo','.spec');" ^
  "$files=@(Get-ChildItem -LiteralPath $root -Recurse -Force -File -ErrorAction SilentlyContinue);" ^
  "$dirs=@(Get-ChildItem -LiteralPath $root -Recurse -Force -Directory -Filter '__pycache__' -ErrorAction SilentlyContinue);" ^
  "$deleteFiles=New-Object System.Collections.Generic.List[object];" ^
  "$deleteDirs=New-Object System.Collections.Generic.List[object];" ^
  "foreach($f in $files){ $p=[IO.Path]::GetFullPath($f.FullName); $skip=$false; foreach($e in $excluded){ $ef=[IO.Path]::GetFullPath($e); if($p.Equals($ef,[StringComparison]::OrdinalIgnoreCase) -or $p.StartsWith($ef+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){ $skip=$true; break } }; if((-not $skip) -and ($extensions -contains $f.Extension.ToLowerInvariant())){ [void]$deleteFiles.Add($f) } };" ^
  "foreach($d in $dirs){ $p=[IO.Path]::GetFullPath($d.FullName); $skip=$false; foreach($e in $excluded){ $ef=[IO.Path]::GetFullPath($e); if($p.Equals($ef,[StringComparison]::OrdinalIgnoreCase) -or $p.StartsWith($ef+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){ $skip=$true; break } }; if(-not $skip){ [void]$deleteDirs.Add($d) } };" ^
  "$countFiles=$deleteFiles.Count; $countDirs=$deleteDirs.Count;" ^
  "foreach($f in $deleteFiles){ Write-Host ('  DEL FILE  ' + $f.FullName); Remove-Item -LiteralPath $f.FullName -Force -ErrorAction Stop };" ^
  "$sortedDirs=@($deleteDirs | Sort-Object { $_.FullName.Length } -Descending); foreach($d in $sortedDirs){ if(Test-Path -LiteralPath $d.FullName){ Write-Host ('  DEL DIR   ' + $d.FullName); Remove-Item -LiteralPath $d.FullName -Recurse -Force -ErrorAction Stop } };" ^
  "Write-Host ('[PY-CLEAN] Removed files=' + $countFiles + ' dirs=' + $countDirs);"
if errorlevel 1 exit /b 1

rem Vendor tooling sengaja tidak disentuh. vcpkg dapat memiliki Python helper sendiri.
exit /b 0
