<#
.SYNOPSIS
  Builds a portable Windows package (a folder and a ZIP) of PianoBooster with the learning route.

.DESCRIPTION
  Needs a finished build (cmake --build), Qt (for windeployqt) and its MinGW tools on the PATH or given as
  parameters. The result has no installer: unzip it anywhere and start pianobooster.exe. Nothing is written
  outside the folder, except the profile database and imported files in the user's application data folder.

.EXAMPLE
  powershell -File tools\package-windows.ps1 -BuildDir C:\build -QtBin C:\Qt\6.8.3\mingw_64\bin -OutDir C:\out
#>
param(
    [Parameter(Mandatory = $true)] [string] $BuildDir,
    [Parameter(Mandatory = $true)] [string] $QtBin,
    [string] $MingwBin = "",
    [string] $OutDir = (Join-Path (Get-Location) "dist"),
    [string] $Version = ""
)
$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)

if (-not $Version) {
    $line = Select-String -Path (Join-Path $repo "src\version.h") -Pattern 'PB_VERSION\s+"([^"]+)"' | Select-Object -First 1
    $Version = if ($line) { $line.Matches[0].Groups[1].Value } else { "dev" }
}
$name = "PianoBooster-Leerroute-$Version-win64"
$stage = Join-Path $OutDir $name
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force $stage | Out-Null

$exe = Join-Path $BuildDir "pianobooster.exe"
if (-not (Test-Path $exe)) { throw "pianobooster.exe not found in ${BuildDir} (build the program first)" }
Copy-Item $exe $stage

# Qt libraries, plugins and the compiler runtime
$env:PATH = "$QtBin;$MingwBin;$env:PATH"
& (Join-Path $QtBin "windeployqt.exe") --release --no-translations --no-system-d3d-compiler --no-opengl-sw `
    --compiler-runtime (Join-Path $stage "pianobooster.exe") | Out-Null
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }
# MinGW runtime DLLs (windeployqt copies them when it can find the compiler)
foreach ($dll in "libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll") {
    if (-not (Test-Path (Join-Path $stage $dll))) {
        $src = Join-Path $MingwBin $dll
        if ($MingwBin -and (Test-Path $src)) { Copy-Item $src $stage }
    }
}

# learning route content, translations, music books, licence and documentation
Copy-Item -Recurse (Join-Path $repo "content") (Join-Path $stage "content")
Remove-Item -Force -ErrorAction SilentlyContinue (Join-Path $stage "content\*.md")
# the project CMake writes the translations to ..uild	ranslations (relative to the source folder's build tree)
$searchDirs = @($BuildDir, (Join-Path (Split-Path -Parent $BuildDir) ("build"+"\"+"translations"))) | Where-Object { Test-Path $_ }
$qm = $searchDirs | ForEach-Object { Get-ChildItem -Path $_ -Recurse -Filter "pianobooster_*.qm" -ErrorAction SilentlyContinue }
if ($qm) {
    New-Item -ItemType Directory -Force (Join-Path $stage "translations") | Out-Null
    $qm | ForEach-Object { Copy-Item $_.FullName (Join-Path $stage "translations") }
    $langs = $searchDirs | ForEach-Object { Get-ChildItem -Path $_ -Recurse -Filter "langs.json" -ErrorAction SilentlyContinue } | Select-Object -First 1
    if ($langs) { Copy-Item $langs.FullName (Join-Path $stage "translations") }
}
$music = Join-Path $repo "music\BoosterMusicBooks.zip"
if (Test-Path $music) { Copy-Item $music $stage }
Copy-Item (Join-Path $repo "license.txt") $stage
Copy-Item (Join-Path $repo "README.md") $stage
Copy-Item -Recurse (Join-Path $repo "docs") (Join-Path $stage "docs")
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue (Join-Path $stage "docs\ui\*.svg")

# a small start note
@"
PianoBooster (Learning Route) $Version

Start pianobooster.exe. The learning route is in the menu "Learn".
Connect a MIDI keyboard (USB) before you start, or choose "Set up > MIDI Setup".
The content folder must stay next to pianobooster.exe.
Documentation: docs\INSTALL.md and docs\IMPLEMENTATIE.md
"@ | Set-Content -Encoding UTF8 (Join-Path $stage "START-HERE.txt")

$zip = Join-Path $OutDir "$name.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path $stage -DestinationPath $zip
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash
"$hash  $name.zip" | Set-Content -Encoding ASCII (Join-Path $OutDir "$name.zip.sha256")
Write-Host "Package: $zip"
Write-Host "SHA256:  $hash"
