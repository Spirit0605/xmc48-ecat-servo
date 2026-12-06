param(
    [Parameter(Mandatory=$true)][string]$EsiPath,
    [Parameter(Mandatory=$true)][string]$ToolRoot
)
$ErrorActionPreference = 'Stop'
try {
    [void][Reflection.Assembly]::LoadFrom((Join-Path $ToolRoot 'ET9300Utilities.dll'))
    $devices = [ET9300Utilities.EsiSiiHandler]::GetDeviceDescriptions($EsiPath)
    if ($devices.Count -ne 1) { throw 'Expected exactly one ESI device.' }
    $bytes = [ET9300Utilities.EsiSiiHandler]::GetEEPROMContent($devices[0])
    [Convert]::ToBase64String($bytes)
}
catch {
    [Console]::Error.WriteLine($_.Exception.ToString())
    exit 1
}
