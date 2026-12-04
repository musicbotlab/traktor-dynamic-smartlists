# Build from source

You do not need to build anything to use the extension. Download the standalone patcher from Releases instead.

## Requirements

- Windows x64.
- Zig C compiler. The initial version was built with Zig 0.17.1.
- Python 3, using only its standard library.
- The .NET Framework C# compiler at `C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe`.

## Build

From PowerShell in the repository:

```powershell
.\build.ps1
```

If Zig or Python is not on PATH:

```powershell
.\build.ps1 -Zig 'C:\Tools\zig\zig.exe' -Python 'C:\Tools\Python\python.exe'
```

The standalone result is `build\TraktorDynamicPatcher.exe`. Its DLL and patch data are embedded. Nothing else in the build folder is needed for distribution.

The executable delta is in `resources`. Building the patcher does not require, read or distribute a complete Native Instruments executable. The payload's DLL hash is regenerated for each native build.

## Test Apply and Remove

Supply the exact unmodified executable, or the original copy saved by the patcher:

```powershell
.\tools\test-patcher.ps1 -OriginalExe 'C:\Program Files\Native Instruments\Traktor Pro 4\Traktor Pro 4.exe.dynamic-original'
```

The test operates on copies under the ignored `test-work` directory. Allow approximately 2 GB of free space. It checks original/patched detection, Apply, repeat Apply, the original copy, Remove, exact reconstruction without the copy, rejection of an unsupported executable, and protection of an unknown DLL.

These file-operation tests do not launch Traktor or validate native hooks on another application build. Native hooks must be investigated and tested again for every newly supported version.

To test upgrading the published v0.1.0 or v0.2.0 DLL while preserving the executable and backup:

```powershell
.\tools\test-upgrade.ps1 -OriginalExe 'C:\Path\Traktor Pro 4.exe.dynamic-original' -PreviousPatcher 'C:\Downloads\v0.1.0\TraktorDynamicPatcher.exe'
```

The previous patcher is read as a resource container and never launched. Its exact published SHA-256 is checked before using the embedded old DLL as a test fixture.

## Source layout

- `src/TraktorDynamicPatcher.cs`: Windows patcher UI, executable delta application and reversal, file verification, and file-operation tests.
- `src/TraktorNativeTokens.c`: startup hooks, live context capture, editor models, query resolution and UI-thread Smart List refresh.
- `src/smartlist_master_models.inc`: native typed models with backwards-compatible dynamic values.
- `src/smartlist_master_ui.inc`: native Master checkboxes and value-field layout.
- `src/smartlist_master_controls.h`: serialized native checkbox, blank value and Original / Current dropdown controls.
- `resources/patcher-admin.manifest`: administrator requirement for writing into Program Files.
- `resources/traktor-4.5.1-build21.patch.gz`: compact, reversible executable delta.

The exported native diagnostic routines are development helpers. They are not part of normal installation or activation and must not be invoked against an arbitrary running Traktor process.
