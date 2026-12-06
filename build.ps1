[CmdletBinding()]
param([string]$Zig='zig',[string]$Python='python',[switch]$WindowsScalingFix)
$ErrorActionPreference='Stop'
$build=Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force -Path $build | Out-Null
$source='TraktorNativeTokens.c'
$dll='TraktorNativeTokens.dll'
$template='traktor-4.5.1-build21.patch.gz'
$payloadName='patch.bin.gz'
$manifest='patcher-admin.manifest'
if($WindowsScalingFix){
 $source='TraktorWinUiScaling.c'
 $dll='TraktorWinUiScaling.dll'
 $template='traktor-windows-scaling-4.5.1-build21.patch.gz'
 $payloadName='scaling-patch.bin.gz'
 $manifest='scaling-patcher-admin.manifest'
}
$native=Join-Path $build $dll
& $Zig cc -shared -O2 -o $native (Join-Path $PSScriptRoot "src\$source") -luser32
if($LASTEXITCODE -ne 0){throw 'Native DLL build failed.'}
$payload=Join-Path $build $payloadName
& $Python (Join-Path $PSScriptRoot 'tools\prepare_payload.py') (Join-Path $PSScriptRoot "resources\$template") $native $payload
if($LASTEXITCODE -ne 0){throw 'Patch payload preparation failed.'}
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if(-not(Test-Path -LiteralPath $compiler)){throw 'The .NET Framework C# compiler was not found.'}
$variants=@(
 @{Name='TraktorDynamicPatcher.exe';Defines=@()},
 @{Name='TraktorInterfaceScalingPatcher.exe';Defines=@('/define:SCALING_ONLY')}
)
$sources=@((Join-Path $PSScriptRoot 'src\TraktorDynamicPatcher.cs'))
if($WindowsScalingFix){
 $variants=@(@{Name='TraktorWindowsScalingFix.exe';Defines=@('/define:DEDICATED_SCALING')})
 $sources+=Join-Path $PSScriptRoot 'src\TraktorScalingPatcherWindow.cs'
}
foreach($variant in $variants){
 $result=Join-Path $build $variant.Name
 $defines=$variant.Defines
 & $compiler /nologo /codepage:65001 @defines /target:winexe /platform:x64 /optimize+ "/out:$result" "/win32manifest:$(Join-Path $PSScriptRoot "resources\$manifest")" "/resource:$payload,patch" "/resource:$native,extension" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:System.Core.dll @sources
 if($LASTEXITCODE -ne 0){throw "Patcher build failed: $($variant.Name)"}
 Get-FileHash -LiteralPath $result -Algorithm SHA256 | Format-List
}
