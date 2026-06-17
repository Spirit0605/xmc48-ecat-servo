param(
    [string]$EcatDefPath = "",
    [string]$EepromPath = "",
    [string]$EsiPath = "",
    [switch]$WhatIf
)

$ErrorActionPreference = "Stop"

function Resolve-RepoPath([string]$PathFromRoot) {
    $scriptDir = Split-Path -Parent $PSCommandPath
    $repoRoot = Resolve-Path (Join-Path $scriptDir "..\..")
    return Join-Path $repoRoot $PathFromRoot
}

if ([string]::IsNullOrWhiteSpace($EcatDefPath)) {
    $EcatDefPath = Resolve-RepoPath "SSC\Src\ecat_def.h"
}
if ([string]::IsNullOrWhiteSpace($EepromPath)) {
    $EepromPath = Resolve-RepoPath "SSC\Src\eeprom.h"
}
if ([string]::IsNullOrWhiteSpace($EsiPath)) {
    $defaultEsi = Resolve-RepoPath "SSC\UNIONT_ECT_Cia402.xml"
    if (Test-Path $defaultEsi) {
        $EsiPath = $defaultEsi
    }
}

function Convert-DefineValue([string]$Value) {
    $v = ($Value -replace "/\*.*?\*/", "")
    $v = ($v -replace "//.*$", "").Trim()
    $v = ($v -replace "^[\(]+", "") -replace "[\)]+$", ""
    $v = ($v -replace "[uUlL]+$", "").Trim()

    if ($v -match "^(TRUE|true)$") { return 1 }
    if ($v -match "^(FALSE|false)$") { return 0 }
    if ($v -match "^0x[0-9A-Fa-f]+$") { return [Convert]::ToUInt32($v.Substring(2), 16) }
    if ($v -match "^[0-9]+$") { return [Convert]::ToUInt32($v, 10) }
    return $null
}

function Read-Defines([string]$Path) {
    $defines = @{}
    foreach ($line in Get-Content -Encoding UTF8 $Path) {
        if ($line -match "^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)\s+(.+?)\s*$") {
            $value = Convert-DefineValue $matches[2]
            if ($null -ne $value) {
                $defines[$matches[1]] = [uint32]$value
            }
        }
    }
    return $defines
}

function Read-EepromBytes([string]$Path) {
    $text = Get-Content -Raw -Encoding UTF8 $Path
    $matches = [regex]::Matches($text, "0x([0-9A-Fa-f]{2})")
    if ($matches.Count -eq 0) {
        throw "No EEPROM byte array data found in $Path"
    }

    $data = New-Object byte[] $matches.Count
    for ($i = 0; $i -lt $matches.Count; $i++) {
        $data[$i] = [Convert]::ToByte($matches[$i].Groups[1].Value, 16)
    }

    return ,$data
}

function Write-U16LE([byte[]]$Data, [int]$Offset, [uint32]$Value) {
    $Data[$Offset] = [byte]($Value -band 0xFF)
    $Data[$Offset + 1] = [byte](($Value -shr 8) -band 0xFF)
}

function Write-U32LE([byte[]]$Data, [int]$Offset, [uint32]$Value) {
    $Data[$Offset] = [byte]($Value -band 0xFF)
    $Data[$Offset + 1] = [byte](($Value -shr 8) -band 0xFF)
    $Data[$Offset + 2] = [byte](($Value -shr 16) -band 0xFF)
    $Data[$Offset + 3] = [byte](($Value -shr 24) -band 0xFF)
}

function Read-U16LE([byte[]]$Data, [int]$Offset) {
    return [uint16]($Data[$Offset] -bor ($Data[$Offset + 1] -shl 8))
}

function Find-Category([byte[]]$Data, [uint16]$CategoryId) {
    $pos = 0x80
    while (($pos + 4) -le $Data.Length) {
        $cat = Read-U16LE $Data $pos
        $words = Read-U16LE $Data ($pos + 2)
        if ($cat -eq 0xFFFF) { break }

        $bytes = $words * 2
        if ($cat -eq $CategoryId) {
            return @{
                Header = $pos
                Payload = $pos + 4
                Bytes = $bytes
            }
        }

        $pos += 4 + $bytes
    }

    return $null
}

