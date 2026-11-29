# Bundles a Release build of VoronoyDiagram with its Qt and MSVC runtime DLLs.
# Produces VoronoyDiagram-<Version>-win64.zip (self-contained) and VoronoyDiagram-<Version>-win64.exe.
# Requires windeployqt on PATH (jurplel/install-qt-action adds it).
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

windeployqt --release --no-translations --no-compiler-runtime (Join-Path $name 'VoronoyDiagram.exe')
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed with exit code $LASTEXITCODE" }

# Ship the MSVC runtime DLLs so the zip runs without the VC++ redistributable.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem -Path "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory -ErrorAction SilentlyContinue |
    Sort-Object FullName -Descending | Select-Object -First 1
if ($crt) {
    Write-Host "Bundling MSVC runtime from $($crt.FullName)"
    Copy-Item (Join-Path $crt.FullName '*.dll') $name/
} else {
    Write-Warning 'MSVC runtime DLLs not found; the zip will need the VC++ redistributable.'
}

if (Test-Path "$name.zip") { Remove-Item -Force "$name.zip" }
Compress-Archive -Path $name -DestinationPath "$name.zip"
Copy-Item $Executable "$name.exe" -Force

Get-ChildItem $name | Format-Table Name, Length
Get-ChildItem "$name.zip", "$name.exe" | Format-Table Name, Length

if ($env:GITHUB_ENV) { "ASSET_NAME=$name" >> $env:GITHUB_ENV }
