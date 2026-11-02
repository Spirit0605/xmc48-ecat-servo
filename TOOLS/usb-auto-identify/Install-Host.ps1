param([string]$HostRoot = 'E:\zhuomian\xmc48_ws\gitclone\union_drive_tool')
$ErrorActionPreference = 'Stop'
$expected = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'original-sha256.json') -Raw | ConvertFrom-Json
foreach ($entry in $expected.PSObject.Properties) {
    $target = Join-Path $HostRoot $entry.Name
    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.Value) {
        throw "上位机文件已发生变化，停止安装以保护现有修改：$target"
    }
}
foreach ($name in @('usb_port_discovery.py', 'tests\test_usb_port_discovery.py')) {
    if (Test-Path -LiteralPath (Join-Path $HostRoot $name)) { throw "目标已存在，停止安装：$name" }
}
foreach ($name in @('usb_parameter_client.py', 'usb_parameter_window.py', 'usb_port_discovery.py')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination (Join-Path $HostRoot $name)
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'test_usb_port_discovery.py') -Destination (Join-Path $HostRoot 'tests\test_usb_port_discovery.py')