function Get-Define([hashtable]$Defines, [string]$Name, [uint32]$Default = 0) {
    if ($Defines.ContainsKey($Name)) { return [uint32]$Defines[$Name] }
    return $Default
}

function Get-BootstrapBytesFromEsi([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path) -or !(Test-Path $Path)) {
        return $null
    }

    $xmlText = Get-Content -Raw -Encoding UTF8 $Path
    $match = [regex]::Match($xmlText, "<BootStrap>\s*([0-9A-Fa-f]{16})\s*</BootStrap>")
    if (!$match.Success) {
        return $null
    }

    $hex = $match.Groups[1].Value
    $bytes = New-Object byte[] 8
    for ($i = 0; $i -lt 8; $i++) {
        $bytes[$i] = [Convert]::ToByte($hex.Substring($i * 2, 2), 16)
    }
    return ,$bytes
}

function Get-EsiCoEDetails([string]$Path) {
    $details = @{
        HasSdoInfo = $false
        SdoInfo = $false
        HasPdoAssign = $false
        PdoAssign = $false
        HasPdoConfig = $false
        PdoConfig = $false
    }

    if ([string]::IsNullOrWhiteSpace($Path) -or !(Test-Path $Path)) {
        return $details
    }

    $xmlText = Get-Content -Raw -Encoding UTF8 $Path
    $matches = [regex]::Matches($xmlText, "(?is)<CoE\b(?<attrs>[^>]*)>")
    foreach ($match in $matches) {
        $attrs = $match.Groups["attrs"].Value
        $foundAny = $false

        foreach ($name in @("SdoInfo", "PdoAssign", "PdoConfig")) {
            $attrMatch = [regex]::Match($attrs, "(?i)\b$name\s*=\s*`"(?<value>true|false|1|0)`"")
            if ($attrMatch.Success) {
                $value = $attrMatch.Groups["value"].Value
                $enabled = (($value -ieq "true") -or ($value -eq "1"))
                $details["Has$name"] = $true
                $details[$name] = $enabled
                $foundAny = $true
            }
        }

        if ($foundAny) {
            return $details
        }
    }

    return $details
}

function Get-NewLine([string]$Text) {
    if ($Text.Contains("`r`n")) {
        return "`r`n"
    }

    return "`n"
}

function Format-HexAttribute([uint32]$Value) {
    return ("#x{0:X8}" -f $Value)
}

function Format-LeHex([uint32]$Value, [int]$Bytes) {
    $parts = @()
    for ($i = 0; $i -lt $Bytes; $i++) {
        $parts += ("{0:X2}" -f (($Value -shr ($i * 8)) -band 0xFF))
    }

    return ($parts -join "")
}

function Format-ByteHex([byte[]]$Bytes) {
    return (($Bytes | ForEach-Object { "{0:X2}" -f $_ }) -join "")
}

function Set-TextRange([string]$Text, [int]$Index, [int]$Length, [string]$Value) {
    return $Text.Substring(0, $Index) + $Value + $Text.Substring($Index + $Length)
}

function Update-EsiRegexValues([string]$Pattern, [string]$NewValue, [string]$Name) {
    $matches = [regex]::Matches($script:esiText, $Pattern)
    if ($matches.Count -eq 0) {
        return
    }

    $changed = $false
    $oldValues = New-Object System.Collections.Generic.List[string]
    for ($i = $matches.Count - 1; $i -ge 0; $i--) {
        $valueGroup = $matches[$i].Groups["value"]
        $oldValue = $valueGroup.Value
        if ($oldValue -ne $NewValue) {
            $oldValues.Add($oldValue)
            $script:esiText = Set-TextRange $script:esiText $valueGroup.Index $valueGroup.Length $NewValue
            $changed = $true
        }
    }

    if ($changed) {
        $oldSummary = (($oldValues | Select-Object -Unique) -join ", ")
        $script:esiChanges.Add(("{0}: {1} -> {2}" -f $Name, $oldSummary, $NewValue))
    }
}

function Update-EsiIdentityDefault([string]$SubItemName, [string]$NewValue) {
    $object = [regex]::Match($script:esiText, "(?s)<Object>\s*<Index>#x1018</Index>.*?</Object>")
    if (!$object.Success) {
        return
    }

    $escapedName = [regex]::Escape($SubItemName)
    $match = [regex]::Match($object.Value, "(?s)<SubItem>\s*<Name>$escapedName</Name>\s*<Info>\s*<DefaultData>(?<value>.*?)</DefaultData>")
    if (!$match.Success) {
        return
    }

    $valueGroup = $match.Groups["value"]
    if ($valueGroup.Value -ne $NewValue) {
        $absoluteIndex = $object.Index + $valueGroup.Index
        $script:esiText = Set-TextRange $script:esiText $absoluteIndex $valueGroup.Length $NewValue
        $script:esiChanges.Add(("ESI Identity {0}: {1} -> {2}" -f $SubItemName, $valueGroup.Value, $NewValue))
    }
}

function Update-EsiElementText([string]$ElementName, [string]$NewValue, [string]$Name) {
    $escapedElement = [regex]::Escape($ElementName)
    $pattern = "(?s)<$escapedElement>(?<value>.*?)</$escapedElement>"
    Update-EsiRegexValues $pattern $NewValue $Name
}

function Update-EsiMailbox([hashtable]$Defines) {
    $match = [regex]::Match($script:esiText, "(?s)(?<indent>[ \t]*)<Mailbox\b[^>]*DataLinkLayer=`"true`"[^>]*>.*?</Mailbox>")
    if (!$match.Success) {
        return
    }

    $newLine = Get-NewLine $script:esiText
    $indent = $match.Groups["indent"].Value
    $childIndent = $indent + "`t"

    $mailboxSupported = Get-Define $Defines "MAILBOX_SUPPORTED" 1
    $coeSupported = Get-Define $Defines "COE_SUPPORTED" 0
    $foeSupported = Get-Define $Defines "FOE_SUPPORTED" 0
    $eoeSupported = Get-Define $Defines "EOE_SUPPORTED" 0
    $soeSupported = Get-Define $Defines "SOE_SUPPORTED" 0
    $completeAccess = Get-Define $Defines "COMPLETE_ACCESS_SUPPORTED" 0
    $completeAccessText = if ($completeAccess -ne 0) { "true" } else { "false" }

    $lines = New-Object System.Collections.Generic.List[string]
    $lines.Add($indent + '<Mailbox DataLinkLayer="true">')
    if ($mailboxSupported -ne 0) {
        if ($coeSupported -ne 0) {
            $lines.Add($childIndent + '<CoE SdoInfo="true" PdoAssign="true" PdoConfig="true" CompleteAccess="' + $completeAccessText + '" SegmentedSdo="true" />')
        }
        if ($foeSupported -ne 0) {
            $lines.Add($childIndent + '<FoE />')
        }
        if ($eoeSupported -ne 0) {
            $lines.Add($childIndent + '<EoE />')
        }
        if ($soeSupported -ne 0) {
            $lines.Add($childIndent + '<SoE />')
        }
    }
    $lines.Add($indent + '</Mailbox>')

    $newBlock = ($lines -join $newLine)
    if ($match.Value -ne $newBlock) {
        $script:esiText = Set-TextRange $script:esiText $match.Index $match.Length $newBlock
        $script:esiChanges.Add("ESI Mailbox protocols updated from ecat_def.h")
    }
}

function Update-EsiWithEcatDef([string]$Path, [hashtable]$Defines, [byte[]]$EepromData, [byte[]]$BootBytes) {
    $script:esiText = $null
    $script:esiChanges = New-Object System.Collections.Generic.List[string]

    if ([string]::IsNullOrWhiteSpace($Path) -or !(Test-Path $Path)) {
        return @{
            Text = $null
            Changes = $script:esiChanges
        }
    }

    $script:esiText = Get-Content -Raw -Encoding UTF8 $Path

    if ($Defines.ContainsKey("VENDOR_ID")) {
        $vendorId = [uint32]$Defines["VENDOR_ID"]
        Update-EsiRegexValues "(?s)<Vendor>\s*<Id>(?<value>.*?)</Id>" (Format-HexAttribute $vendorId) "ESI Vendor Id"
        Update-EsiIdentityDefault "Vendor ID" (Format-LeHex $vendorId 4)
    }
    if ($Defines.ContainsKey("PRODUCT_CODE")) {
        $productCode = [uint32]$Defines["PRODUCT_CODE"]
        Update-EsiRegexValues '(<Type\b[^>]*\bProductCode=")(?<value>[^"]*)(")' (Format-HexAttribute $productCode) "ESI Type ProductCode"
        Update-EsiIdentityDefault "Product Code" (Format-LeHex $productCode 4)
    }
    if ($Defines.ContainsKey("REVISION_NUMBER")) {
        $revisionNumber = [uint32]$Defines["REVISION_NUMBER"]
        Update-EsiRegexValues '(<Type\b[^>]*\bRevisionNo=")(?<value>[^"]*)(")' (Format-HexAttribute $revisionNumber) "ESI Type RevisionNo"
        Update-EsiIdentityDefault "Revision Number" (Format-LeHex $revisionNumber 4)
    }
    if ($Defines.ContainsKey("SERIAL_NUMBER")) {
        $serialNumber = [uint32]$Defines["SERIAL_NUMBER"]
        Update-EsiIdentityDefault "Serial number" (Format-LeHex $serialNumber 4)
    }

    Update-EsiMailbox $Defines

    if ($Defines.ContainsKey("ESC_EEPROM_SIZE")) {
        Update-EsiElementText "ByteSize" ([string]([uint32]$Defines["ESC_EEPROM_SIZE"])) "ESI EEPROM ByteSize"
    }
    # if ($Defines.ContainsKey("PREOPTIMEOUT")) {
    #     Update-EsiElementText "PreopTimeout" ([string]([uint32]$Defines["PREOPTIMEOUT"])) "ESI PreopTimeout"
    # }
    # if ($Defines.ContainsKey("SAFEOP2OPTIMEOUT")) {
    #     Update-EsiElementText "SafeopOpTimeout" ([string]([uint32]$Defines["SAFEOP2OPTIMEOUT"])) "ESI SafeopOpTimeout"
    # }

    if ($null -ne $EepromData -and $EepromData.Length -ge 10) {
        $configBytes = New-Object byte[] 10
        [Array]::Copy($EepromData, 0, $configBytes, 0, 10)
        Update-EsiElementText "ConfigData" (Format-ByteHex $configBytes) "ESI EEPROM ConfigData"
    }

    if ($null -ne $BootBytes) {
        Update-EsiElementText "BootStrap" (Format-ByteHex $BootBytes) "ESI EEPROM BootStrap"
    }

    return @{
        Text = $script:esiText
        Changes = $script:esiChanges
    }
}

function Format-EepromHeader([byte[]]$Data) {
    $lines = @()
    $lines += "/*"
    $lines += "The EEPROM data is generated/updated by SSC/Tools/Sync-EepromWithEcatDef.ps1."
    $lines += "Source configuration: SSC/Src/ecat_def.h"
    $lines += "*/"
    $lines += "unsigned char aEepromData[] = {"

    for ($offset = 0; $offset -lt $Data.Length; $offset += 16) {
        $end = [Math]::Min($offset + 15, $Data.Length - 1)
        $lineBytes = for ($i = $offset; $i -le $end; $i++) {
            "0x{0:X2}" -f $Data[$i]
        }

        $line = ($lineBytes -join ",")
        if ($end -lt ($Data.Length - 1)) {
            $line += ","
        }
        $lines += $line
    }

    $lines += "};"
    return ($lines -join "`r`n") + "`r`n"
}

$defines = Read-Defines $EcatDefPath
$eeprom = Read-EepromBytes $EepromPath
$eepromChanges = New-Object System.Collections.Generic.List[string]

$identityMap = @(
    @{ Name = "VENDOR_ID"; Offset = 0x10 },
    @{ Name = "PRODUCT_CODE"; Offset = 0x14 },
    @{ Name = "REVISION_NUMBER"; Offset = 0x18 },
    @{ Name = "SERIAL_NUMBER"; Offset = 0x1C }
)

foreach ($item in $identityMap) {
    if ($defines.ContainsKey($item.Name)) {
        $old = [BitConverter]::ToUInt32($eeprom, $item.Offset)
        $new = [uint32]$defines[$item.Name]
        if ($old -ne $new) {
            Write-U32LE $eeprom $item.Offset $new
            $eepromChanges.Add(("{0}: 0x{1:X8} -> 0x{2:X8}" -f $item.Name, $old, $new))
        }
    }
}

$general = Find-Category $eeprom 0x001E
if ($null -eq $general) {
    throw "EEPROM General category 0x001E was not found."
}

$payload = [int]$general.Payload
if ($general.Bytes -lt 12) {
    throw "EEPROM General category is too short."
}

$coeSupported = Get-Define $defines "COE_SUPPORTED" 0
$foeSupported = Get-Define $defines "FOE_SUPPORTED" 0
$eoeSupported = Get-Define $defines "EOE_SUPPORTED" 0
$soeSupported = Get-Define $defines "SOE_SUPPORTED" 0
$completeAccess = Get-Define $defines "COMPLETE_ACCESS_SUPPORTED" 0
$mailboxSupported = Get-Define $defines "MAILBOX_SUPPORTED" 1
$esiCoEDetails = Get-EsiCoEDetails $EsiPath

# ETG EEPROM General category layout used by SSC Tool:
# byte +5: CoE details, byte +6: FoE details, byte +7: EoE details, byte +8: SoE channels/details.
# CoE details bits used here: bit0 SDO, bit1 SDO Info, bit2 PDO Assign,
# bit3 PDO Configuration, bit5 Complete Access.
$coeOffset = $payload + 5
$oldCoE = $eeprom[$coeOffset]
if ($coeSupported -ne 0) {
    $newCoE = $oldCoE -bor 0x01
    if ($esiCoEDetails.HasSdoInfo) {
        if ($esiCoEDetails.SdoInfo) {
            $newCoE = $newCoE -bor 0x02
        } else {
            $newCoE = $newCoE -band 0xFD
        }
    }
    if ($esiCoEDetails.HasPdoAssign) {
        if ($esiCoEDetails.PdoAssign) {
            $newCoE = $newCoE -bor 0x04
        } else {
            $newCoE = $newCoE -band 0xFB
        }
    }
    if ($esiCoEDetails.HasPdoConfig) {
        if ($esiCoEDetails.PdoConfig) {
            $newCoE = $newCoE -bor 0x08
        } else {
            $newCoE = $newCoE -band 0xF7
        }
    }
    if ($completeAccess -ne 0) {
        $newCoE = $newCoE -bor 0x20
    } else {
        $newCoE = $newCoE -band 0xDF
    }
} else {
    $newCoE = 0
}
if ($oldCoE -ne $newCoE) {
    $eeprom[$coeOffset] = [byte]$newCoE
    $eepromChanges.Add(("General.CoE details: 0x{0:X2} -> 0x{1:X2}" -f $oldCoE, $newCoE))
}

$protocolFields = @(
    @{ Name = "General.FoE details"; Offset = $payload + 6; Enabled = $foeSupported },
    @{ Name = "General.EoE details"; Offset = $payload + 7; Enabled = $eoeSupported },
    @{ Name = "General.SoE details"; Offset = $payload + 8; Enabled = $soeSupported }
)

foreach ($field in $protocolFields) {
    $old = $eeprom[$field.Offset]
    $new = if ($field.Enabled -ne 0) { [byte]1 } else { [byte]0 }
    if ($old -ne $new) {
        $eeprom[$field.Offset] = $new
        $eepromChanges.Add(("{0}: 0x{1:X2} -> 0x{2:X2}" -f $field.Name, $old, $new))
    }
}

$mailboxProtocolsOffset = 0x38
$oldMailboxProtocols = Read-U16LE $eeprom $mailboxProtocolsOffset
$newMailboxProtocols = [uint32]0
if ($mailboxSupported -ne 0) {
    if ($eoeSupported -ne 0) { $newMailboxProtocols = $newMailboxProtocols -bor 0x0002 }
    if ($coeSupported -ne 0) { $newMailboxProtocols = $newMailboxProtocols -bor 0x0004 }
    if ($foeSupported -ne 0) { $newMailboxProtocols = $newMailboxProtocols -bor 0x0008 }
    if ($soeSupported -ne 0) { $newMailboxProtocols = $newMailboxProtocols -bor 0x0010 }
}
if ($oldMailboxProtocols -ne $newMailboxProtocols) {
    Write-U16LE $eeprom $mailboxProtocolsOffset $newMailboxProtocols
    $eepromChanges.Add(("Mailbox protocols: 0x{0:X4} -> 0x{1:X4}" -f $oldMailboxProtocols, $newMailboxProtocols))
}

$bootstrapSupported = Get-Define $defines "BOOTSTRAPMODE_SUPPORTED" 0
if (($bootstrapSupported -ne 0) -and ($foeSupported -ne 0)) {
    $bootBytes = Get-BootstrapBytesFromEsi $EsiPath
    if ($null -eq $bootBytes) {
        $bootBytes = New-Object byte[] 8
        [Array]::Copy($eeprom, 0x30, $bootBytes, 0, 8)
    }
} else {
    $bootBytes = New-Object byte[] 8
}

$bootstrapOffset = 0x28
for ($i = 0; $i -lt 8; $i++) {
    $old = $eeprom[$bootstrapOffset + $i]
    $new = $bootBytes[$i]
    if ($old -ne $new) {
        $eeprom[$bootstrapOffset + $i] = $new
    }
}

$oldBootstrap = ((Read-EepromBytes $EepromPath)[$bootstrapOffset..($bootstrapOffset + 7)] | ForEach-Object { "{0:X2}" -f $_ }) -join ""
$newBootstrap = ($eeprom[$bootstrapOffset..($bootstrapOffset + 7)] | ForEach-Object { "{0:X2}" -f $_ }) -join ""
if ($oldBootstrap -ne $newBootstrap) {
    $eepromChanges.Add(("Bootstrap mailbox: {0} -> {1}" -f $oldBootstrap, $newBootstrap))
}

$esiResult = Update-EsiWithEcatDef $EsiPath $defines $eeprom $bootBytes
$esiChanges = $esiResult.Changes

if (($eepromChanges.Count -eq 0) -and ($esiChanges.Count -eq 0)) {
    Write-Host "ESI and eeprom.h are already aligned with ecat_def.h for supported fields."
    exit 0
}

if ($eepromChanges.Count -gt 0) {
    Write-Host "EEPROM updates:"
    foreach ($change in $eepromChanges) {
        Write-Host "  - $change"
    }
}

if ($esiChanges.Count -gt 0) {
    Write-Host "ESI updates:"
    foreach ($change in $esiChanges) {
        Write-Host "  - $change"
    }
}

if ($WhatIf) {
    Write-Host "WhatIf set; no files were written."
    exit 0
}

if ($eepromChanges.Count -gt 0) {
    $newText = Format-EepromHeader $eeprom
    Set-Content -Path $EepromPath -Value $newText -Encoding ASCII -NoNewline
    Write-Host "Updated $EepromPath"
}

if ($esiChanges.Count -gt 0) {
    $utf8NoBom = New-Object System.Text.UTF8Encoding -ArgumentList $false
    [System.IO.File]::WriteAllText($EsiPath, $esiResult.Text, $utf8NoBom)
    Write-Host "Updated $EsiPath"
}
