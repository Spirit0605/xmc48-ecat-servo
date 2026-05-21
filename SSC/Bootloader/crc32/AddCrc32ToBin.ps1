param(
    [Parameter(Mandatory = $true)]
    [string]$InputPath,

    [Parameter(Mandatory = $true)]
    [string]$OutputPath
)

$ErrorActionPreference = "Stop"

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

$inputFile = (Resolve-Path -LiteralPath $InputPath).Path
$outputFile = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$outputDir = Split-Path -Parent $outputFile
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null

$bytes = [System.Collections.Generic.List[byte]]::new()
$bytes.AddRange([System.IO.File]::ReadAllBytes($inputFile))

while (($bytes.Count % 4) -ne 0) {
    $bytes.Add(0xFF)
}

$payload = $bytes.ToArray()
$crc = Get-Crc32 -Data $payload
$crcBytes = [BitConverter]::GetBytes([uint32]$crc)
$bytes.AddRange($crcBytes)

[System.IO.File]::WriteAllBytes($outputFile, $bytes.ToArray())

"Raw binary : $inputFile"
"FoE image  : $outputFile"
"Payload    : $($payload.Length) bytes"
"CRC32      : 0x{0:X8}" -f $crc
"Total size : $($bytes.Count) bytes"
