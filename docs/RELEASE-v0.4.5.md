# Dynamic Smart Lists & Advanced Search

For **Traktor Pro 4.5.1 build 21 · Windows x64**. Install Dynamic Smart Lists, Advanced Search, or both together.

![Dynamic Smart Lists and Advanced Search](https://raw.githubusercontent.com/musicbotlab/traktor-dynamic-smartlists/main/docs/images/feature-overview.png)

Download **TraktorDynamicPatcher.exe** below. The lightweight standalone patcher includes its extension DLL; no other download is required.

## Fixed in this release

Master controls now refresh correctly when changing a Smartlist rule between text fields, including **Producer → Artist** and **Mix → Label**. Checked Master values follow switches between supported fields. Switching to an unsupported field removes stale dynamic state and restores normal editing. Ordinary typed text is preserved.

Native BPM/Key controls, Original / Current selectors, existing Smart Lists and Advanced Search remain supported.

## Install or update

1. Close Traktor in every Windows session.
2. Run the patcher **as administrator** and select your normal installation.
3. Click **Check installation**.
4. Choose **Dynamic Smart Lists**, **Advanced Search**, or both.
5. Click **Update patch** for a recognised existing patch, or **Apply patch** for an unpatched installation.
6. Launch Traktor normally. No separate helper or activation is needed.

This patches the existing executable and places a small DLL beside it. **The patcher does not edit your collection, music, playlists or existing Smart Lists.** It retains the original executable backup and supports **Remove patch** for reversal. Please still back up your collection and settings yourself; the saved executable is not a collection backup.

**[Illustrated setup and usage guide](https://github.com/musicbotlab/traktor-dynamic-smartlists#install-and-activate)**

## Validation

The reported missing-checkbox behavior was reproduced in isolated v0.4.4 and corrected in v0.4.5. Isolated UI checks covered Producer → Artist, checked Artist → Label, checked Label → Mix, Mix → Label and BPM/Key Original / Current. Native regressions covered text ownership, actual autocomplete models, stored token values, fixed text, 100 transition cycles and Advanced Search query construction. All 17 patcher checks and upgrade/reversal from v0.4.4 passed. The user confirmed the fix works on the main installation.

Unofficial and offered **as is, without warranty**. Not affiliated with Native Instruments or Beatport. Beatport requires your normal supported account/subscription; no access or offline-limit modification is included. Other Traktor builds and macOS are unsupported.
