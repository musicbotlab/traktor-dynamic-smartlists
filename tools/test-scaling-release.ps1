[CmdletBinding()]
param(
 [Parameter(Mandatory=$true)][string]$OriginalExe,
 [Parameter(Mandatory=$true)][string]$CombinedExe
)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$dedicated=[Reflection.Assembly]::LoadFile((Join-Path $repo 'build\TraktorWindowsScalingFix.exe')).GetType('PatcherCore')
$combined=[Reflection.Assembly]::LoadFile((Join-Path $repo 'build\TraktorDynamicPatcher.exe')).GetType('PatcherCore')
$fixture=Join-Path $repo ('test-work\scaling-release-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixture | Out-Null
$exe=Join-Path $fixture $dedicated::ExeName
$dll=Join-Path $fixture $dedicated::DllName
$backup=Join-Path $fixture $dedicated::BackupName
$config=Join-Path $fixture 'TraktorExtensions.ini'
$combinedDll=Join-Path $fixture 'TraktorNativeTokens.dll'
Copy-Item -LiteralPath $OriginalExe -Destination $exe
if($dedicated::DllName -eq $combined::DllName -or $dedicated::Payload.PatchedHash -eq $combined::Payload.PatchedHash){
 throw 'Expected separate loaders and DLL names'
}
$original=$dedicated::Payload.OriginalHash
$dedicated::Apply($fixture) | Out-Null
if($dedicated::Hash($exe) -ne $dedicated::Payload.PatchedHash -or
   $dedicated::Hash($dll) -ne $dedicated::Payload.DllHash -or
   $dedicated::Hash($backup) -ne $original -or
   (Test-Path -LiteralPath $config) -or (Test-Path -LiteralPath $combinedDll)){
 throw 'Invalid scaling-only install'
}
if($combined::Status($fixture).Supported){throw 'Combined patcher accepted a dedicated installation'}
'PASS: dedicated install uses its own loader and DLL, without combined configuration.'
$dedicated::Remove($fixture) | Out-Null
if($dedicated::Hash($exe) -ne $original -or (Test-Path -LiteralPath $dll)){
 throw 'Scaling removal failed to restore original bytes'
}
'PASS: dedicated removal restores the original executable byte for byte.'
if($combined::Hash($CombinedExe) -ne $combined::Payload.PatchedHash){throw 'Expected a verified combined executable fixture'}
Copy-Item -LiteralPath $CombinedExe -Destination $exe -Force
$combinedHash=$combined::Payload.PatchedHash
if($dedicated::Status($fixture).Supported){throw 'Dedicated patcher accepted a combined installation'}
try{
 $dedicated::Apply($fixture) | Out-Null
 throw 'Expected combined-patch refusal'
}catch{if($_.Exception.Message -notmatch 'combined Traktor Extensions patch'){throw}}
try{
 $dedicated::Remove($fixture) | Out-Null
 throw 'Expected combined-patch removal refusal'
}catch{if($_.Exception.Message -notmatch 'combined Traktor Extensions patch'){throw}}
if($combined::Hash($exe) -ne $combinedHash -or (Test-Path -LiteralPath $dll) -or (Test-Path -LiteralPath $config)){
 throw 'Combined installation was modified'
}
'PASS: each edition rejects the other loader, and the dedicated patcher leaves the combined installation intact.'
