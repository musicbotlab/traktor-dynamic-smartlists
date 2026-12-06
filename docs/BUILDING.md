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

The combined build produces `build\TraktorDynamicPatcher.exe`, which manages
all three features. It also builds the compatibility installer
`build\TraktorInterfaceScalingPatcher.exe`, which manages the scaling selection
in an existing combined installation. The Windows Scaling Fix below is a
separate release with its own DLL and loader.

The executable delta is in `resources`. Building the patcher does not require, read or distribute a complete Native Instruments executable. The payload's DLL hash is regenerated for each native build.

## Build the separate Windows Scaling Fix

```powershell
.\build.ps1 -WindowsScalingFix
```

This produces `build\TraktorWindowsScalingFix.exe`. It embeds
`TraktorWinUiScaling.dll` and a separate loader delta. The DLL builds from
`src/TraktorWinUiScaling.c` and the shared window and form helpers. It has no
Smart List or Advanced Search modules. It does not use `TraktorExtensions.ini`.

The normal build uses the checked-in delta. To regenerate that delta, pass
the upstream combined template, the original Traktor executable, and the
scaling template path to `tools/create_scaling_payload.py`. Run
`tools/test-scaling-release.ps1` with copies of the exact original and combined
executables to check installation, restore, and conflict handling.

## Keep the releases in sync

Both editions compile the same scaling and native window helpers. Make scaling
changes in those shared files, then build both editions from the same commit.
Run the combined installer tests and the dedicated scaling release test before
uploading their installers to the corresponding GitHub releases. Use a
`vX.Y.Z` tag for the combined release and a `windows-scaling-vX.Y.Z` tag for the
dedicated release. Changes exclusive to Smart Lists or Advanced Search can ship
in a combined release by themselves.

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
- `src/offline_locker.inc`: read-only Locker snapshots and collection query filtering.
- `src/smartlist_locker.inc`: native Locker field registration, Yes / No values and saved-rule support.
- `src/ui_scaling.inc`: shared window, Preferences and dialog scaling for both editions.
- `src/smartlist_master_models.inc`: native typed models with backwards-compatible dynamic values.
- `src/smartlist_master_ui.inc`: native Master checkboxes and value-field layout.
- `src/smartlist_master_controls.h`: serialized native checkbox, blank value and Original / Current dropdown controls.
- `resources/patcher-admin.manifest`: administrator requirement for writing into Program Files.
- `resources/traktor-4.5.1-build21.patch.gz`: compact, reversible executable delta.

The exported native diagnostic routines are development helpers. They are not part of normal installation or activation and must not be invoked against an arbitrary running Traktor process.
