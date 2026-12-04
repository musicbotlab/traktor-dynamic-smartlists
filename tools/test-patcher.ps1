[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$OriginalExe)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot
$patcher=Join-Path $repo 'build\TraktorDynamicPatcher.exe'
if(-not(Test-Path -LiteralPath $patcher)){throw 'Run build.ps1 first.'}
if((Get-FileHash -LiteralPath $OriginalExe).Hash -ne '1B4DB54AB51D63E1F662971C74B3F37E75DF7C19291844F5AC7EC8CCC04373BA'){throw 'Supply the unmodified Traktor 4.5.1 build 21 executable, or its saved original copy.'}
[Reflection.Assembly]::LoadFile($patcher) | Out-Null
$test=Join-Path $repo ('test-work\'+[Guid]::NewGuid().ToString('N'))
[PatcherCore]::SelfTest($test,(Resolve-Path -LiteralPath $OriginalExe).Path)
Write-Output "Test files retained under: $test"
