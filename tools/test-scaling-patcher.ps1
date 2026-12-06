[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$OriginalExe,
      [Parameter(Mandatory=$true)][string]$PreviousPatcher)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$standalone=[Reflection.Assembly]::LoadFile((Join-Path $repo 'build\TraktorInterfaceScalingPatcher.exe'))
$combined=[Reflection.Assembly]::LoadFile((Join-Path $repo 'build\TraktorDynamicPatcher.exe'))
$previous=[Reflection.Assembly]::LoadFile((Resolve-Path -LiteralPath $PreviousPatcher).Path)
function Read-Resource($assembly,[string]$name){
 $stream=$assembly.GetManifestResourceStream($name)
 $output=New-Object IO.MemoryStream
 try{$stream.CopyTo($output);return ,$output.ToArray()}finally{$stream.Dispose();$output.Dispose()}
}
foreach($name in 'patch','extension'){
 if([Convert]::ToBase64String((Read-Resource $standalone $name)) -ne [Convert]::ToBase64String((Read-Resource $combined $name))){
  throw "Installer payloads disagree: $name"
 }
}
$scalingCore=$standalone.GetType('PatcherCore')
$combinedCore=$combined.GetType('PatcherCore')
$fixture=Join-Path $repo ('test-work\scaling-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixture | Out-Null
$exe=Join-Path $fixture $scalingCore::ExeName
$dll=Join-Path $fixture $scalingCore::DllName
$config=Join-Path $fixture $scalingCore::FeaturesName
$backup=Join-Path $fixture $scalingCore::BackupName
Copy-Item -LiteralPath $OriginalExe -Destination $exe
$original=$scalingCore::Hash($exe)
if($original -ne $scalingCore::Payload.OriginalHash){throw 'Unexpected original executable'}
$oldDll=[byte[]](Read-Resource $previous 'extension')
[IO.File]::WriteAllBytes($dll,$oldDll)
[IO.File]::WriteAllText($backup,'Invalid backup for rollback test')
try{
 $scalingCore::SetScaling($fixture,$true) | Out-Null
 throw 'Expected refusal for an invalid backup'
}catch{
 if($_.Exception.Message -notmatch 'original-executable copy does not match'){throw}
}
if((Test-Path -LiteralPath $config) -or $scalingCore::Hash($exe) -ne $original){
 throw 'Failed installation changed the configuration or executable'
}
Remove-Item -LiteralPath $backup
'PASS: invalid backup refusal rolled back the feature configuration.'


function Check-Selection([int]$expected){
 if($scalingCore::GetInstalledFeatures($fixture) -ne $expected){throw "Expected selected features $expected"}
 if($scalingCore::Hash($exe) -ne $scalingCore::Payload.PatchedHash){throw 'Unexpected patched executable hash'}
 if($scalingCore::Hash($dll) -ne $scalingCore::Payload.DllHash){throw 'Unexpected shared DLL hash'}
 if($scalingCore::Hash($backup) -ne $original){throw 'Original backup was changed'}
}
$scalingCore::SetScaling($fixture,$true) | Out-Null
Check-Selection 4
 'PASS: standalone clean install enables only Interface Scaling and replaces a recognized stale DLL.'
[IO.File]::WriteAllBytes($dll,$oldDll)
$scalingCore::SetScaling($fixture,$true) | Out-Null
Check-Selection 4
'PASS: standalone upgrades the previous DLL with scaling already enabled.'

$combinedCore::Apply($fixture,3) | Out-Null
Check-Selection 3
foreach($mask in 1,2,3){
 $combinedCore::Apply($fixture,$mask) | Out-Null
 $scalingCore::SetScaling($fixture,$true) | Out-Null
 Check-Selection ($mask -bor 4)
 $scalingCore::SetScaling($fixture,$false) | Out-Null
 Check-Selection $mask
}
'PASS: enabling and disabling standalone scaling preserves each combined feature selection.'

$combinedCore::Apply($fixture,4) | Out-Null
$scalingCore::SetScaling($fixture,$false) | Out-Null
if((Test-Path -LiteralPath $dll) -or (Test-Path -LiteralPath $config) -or $scalingCore::Hash($exe) -ne $original){
 throw 'Scaling-only removal did not restore the original installation'
}
'PASS: removing the only active feature restores the original executable byte for byte.'
