# Dynamic Smart Lists & Advanced Search

Two features for **Traktor Pro 4.5.1 build 21 on Windows x64**. Install either one separately, or both together.

![Dynamic Smart Lists and Advanced Search](https://raw.githubusercontent.com/musicbotlab/traktor-dynamic-smartlists/main/docs/images/feature-overview.png)

Download **TraktorDynamicPatcher.exe** from the assets below. This lightweight standalone patcher is about 300 KB and includes the extension DLL. You do not need the source archives or additional downloads.

## Dynamic Smart Lists

Tick **Master** beside Smartlist rules to follow the master track automatically. Use Traktor's native BPM tolerance, harmonic-key matching and text operators. Supported fields are BPM, Key, Genre, Artist, Title, Release/Album, Label and Remixer. BPM and Key offer **Original / Current** values; normal fixed-value editing remains available when Master is unchecked.

## Advanced Search

Combine **Artist, Title, BPM, Key, Mix, Genre and Label** using AND conditions. Search **Track Collection** or **Beatport Search**, separately. Artist, BPM, Key, Genre and Label can use Master values, with **Original / Current** choices for BPM and Key. Enter one BPM to use the source's native range. Collection uses native harmonic-key matching; Beatport uses catalogue exact-key matching.

Open **Search In → Advanced**, or right-click **Search directly under Beatport → Advanced Search**. **Clear → Search** resets filters. Master values are read when you submit Advanced Search; Dynamic Smart Lists refresh automatically.

## Install or update

1. Close Traktor in every Windows session.
2. Run **TraktorDynamicPatcher.exe as administrator**.
3. Select the normal installation folder and click **Check installation**.
4. Choose **Dynamic Smart Lists**, **Advanced Search**, or both.
5. Click **Apply patch**, or **Update patch** if an earlier recognised patch is installed.
6. Launch Traktor normally. No helper or additional activation is required.

This patches the existing executable and places a small extension DLL beside it. **The patcher does not edit your collection, music files, playlists or existing Smart Lists.** It uses your normal profile and settings. Lists you create or edit within Traktor are saved by Traktor as usual.

The patcher saves the original executable for reversal. Run it again to change feature selections or **Remove patch**. **Please back up your collection and settings yourself**: the saved executable is not a library backup.

**[Setup and usage guide](https://github.com/musicbotlab/traktor-dynamic-smartlists#install-and-activate)**

## Build notes

This release combines the selectable features, Master choices, exact Beatport Search context shortcut, empty-search reset, native dropdown rendering corrections and taller patcher window. It retains the tested v0.4.4-test native extension unchanged. Development iterations are recorded in the changelog; v0.4.3-test was withdrawn because of an incorrect form repaint call, corrected here.

The user confirmed the combined features and final window layout work. Native regression checks covered query construction, menu scope/order, Master metadata, 200 toggle cycles and 400 selections. Patcher checks cover independent feature selections, install, update, reversal and rejection of unknown files. Full signed-in context-menu appearance was not independently rechecked after the visual correction.

Beatport needs your normal supported account/subscription. No streaming-access or offline-limit modification is included.

Unofficial, unsigned and provided **as is, without warranty**. Not affiliated with Native Instruments or Beatport. Other Traktor builds and macOS are unsupported.
