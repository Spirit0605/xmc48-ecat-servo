param([string]$IarRoot='C:\Program Files (x86)\IAR Systems\Embedded Workbench 8.3')
$ErrorActionPreference='Stop'
$testRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$testOut=Join-Path $testRoot 'outputs\ssc_migration_stage1\simulator'
New-Item -ItemType Directory -Path $testOut -Force | Out-Null
$testArm=Join-Path $IarRoot 'arm\bin'
$testArgs=@('--cpu','Cortex-M4','--fpu','VFPv4_sp','--endian','little','--debug','-e','-DXMC4800_E196x2048')
foreach($include in @('','SSC\Src','SSC\Generated','User','User\Parameter','TOOLS\prmgen\output\generated','Libraries\XMCLib\inc','Libraries\CMSIS\Include','Libraries\CMSIS\Infineon\XMC4800_series\Include','Dave\Generated','Libraries')) {
    $testArgs+=@('-I',(Join-Path $testRoot $include))
}
$testObj=Join-Path $testOut 'test_dictionary.o'
& (Join-Path $testArm 'iccarm.exe') (Join-Path $PSScriptRoot 'test_dictionary.c') @testArgs -o $testObj
if($LASTEXITCODE -ne 0){throw 'Test compilation failed'}
[xml]$testProject=[IO.File]::ReadAllText((Join-Path $testRoot 'XMC4800ServoMotor.ewp'))
$testNames=@($testProject.SelectNodes('//file/name') | ForEach-Object { if($_.InnerText.EndsWith('.c')){[IO.Path]::GetFileNameWithoutExtension($_.InnerText)+'.o'} })
$testObjects=@(Get-ChildItem -LiteralPath (Join-Path $testRoot 'Debug\Obj') -Filter '*.o' | Where-Object {$_.Name -in $testNames -and $_.Name -ne 'main.o'} | Select-Object -ExpandProperty FullName)
$testElf=Join-Path $testOut 'test_dictionary.elf'
& (Join-Path $testArm 'ilinkarm.exe') $testObj @testObjects (Join-Path $testRoot 'User\XMC4800ServoMotor.a') --config (Join-Path $testRoot 'XMC4800xxxxx2048_IAP.icf') --semihosting --entry __iar_program_start -o $testElf
if($LASTEXITCODE -ne 0){throw 'Test link failed'}
$testLog=& (Join-Path $IarRoot 'common\bin\CSpyBat.exe') (Join-Path $testArm 'armproc.dll') (Join-Path $testArm 'armsim2.dll') $testElf --plugin (Join-Path $testArm 'armbat.dll') --timeout 30000 --backend --cpu Cortex-M4 --fpu VFPv4_sp --endian little 2>&1
$testExit=$LASTEXITCODE
$testLog | Tee-Object -FilePath (Join-Path $testOut 'results.log')
if($testExit -ne 0 -or ($testLog -join "\n") -notmatch 'SSC_MIGRATION_TESTS checks=\d+ failures=0'){throw 'Simulator tests failed or did not complete'}
