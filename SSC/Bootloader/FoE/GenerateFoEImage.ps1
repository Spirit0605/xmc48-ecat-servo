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

function ConvertTo-WordByteSwapped {
    param([byte[]]$Data)

    if (($Data.Length % 4) -ne 0) {
        throw "Data length must be 4-byte aligned before word byte swap."
    }

    $swapped = [byte[]]::new($Data.Length)
    for ($i = 0; $i -lt $Data.Length; $i += 4) {
        $swapped[$i] = $Data[$i + 3]
        $swapped[$i + 1] = $Data[$i + 2]
        $swapped[$i + 2] = $Data[$i + 1]
        $swapped[$i + 3] = $Data[$i]
    }

    return $swapped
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
    $bytes.Add(0x00)
}

$payload = $bytes.ToArray()
$crcInput = ConvertTo-WordByteSwapped -Data $payload
$crc = Get-Crc32 -Data $crcInput
$crcBytes = [BitConverter]::GetBytes([uint32]$crc)
$bytes.AddRange($crcBytes)

[System.IO.File]::WriteAllBytes($out, $bytes.ToArray())

"Raw binary : $rawBin"
"FoE image  : $out"
"Payload    : $($payload.Length) bytes"
"CRC model  : srec_cat pad 0x00 + byte-swap 4 + crc32-b-e + byte-swap 4"
"CRC32      : 0x{0:X8}" -f $crc
"Total size : $($bytes.Count) bytes"
