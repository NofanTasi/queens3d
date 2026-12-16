# Build and package queens3d for Windows (run from the repo root, in a shell where cmake and the Qt 6 bin dir
# are on PATH, e.g. "x64 Native Tools Command Prompt for VS" + Qt MSVC kit).  Result: dist\queens3d-windows-x64.zip
$ErrorActionPreference = 'Stop'
cmake -S . -B build
cmake --build build --config Release
$dist = 'dist\queens3d'
Remove-Item -Recurse -Force dist -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item build\Release\queens3d.exe $dist
windeployqt --release --no-translations "$dist\queens3d.exe"
Copy-Item LICENSE, README.md $dist
Compress-Archive -Force -Path $dist -DestinationPath dist\queens3d-windows-x64.zip
Write-Host "Done: dist\queens3d-windows-x64.zip"
