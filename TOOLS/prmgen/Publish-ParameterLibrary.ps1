param(
    [string]$HostRoot = 'E:\zhuomian\xmc48_ws\gitclone\union_drive_tool',
    [string]$NodePath = '',
    [string]$EsiPath = ''
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$libraryProjectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$libraryHostRoot = [IO.Path]::GetFullPath($HostRoot)
if (-not (Test-Path -LiteralPath (Join-Path $libraryHostRoot 'main_motor_tool_V2.py'))) {
    throw 'HostRoot must be the union_drive_tool project directory.'
}

# 先重新生成并执行版本冻结检查；失败时不触碰上位机已有的包。
$generatorOptions = @{Mode='Generate'; ProjectRoot=$libraryProjectRoot}
if ($NodePath) { $generatorOptions.NodePath = $NodePath }
if ($EsiPath) { $generatorOptions.EsiPath = $EsiPath }
& (Join-Path $PSScriptRoot 'Run-PrmGen.ps1') @generatorOptions
if ($LASTEXITCODE -ne 0) { throw 'Parameter generation failed; host package was not updated.' }

$libraryGenerated = Join-Path $libraryProjectRoot 'User\Parameter'
$libraryManifest = Get-Content -LiteralPath (Join-Path $libraryGenerated 'manifest.json') -Raw | ConvertFrom-Json
$libraryIdentity = '{0:x8}-{1:x8}' -f [uint32]$libraryManifest.vendor_id, [uint32]$libraryManifest.product_code
$libraryVersion = [string]$libraryManifest.parameter_version
if ($libraryVersion -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]*$') { throw 'Invalid library version path.' }
$libraryTarget = [IO.Path]::GetFullPath((Join-Path $libraryHostRoot ('ParameterLibraries\'+$libraryIdentity+'\'+$libraryVersion)))
if (-not $libraryTarget.StartsWith($libraryHostRoot.TrimEnd('\')+'\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Library destination is outside HostRoot.'
}
$librarySource = Join-Path $libraryGenerated 'parameters.json'
$librarySourceHash = (Get-FileHash -LiteralPath $librarySource -Algorithm SHA256).Hash.ToLowerInvariant()
if ($librarySourceHash -ne $libraryManifest.parameters_sha256) { throw 'Generated package checksum failed.' }
if (Test-Path -LiteralPath (Join-Path $libraryTarget 'parameters.json')) {
    $libraryOldHash = (Get-FileHash -LiteralPath (Join-Path $libraryTarget 'parameters.json') -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($libraryOldHash -ne $librarySourceHash) { throw 'A different host library already uses this version; refusing overwrite.' }
}
$null = New-Item -ItemType Directory -Path $libraryTarget -Force
Copy-Item -LiteralPath $librarySource -Destination (Join-Path $libraryTarget 'parameters.json')
Copy-Item -LiteralPath (Join-Path $libraryGenerated 'manifest.json') -Destination (Join-Path $libraryTarget 'manifest.json')
Write-Output ('已分发配套参数库：'+$libraryTarget)
