# Bundles a Release MSVC build of VoronoyDiagram with its Qt and MSVC runtime DLLs into
# VoronoyDiagram-<Version>-win64.zip. Requires windeployqt on PATH (jurplel/install-qt-action adds
# it). The standalone single-file executable is built separately (build-static.sh).
param(
    [Parameter(Mandatory = $true)][string] $Version,
    [string] $Executable = 'build/Release/VoronoyDiagram.exe'
)

$ErrorActionPreference = 'Stop'
$name = "VoronoyDiagram-$Version-win64"

if (Test-Path $name) { Remove-Item -Recurse -Force $name }
New-Item -ItemType Directory -Path $name | Out-Null
Copy-Item $Executable $name/
Copy-Item LICENSE, README.md $name/

# The app only draws with QPainter and uses the mouse: it needs no software OpenGL, no Direct3D
# shader compiler, no network (TLS, network information), no image format or SVG icon plugins and
# no touch input (generic) plugin. Those plugins would also pull in Qt6Network.dll and Qt6Svg.dll.
$deployArgs = @(
    '--release', '--no-translations', '--no-compiler-runtime',
    '--no-opengl-sw', '--no-system-d3d-compiler',
    '--skip-plugin-types', 'tls,networkinformation,imageformats,iconengines,generic'
)
windeployqt @deployArgs (Join-Path $name 'VoronoyDiagram.exe')
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed with exit code $LASTEXITCODE" }

# Ship the MSVC runtime DLLs so the zip runs without the VC++ redistributable.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem -Path "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory -ErrorAction SilentlyContinue |
    Sort-Object FullName -Descending | Select-Object -First 1
if (-not $crt) { throw 'MSVC runtime DLLs not found' }
Write-Host "Bundling MSVC runtime from $($crt.FullName)"
foreach ($dll in 'msvcp140.dll', 'msvcp140_1.dll', 'msvcp140_2.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') {
    Copy-Item (Join-Path $crt.FullName $dll) $name/
}

foreach ($unwanted in 'Qt6Network.dll', 'Qt6Svg.dll', 'opengl32sw.dll', 'D3Dcompiler_47.dll') {
    if (Test-Path (Join-Path $name $unwanted)) { throw "$unwanted should not be deployed" }
}

if (Test-Path "$name.zip") { Remove-Item -Force "$name.zip" }
Compress-Archive -Path $name -DestinationPath "$name.zip"

Get-ChildItem $name -Recurse -File | Sort-Object FullName |
    Format-Table @{ n = 'File'; e = { $_.FullName.Substring((Resolve-Path $name).Path.Length + 1) } }, Length
Get-Item "$name.zip" | Format-Table Name, Length
