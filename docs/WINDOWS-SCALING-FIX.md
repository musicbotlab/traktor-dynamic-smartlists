# Windows Scaling Fix for Traktor

Adjust Traktor's window and menu text independently of Windows display scaling.
Requires **Traktor Pro 4.5.1 build 21 on Windows x64**.

## Choose your installer

- Use the [Windows Scaling Fix release](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/tag/windows-scaling-v1.0.1) if you only want scaling. Download **TraktorWindowsScalingFix.exe**.
- Use the [combined release](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/tag/v0.5.2) if you also use Dynamic Smart Lists or Advanced Search. Download **TraktorDynamicPatcher.exe** and select **Interface Scaling** plus the features you use.

If you switch editions, remove your current patch with its own installer before applying the other. Both editions use your normal Traktor collection and profile.

## Install

1. Back up your Traktor collection and settings. Close Traktor in every Windows session using that installation.
2. Run the patcher as administrator. Verify the folder containing **Traktor Pro 4.exe**. The usual location is `C:\Program Files\Native Instruments\Traktor Pro 4`.
3. Click **Apply patch**, or **Update patch** if an earlier recognized build is installed. If the combined patch is already installed, tick **Interface Scaling** and click **Apply selections** or **Update patch**.
4. Launch Traktor from your usual shortcut.

## Set your scale

Open **Preferences > Global Settings**. The controls appear below **Switch to Fullscreen on Startup**.

- **Window scaling** controls the whole interface. Choose **Follow Windows**, a preset from **100% to 300%**, or **Custom**. For example, leave Windows at 200% and set Traktor to 150%. To set a custom value, enter a whole percentage and click **Apply**.
- **Menu text size** adjusts text relative to Window scaling. **100%** is the native text size at the selected window scale. The slider runs from **50% to 300%** in **5%** steps. Preferences and the Smart List editor fit to the available display space. In the combined edition, the Track Collection and Beatport Advanced Search dialogs scale too. Some long labels can still truncate at larger sizes.

Both settings apply while Traktor is open. The track-list font is controlled separately under **Browser Details**.

![Global Settings showing Window scaling and Menu text size at 150%.](images/windows-scaling-controls.png)

[See the full Preferences window with Global Settings selected](images/windows-scaling-preferences.png).

## Change the Playlist Favorites grid

In **Preferences > Browser Details**, use the dropdown beside **Show Playlist Favorites**. Choose **6 x 2** (default), **5 x 2**, **4 x 2**, or **4 x 3**. Compact layouts keep the hidden assignments for when you switch back. Favorites rows grow with Menu text size.

![Browser Details with 4 x 3 selected beside Show Playlist Favorites.](images/windows-scaling-favorites-setting.png)

![The 4 x 3 Playlist Favorites grid above the track list.](images/windows-scaling-favorites-grid.png)

## Remove or reset

- **Windows Scaling Fix:** close Traktor, rerun its installer, and click **Remove patch**. This restores the original executable and removes the scaling DLL.
- **Combined installer:** to disable scaling and keep the other extensions, close Traktor, untick **Interface Scaling**, and click **Apply selections**.
- **Reset scaling preferences:** with Traktor closed, delete `%LOCALAPPDATA%\TraktorExtensions\UiScaling.ini`. This also resets the Favorites layout.

The patcher saves a copy of the original executable. Keep your own backups of the collection and settings. This unofficial patch is offered as is.

[Download the Windows Scaling Fix artwork](images/windows-scaling-fix-artwork.png).
