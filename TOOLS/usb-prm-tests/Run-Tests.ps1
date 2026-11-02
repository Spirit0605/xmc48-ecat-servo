param(
    [string]$IarRoot = 'C:\Program Files (x86)\IAR Systems\Embedded Workbench 8.3',
    [switch]$SkipBuild
)
$ErrorActionPreference = 'Stop'
$usbRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$usbOut = Join-Path $usbRoot 'outputs\usb_prm_tests'
$null = New-Item -ItemType Directory -Path $usbOut -Force
if (-not $SkipBuild) {
    & (Join-Path $IarRoot 'common\bin\iarbuild.exe') (Join-Path $usbRoot 'XMC4800ServoMotor.ewp') -make Debug -log warnings -parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'Firmware build failed' }
}
$usbArm = Join-Path $IarRoot 'arm\bin'
$usbArgs = @('--cpu','Cortex-M4','--fpu','VFPv4_sp','--endian','little','--debug','-e','-DXMC4800_E196x2048')
foreach ($usbInclude in @('','SSC\Src','SSC\Generated','User','User\Parameter','Libraries\XMCLib\inc','Libraries\CMSIS\Include','Libraries\CMSIS\Infineon\XMC4800_series\Include','Dave\Generated','Libraries')) {
    $usbArgs += @('-I', (Join-Path $usbRoot $usbInclude))
}
$usbObject = Join-Path $usbOut 'test_usb_prm.o'
& (Join-Path $usbArm 'iccarm.exe') (Join-Path $PSScriptRoot 'test_usb_prm.c') @usbArgs -o $usbObject
if ($LASTEXITCODE -ne 0) { throw 'USB test compilation failed' }
[xml]$usbProject = [IO.File]::ReadAllText((Join-Path $usbRoot 'XMC4800ServoMotor.ewp'))
$usbSourceNames = @($usbProject.SelectNodes('//file/name') | ForEach-Object {
    if ($_.InnerText.EndsWith('.c')) { [IO.Path]::GetFileNameWithoutExtension($_.InnerText) + '.o' }
})
$usbObjects = @(Get-ChildItem -LiteralPath (Join-Path $usbRoot 'Debug\Obj') -Filter '*.o' |
    Where-Object { $_.Name -in $usbSourceNames -and $_.Name -ne 'main.o' } |
    Select-Object -ExpandProperty FullName)
$usbElf = Join-Path $usbOut 'test_usb_prm.elf'
& (Join-Path $usbArm 'ilinkarm.exe') $usbObject @usbObjects (Join-Path $usbRoot 'User\XMC4800ServoMotor.a') --config (Join-Path $usbRoot 'XMC4800xxxxx2048_IAP.icf') --semihosting --entry __iar_program_start -o $usbElf
if ($LASTEXITCODE -ne 0) { throw 'USB test link failed' }
$usbLog = & (Join-Path $IarRoot 'common\bin\CSpyBat.exe') (Join-Path $usbArm 'armproc.dll') (Join-Path $usbArm 'armsim2.dll') $usbElf --plugin (Join-Path $usbArm 'armbat.dll') --timeout 30000 --backend --cpu Cortex-M4 --fpu VFPv4_sp --endian little 2>&1
$usbExit = $LASTEXITCODE
$usbLog | Tee-Object -FilePath (Join-Path $usbOut 'results.log')
if ($usbExit -ne 0 -or ($usbLog -join "`n") -notmatch 'USB_PRM_TESTS checks=\d+ failures=0') {
    throw 'USB simulator tests failed or did not complete'
}
