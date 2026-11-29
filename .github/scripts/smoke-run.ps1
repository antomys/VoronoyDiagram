# Starts an executable from an empty temporary directory with only the Windows directories on PATH
# and fails if it exits within the given time, for example with 0xC0000135 (a DLL was not found).
param(
    [Parameter(Mandatory = $true)][string] $Executable,
    [int] $Seconds = 5,
    # Copy the executable's whole directory instead of the executable alone (for a deployed zip).
    [switch] $WithDirectory
)

$ErrorActionPreference = 'Stop'
$source = Resolve-Path $Executable
$dir = Join-Path ([IO.Path]::GetTempPath()) "voronoy-smoke-$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $dir | Out-Null
if ($WithDirectory) {
    Copy-Item -Path (Join-Path (Split-Path $source) '*') -Destination $dir -Recurse
} else {
    Copy-Item -Path $source -Destination $dir
}
$exe = Join-Path $dir (Split-Path $source -Leaf)

$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Write-Host "Starting $exe with PATH=$env:PATH"
$process = Start-Process -FilePath $exe -WorkingDirectory $dir -PassThru
Start-Sleep -Seconds $Seconds
if ($process.HasExited) {
    throw ("{0} exited after less than {1} s with code 0x{2:X8}" -f $exe, $Seconds, $process.ExitCode)
}
Stop-Process -Id $process.Id -Force
Write-Host "OK: still running after $Seconds s; stopped it."
