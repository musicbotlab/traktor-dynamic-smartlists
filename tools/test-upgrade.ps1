[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$OriginalExe,[Parameter(Mandatory=$true)][string]$PreviousPatcher)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
[Reflection.Assembly]::LoadFile((Join-Path $repo 'build\TraktorDynamicPatcher.exe')) | Out-Null
$supported=@('216842491d8ac3a3d40dd9313ffbba1f4443ba738ac763ea92935ccfdb4d7425','1be9fa9e009c3a628d61a4b828259756504fbb7ddf160cbd01c89043c8a95cc6')
if((Get-FileHash -LiteralPath $PreviousPatcher).Hash -notin $supported){throw 'Supply the published v0.1.0 or v0.2.0 patcher.'}
$previous=[Reflection.Assembly]::LoadFile((Resolve-Path -LiteralPath $PreviousPatcher).Path)
$stream=$previous.GetManifestResourceStream('extension');$bytes=New-Object IO.MemoryStream
try{$stream.CopyTo($bytes);$oldDll=$bytes.ToArray()}finally{$stream.Dispose();$bytes.Dispose()}
$test=Join-Path $repo ('test-work\upgrade-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $test | Out-Null
$exe=Join-Path $test ([PatcherCore]::ExeName);$dll=Join-Path $test ([PatcherCore]::DllName);$backup=Join-Path $test ([PatcherCore]::BackupName)
Copy-Item -LiteralPath $OriginalExe -Destination $exe
[PatcherCore]::Apply($test) | Out-Null
[IO.File]::WriteAllBytes($dll,$oldDll)
$exeHash=[PatcherCore]::Hash($exe);$backupHash=[PatcherCore]::Hash($backup)
if(-not [PatcherCore]::Status($test).UpdateAvailable){throw 'Previous release not detected'}
[PatcherCore]::Apply($test) | Out-Null
if([PatcherCore]::Status($test).UpdateAvailable -or [PatcherCore]::Hash($dll) -ne [PatcherCore]::Payload.DllHash){throw 'DLL update failed'}
if([PatcherCore]::Hash($exe) -ne $exeHash -or [PatcherCore]::Hash($backup) -ne $backupHash){throw 'Upgrade changed executable or original backup'}
[PatcherCore]::Remove($test) | Out-Null
if([PatcherCore]::Hash($exe) -ne [PatcherCore]::Payload.OriginalHash -or (Test-Path -LiteralPath $dll)){throw 'Removal after upgrade failed'}
[PatcherCore]::Apply($test) | Out-Null
[IO.File]::WriteAllBytes($dll,$oldDll)
[PatcherCore]::Remove($test) | Out-Null
if([PatcherCore]::Hash($exe) -ne [PatcherCore]::Payload.OriginalHash){throw 'Previous DLL removal failed'}
'PASS: previous-release detection, DLL upgrade, unchanged EXE/backup, removal after upgrade and previous-DLL removal.'
