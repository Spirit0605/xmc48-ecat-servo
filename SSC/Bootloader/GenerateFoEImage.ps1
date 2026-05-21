param(
    [string]$ElfPath = ".\Debug\Exe\XMC4800ServoMotor.elf",
    [string]$RawBinPath = ".\Debug\Exe\XMC4800ServoMotor.bin",
    [string]$OutputPath = ".\SSC\Bootloader\FoE\XMC4800ServoMotor_foe.bin",
    [string]$IelfToolPath = ""
)

$ErrorActionPreference = "Stop"

function Find-IelfTool {
    param([string]$ExplicitPath)

    if ($ExplicitPath -and (Test-Path -LiteralPath $ExplicitPath)) {
        return (Resolve-Path -LiteralPath $ExplicitPath).Path
    }

    $cmd = Get-Command ielftool.exe -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }

    $knownPath = "C:\Program Files (x86)\IAR Systems\Embedded Workbench 8.3\arm\bin\ielftool.exe"
    if (Test-Path -LiteralPath $knownPath) {
        return $knownPath
    }

    throw "ielftool.exe not found. Pass -IelfToolPath explicitly."
}

$out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$outDir = Split-Path -Parent $out
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

if ($RawBinPath -and (Test-Path -LiteralPath $RawBinPath)) {
    $rawBin = (Resolve-Path -LiteralPath $RawBinPath).Path
} else {
    $elf = (Resolve-Path -LiteralPath $ElfPath).Path
    $rawBin = [System.IO.Path]::ChangeExtension($out, ".app.bin")
    $ielftool = Find-IelfTool -ExplicitPath $IelfToolPath

    & $ielftool --silent --bin $elf $rawBin
    if ($LASTEXITCODE -ne 0) {
        throw "ielftool failed with exit code $LASTEXITCODE"
    }
}

$crcScript = Join-Path $PSScriptRoot "crc32\AddCrc32ToBin.ps1"
& $crcScript -InputPath $rawBin -OutputPath $out
