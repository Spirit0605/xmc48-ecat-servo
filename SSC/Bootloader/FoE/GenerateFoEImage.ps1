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

function Get-Crc32 {
    param([byte[]]$Data)

    $crc = [uint32]::MaxValue
    foreach ($byte in $Data) {
        $crc = $crc -bxor [uint32]$byte
        for ($i = 0; $i -lt 8; $i++) {
            if (($crc -band 1) -ne 0) {
                $crc = ($crc -shr 1) -bxor [uint32]3988292384
            } else {
                $crc = $crc -shr 1
            }
        }
    }

    return ($crc -bxor [uint32]::MaxValue)
}

$out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$outDir = Split-Path -Parent $out
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

if ($RawBinPath -and (Test-Path -LiteralPath $RawBinPath)) {
    $rawBin = (Resolve-Path -LiteralPath $RawBinPath).Path
} else {
    $elf = (Resolve-Path -LiteralPath $ElfPath).Path
    $rawBin = [System.IO.Path]::ChangeExtension($out, ".raw.bin")
    $ielftool = Find-IelfTool -ExplicitPath $IelfToolPath

    & $ielftool --silent --bin $elf $rawBin
    if ($LASTEXITCODE -ne 0) {
        throw "ielftool failed with exit code $LASTEXITCODE"
    }
}

$bytes = [System.Collections.Generic.List[byte]]::new()
$bytes.AddRange([System.IO.File]::ReadAllBytes($rawBin))

while (($bytes.Count % 4) -ne 0) {
    $bytes.Add(0xFF)
}

$payload = $bytes.ToArray()
$crc = Get-Crc32 -Data $payload
$crcBytes = [BitConverter]::GetBytes([uint32]$crc)
$bytes.AddRange($crcBytes)

[System.IO.File]::WriteAllBytes($out, $bytes.ToArray())

"Raw binary : $rawBin"
"FoE image  : $out"
"Payload    : $($payload.Length) bytes"
"CRC32      : 0x{0:X8}" -f $crc
"Total size : $($bytes.Count) bytes"
