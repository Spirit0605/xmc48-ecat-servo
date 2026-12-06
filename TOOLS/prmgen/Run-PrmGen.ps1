param(
    [ValidateSet('Check', 'Preview', 'Generate', 'Test')]
    [string]$Mode = 'Check',
    [string]$ProjectRoot = (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)),
    [string]$EsiPath = '',
    [string]$OutDir = '',
    [string]$ConfigFile = '',
    [string]$ReleaseDir = '',
    [string]$NodePath = '',
    [switch]$ShowWarnings,
    [switch]$Strict
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $OutDir) {
    $OutDir = if ($Mode -eq 'Generate') {
        Join-Path $ProjectRoot 'User\Parameter'
    } else {
        Join-Path $PSScriptRoot 'output\preview'
    }
}
if (-not $NodePath) {
    $nodeCommand = Get-Command node -CommandType Application -ErrorAction SilentlyContinue
    if ($nodeCommand) { $NodePath = $nodeCommand.Source }
}
if (-not $NodePath) {
    $nodeCandidates = @(
        (Join-Path $env:ProgramFiles 'nodejs\node.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\nodejs\node.exe'),
        (Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe')
    )
    $NodePath = $nodeCandidates | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
}
if (-not $NodePath -or -not (Test-Path -LiteralPath $NodePath -PathType Leaf)) {
    throw 'Node.js 18+ was not found. Install Node.js or supply -NodePath.'
}
if ($Mode -eq 'Test') {
    & $NodePath (Join-Path $PSScriptRoot 'test.mjs')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & $NodePath (Join-Path $PSScriptRoot 'distribution.test.mjs')
    exit $LASTEXITCODE
}
$sscRoot = Join-Path $ProjectRoot 'SSC'
if (-not $EsiPath) {
    $esiVersions = @(Get-ChildItem -LiteralPath $sscRoot -Filter 'DexaServoDrive_V0x*.xml' -File)
    if ($esiVersions.Count -gt 1) { throw 'Multiple ESI revisions found; select one with -EsiPath.' }
    $EsiPath = if ($esiVersions.Count -eq 1) { $esiVersions[0].FullName } else { Join-Path $sscRoot 'DexaServoDrive.xml' }
}
$generatorArgs = @(
    (Join-Path $PSScriptRoot 'generate.mjs'),
    '--xlsx', (Join-Path $sscRoot 'DexaServoDrive.xlsx'),
    '--xml', $EsiPath,
    '--objects', (Join-Path $sscRoot 'Generated\DexaServoDriveObjects.h'),
    '--core', (Join-Path $sscRoot 'Src\coeappl.c'),
    '--report', (Join-Path $OutDir 'report.json')
)
if ($Mode -eq 'Check') {
    $generatorArgs += '--check'
} else {
    $generatorArgs += @('--out', $OutDir)
    if ($Mode -eq 'Preview') { $generatorArgs += '--preview' }
}
if ($ReleaseDir -and $Mode -eq 'Generate') { $generatorArgs += @('--release-dir', $ReleaseDir) }
if ($ConfigFile) { $generatorArgs += @('--config', $ConfigFile) }
if ($ShowWarnings) { $generatorArgs += '--show-warnings' }
if ($Strict) { $generatorArgs += '--strict' }
& $NodePath @generatorArgs
exit $LASTEXITCODE
