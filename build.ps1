[CmdletBinding()]
param([string]$Zig='zig',[string]$Python='python')
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force -Path $build | Out-Null
$native=Join-Path $build 'TraktorNativeTokens.dll'
& $Zig cc -shared -O2 -o $native (Join-Path $PSScriptRoot 'src\TraktorNativeTokens.c') -luser32
if($LASTEXITCODE -ne 0){throw 'Native DLL build failed.'}
$payload=Join-Path $build 'patch.bin.gz'
& $Python (Join-Path $PSScriptRoot 'tools\prepare_payload.py') (Join-Path $PSScriptRoot 'resources\traktor-4.5.1-build21.patch.gz') $native $payload
if($LASTEXITCODE -ne 0){throw 'Patch payload preparation failed.'}
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if(-not(Test-Path -LiteralPath $compiler)){throw 'The .NET Framework C# compiler was not found.'}
$result=Join-Path $build 'TraktorDynamicPatcher.exe'
& $compiler /nologo /target:winexe /platform:x64 /optimize+ "/out:$result" "/win32manifest:$(Join-Path $PSScriptRoot 'resources\patcher-admin.manifest')" "/resource:$payload,patch" "/resource:$native,extension" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:System.Core.dll (Join-Path $PSScriptRoot 'src\TraktorDynamicPatcher.cs')
if($LASTEXITCODE -ne 0){throw 'Patcher build failed.'}
Get-FileHash -LiteralPath $result -Algorithm SHA256 | Format-List
Write-Output "Built standalone patcher: $result"
