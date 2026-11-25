param(
    [Parameter(Mandatory=$true)]
    [string]$PortFile
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path -LiteralPath $PortFile)) {
    throw "OpenCV portfile tidak ditemukan: $PortFile"
}

$text = [System.IO.File]::ReadAllText($PortFile)

$marker = '"-DPKG_CONFIG_EXECUTABLE=${PKGCONFIG}"'

if ($text.Contains($marker)) {
    Write-Host "OpenCV overlay sudah memiliki Melati PkgConfig fix."
    exit 0
}

$needle = '        -DOPENCV_GENERATE_PKGCONFIG=ON'

if (-not $text.Contains($needle)) {
    throw "Marker OPENCV_GENERATE_PKGCONFIG=ON tidak ditemukan. Port OpenCV berubah, patch dihentikan agar tidak menebak."
}

$replacement = @'
        -DOPENCV_GENERATE_PKGCONFIG=ON
        # MELATI: bypass FindPkgConfig ENV parsing when vcpkg root contains spaces.
        "-DPKG_CONFIG_EXECUTABLE=${PKGCONFIG}"
'@

$text = $text.Replace($needle, $replacement)

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText(
    $PortFile,
    $text,
    $utf8NoBom
)

$verify = [System.IO.File]::ReadAllText($PortFile)

if (-not $verify.Contains($marker)) {
    throw "Melati PkgConfig marker gagal ditulis."
}

Write-Host "OpenCV overlay patched:"
Write-Host "  $PortFile"
Write-Host "Injected:"
Write-Host '  "-DPKG_CONFIG_EXECUTABLE=${PKGCONFIG}"'
