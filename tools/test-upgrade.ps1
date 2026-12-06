[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$OriginalExe,[Parameter(Mandatory=$true)][string]$PreviousPatcher,[ValidateRange(1,7)][int]$Features=3)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
[Reflection.Assembly]::LoadFile((Join-Path $repo 'build\TraktorDynamicPatcher.exe')) | Out-Null
$supported=@('dd3c62f177846f081e2997e653b57b90090df05b54b9aee94889aff253756d6c','365ff321ea33cd7f1c8b92e2f509a101a015ef4a95d09371dfc893738f0a5533','b013e3832e763960435a5d7320e065798ae635cd346bd74da33cfc6b87b38655','da8e77e3fb2e8451fc8870bf709b390a27e22a9dd8a4749c092d0a559091743c','a9222d8c588b08fc21544bdfd221f7c67dcca296e7c42ad16a0edf64f7d14f59','92a916219f1b1919ac29cc1785d721bb11628d1553092c4b85920e1b99a8fdbc','c9a81c5b8cd23befd86055e32f02b3a90836699fd31413eb809fb2ed164d7d38','96c73f7b196e5e58f6c18b065fca99b8a0eb459c2786a4663cf2692d173ff2db','6246175653cdcf684d328aeac5b075a268742abce6f117a0dc0e920b1ff3cde8','a3f7ea9bdcd81e845a7eb1f3fd12fb2444757ce8a26534fcde20007749784eca','216842491d8ac3a3d40dd9313ffbba1f4443ba738ac763ea92935ccfdb4d7425','1be9fa9e009c3a628d61a4b828259756504fbb7ddf160cbd01c89043c8a95cc6')
$supported+=@('ca4efd8620972bdc33694b599b2cd477c6706df69a95468bd0ff9e64f15c8edd')
$supported+=@('acd65a27f03a9938e371391505d2c4730b06edc3412570066c631e6f27f031fc')
$supported+=@('f069b1210bb49e05c96bdd8e8718242e81d8d17676b544723b3a1fbf9bd624b5')
$supported+=@('7b5819ac3f2be3862763999b27e705eb875f7586cb0812e8d3fd8ed8e125726c')
$supported+=@('7d5c15d6f9bb45cc1f1c9f5136f1b1d774d12da370889d4257145fb4e8351408')
if((Get-FileHash -LiteralPath $PreviousPatcher).Hash -notin $supported){throw 'Supply a recognized published patcher, including v0.5.1.'}
$previous=[Reflection.Assembly]::LoadFile((Resolve-Path -LiteralPath $PreviousPatcher).Path)
$stream=$previous.GetManifestResourceStream('extension');$bytes=New-Object IO.MemoryStream
try{$stream.CopyTo($bytes);$oldDll=$bytes.ToArray()}finally{$stream.Dispose();$bytes.Dispose()}
$test=Join-Path $repo ('test-work\upgrade-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $test | Out-Null
$exe=Join-Path $test ([PatcherCore]::ExeName);$dll=Join-Path $test ([PatcherCore]::DllName);$backup=Join-Path $test ([PatcherCore]::BackupName)
Copy-Item -LiteralPath $OriginalExe -Destination $exe
[PatcherCore]::Apply($test,$Features) | Out-Null
[IO.File]::WriteAllBytes($dll,$oldDll)
$exeHash=[PatcherCore]::Hash($exe);$backupHash=[PatcherCore]::Hash($backup)
$config=Join-Path $test ([PatcherCore]::FeaturesName);$configHash=[PatcherCore]::Hash($config)
if(-not [PatcherCore]::Status($test).UpdateAvailable){throw 'Previous release not detected'}
[PatcherCore]::Apply($test) | Out-Null
if([PatcherCore]::Status($test).UpdateAvailable -or [PatcherCore]::Hash($dll) -ne [PatcherCore]::Payload.DllHash){throw 'DLL update failed'}
if([PatcherCore]::Hash($config) -ne $configHash -or [PatcherCore]::GetFeatures($test) -ne $Features){throw 'Upgrade changed feature selections'}
if([PatcherCore]::Hash($exe) -ne $exeHash -or [PatcherCore]::Hash($backup) -ne $backupHash){throw 'Upgrade changed executable or original backup'}
[PatcherCore]::Remove($test) | Out-Null
if([PatcherCore]::Hash($exe) -ne [PatcherCore]::Payload.OriginalHash -or (Test-Path -LiteralPath $dll)){throw 'Removal after upgrade failed'}
[PatcherCore]::Apply($test,$Features) | Out-Null
[IO.File]::WriteAllBytes($dll,$oldDll)
[PatcherCore]::Remove($test) | Out-Null
if([PatcherCore]::Hash($exe) -ne [PatcherCore]::Payload.OriginalHash){throw 'Previous DLL removal failed'}
'PASS: previous-release detection, DLL upgrade, unchanged EXE/backup/feature selections, removal after upgrade and previous-DLL removal.'
