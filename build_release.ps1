# Builds a standalone, shareable release of literally-spotify.
# Usage:  powershell -ExecutionPolicy Bypass -File .\build_release.ps1
$ErrorActionPreference = "Stop"

$root    = $PSScriptRoot
$msys    = "C:\msys64\ucrt64"
$out     = Join-Path $root "builds\release"
$name    = "literally-spotify"

# 1. clean + build
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force $out | Out-Null

$env:PATH = "$msys\bin;$env:PATH"
Write-Host "Compiling $name.exe (release, static gcc/stdc++ runtime)..."
g++ (Join-Path $root "main.cpp") `
    -o (Join-Path $out "$name.exe") `
    -O2 -s -mwindows `
    -static-libgcc -static-libstdc++ `
    -lraylib -lopengl32 -lgdi32 -lwinmm
if ($LASTEXITCODE -ne 0) { throw "compile failed" }

# 2. bundle the dlls the exe + raylib actually need
$dlls = @("libraylib.dll", "glfw3.dll", "libwinpthread-1.dll")
foreach ($dll in $dlls) {
    Copy-Item (Join-Path $msys "bin\$dll") (Join-Path $out $dll)
}

# 3. bundle runtime assets (paths in code are relative: "assets/...")
New-Item -ItemType Directory -Force (Join-Path $out "assets\fonts") | Out-Null
Copy-Item (Join-Path $root "assets\wallpaper.png") (Join-Path $out "assets\wallpaper.png")
Copy-Item (Join-Path $root "assets\songalbum.png") (Join-Path $out "assets\songalbum.png")
Copy-Item (Join-Path $root "assets\fonts\*")      (Join-Path $out "assets\fonts\")

# 4. readme for people who download it
@"
literally-spotify (release build)
================================

Run literally-spotify.exe from inside this folder.
Keep assets\ and the .dll files next to the exe.

Requirements:
- Windows 10/11 (64-bit)
- Microsoft Edge WebView2 Runtime (winget install Microsoft.EdgeWebView2Runtime)

Controls: mouse to drag windows, ESC to quit.
"@ | Set-Content (Join-Path $out "README.txt")

# 5. zip it up
$zip = Join-Path $root "builds\$name-win64.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $out "*") -DestinationPath $zip

Write-Host "Done:"
Write-Host "  folder: $out"
Write-Host "  zip:    $zip"
