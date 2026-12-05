# Traktor Dynamic Smart Lists

**Local v0.4.4-test: selectable extensions.** Public v0.3.2 is unchanged.

v0.4.4-test fixes duplicate Original/Current drawing by using the native skin height and a correctly typed form repaint call. Isolated live checks of BPM and Key Master toggles and Current selection passed, alongside 200 toggle cycles, 400 selections and patcher upgrade/reversal checks. The extra context-menu divider is removed. Full signed-in menu appearance remains for confirmation. v0.4.3-test is withdrawn because its form repaint call could crash on Master toggles.

Choose Dynamic Smart Lists, Advanced Search (Collection / Beatport), or both in the new patcher. Close Traktor, run as administrator, check the installation, leave both checked to preserve existing Smart Lists, then Update patch. On an unpatched installation use Apply patch. Later, use Apply selections to change features.

Select Track Collection OR Beatport -> Search, then Search In -> Advanced. Enter any combination of Artist, Title, BPM, Key, Mix, Genre and Label. Enter one BPM; all entered fields are AND conditions and blank fields are ignored. Master is available for Artist, BPM, Key, Genre and Label. For Master BPM and Key, choose Original or Current in the native dropdown. Right-click the Search node directly under Beatport and choose Advanced Search, above the native import options, for direct access. The shortcut is restricted to that exact node and is absent from category folders and nested playlists; Search In -> Advanced remains available for both sources. Clear -> Search clears the search. Each source searches its own results and keeps separate settings.

Collection uses native BPM and harmonic-key operators. Beatport retains native catalogue BPM range and exact key-name matching. Native ranges can differ (174 currently formats as 170:178 for Beatport); this version adds no separate tolerance or half-tempo option.

The user confirmed v0.4.0-test works well. In v0.4.1-test, native Master resolution, persistence, control events, tree-menu command/dispatch, form lifetime, query construction, Smart List regressions and patcher upgrade/reversal checks passed in an isolated app. The new rendered controls and actual right-click launch await user testing. No network request was submitted by these diagnostics. Fresh collection result counts were deferred because the running production instance blocks full initialization of the isolated app.

No collection/root redirection or vendor DLL replacement. Feature choices are in TraktorExtensions.ini beside the extension. Per-source preferences are under LocalAppData/TraktorExtensions/AdvancedSearch.ini for the current Windows user.

Rollback: close Traktor, use this test patcher to Remove patch, then reapply published v0.3.2 if desired. Nothing has been installed or published automatically.


Build a Recommendation List that follows the master track automatically. Tick **Master** beside BPM, Key, Genre, Artist, Title, Release/Album, Label or Remixer in Traktor's Smartlist editor, with its familiar tempo and harmonic matching operators. Leave Master unchecked to use the normal numeric entry, Key dropdown or genre input.

An unofficial, experimental extension for **Traktor Pro 4.5.1 build 21 on Windows x64**. The patcher checks the exact executable before making changes. Other versions and macOS are unsupported.

## Download

**v0.3.2 adds Master values for Artist, Title, Release/Album, Label and Remixer, retaining the Genre memory fix and Original / Current BPM and Key selectors.**

**[Download TraktorDynamicPatcher.exe](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/download/v0.3.2/TraktorDynamicPatcher.exe)** · [Release notes and checksum](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/tag/v0.3.2)

You only need that one EXE. No source files, JSON files, separate DLL download or build tools are needed.

## Install and activate

1. Close Traktor, including any instance in another Windows session.
2. Right-click `TraktorDynamicPatcher.exe` and choose **Run as administrator**. Allow the Windows administrator prompt.
3. Select your Traktor installation folder, normally `C:\Program Files\Native Instruments\Traktor Pro 4`.
4. Click **Check installation**, then **Apply patch**.
5. Open Traktor using your normal shortcut. Create a dynamic Smartlist as shown below.

![Patcher showing the installation folder and Check installation and Apply / Remove controls](docs/images/installer.png)

**There is no additional activation switch or helper to launch.** The patcher updates the installed executable and places `TraktorNativeTokens.dll` beside it. Traktor loads the extension when it starts.

Your normal collection, settings and root folder are used. The patcher saves the original executable beside it as `Traktor Pro 4.exe.dynamic-original`; keep that file for reversal. It does not back up your collection or settings.

## Create your Recommendation List

1. In Traktor's browser tree, right-click your **Playlists** area or a playlist folder and choose **Create Smartlist**.
2. Name it **Recommendation List** and leave **Match all conditions** checked.
3. Set the first row to **BPM → is around**, then tick **Master** beside its value.
4. Add **Key → is matching** and tick **Master**. This uses Traktor's harmonic compatibility matching. Choose **is** instead if you want the exact key only.
5. Optionally add **Genre → is** and tick **Master** to restrict recommendations to the master track's genre.
6. Click **OK** to save.

![Recommendation List with native BPM, harmonic Key and Genre rules using compact Master checkboxes](docs/images/recommendation-master-v022.png)

| Field | Operator | Master |
| --- | --- | --- |
| BPM | is around | Checked |
| Key | is matching | Checked |
| Genre (optional) | is | Checked |

For BPM and Key, checking **Master** replaces the value field with an **Original / Current** dropdown. **Original** is the default and uses the track's stored metadata. **Current** uses the deck's playing BPM or adjusted key. Genre and the additional text fields use a blank, disabled value field while Master is checked. Uncheck Master to return to normal fixed-value editing. The shorter Master label leaves more space for values such as longer genre names. Existing token-based lists continue working; you do not need to recreate them.

Start with BPM and Key. Genre can make the results much narrower, particularly if your collection uses inconsistent genre tags.

You can also select **Artist, Title, Release/Album, Label or Remixer**, choose a native text operator such as **is** or **contains**, and tick **Master**. Each rule uses that field from the current master track. Release/Album uses the collection album/release metadata. Text fields have no Original / Current choice. Missing required metadata returns no matches. Comment, Comment2, Mix and Catalogue Number are not enabled.

### Use it while mixing

Load a track onto a deck and make that deck the **MASTER**. Select your Recommendation List. Its results refresh automatically as the master track changes; you do not need to edit the rules again.

The clock being master on its own does not supply track metadata. If there is no master track, or a field required by your tokens is missing, the dynamic list returns no results. The screenshots show the saved rules with no master track loaded, so zero matches is expected.

### Existing token-based lists

The Master controls save the tokens below internally. Existing token-based lists remain supported and reopen with their Original or Current choice selected. No tokens need to be typed manually.

| Token | Value from the master track |
| --- | --- |
| `[BPM]` | Original track BPM, before tempo changes |
| `[KEY]` | Original track key |
| `[GENRE]` | Collection genre tag |
| `[ARTIST]` | Artist |
| `[TITLE]` | Track title |
| `[ALBUM]` | Release/album |
| `[LABEL]` | Label |
| `[REMIXER]` | Remixer |
| `[CURRENT_BPM]` | Current deck BPM, including tempo changes |
| `[CURRENT_KEY]` | Current deck key, including key changes |

`[BPM]` and `[KEY]` are useful defaults because candidate tracks are compared using their collection metadata. Traktor's existing operators perform the matching; there is no extra rounding setting to configure.

## Update an existing patch

1. Close Traktor.
2. Run the new patcher as administrator and select the same installation folder.
3. Click **Check installation → Update patch**.
4. Open Traktor normally. Your existing dynamic lists now show the updated Master controls.

The patcher recognises the published v0.1.0, v0.2.0 and v0.2.2 extensions, both v0.2.1 test builds and the v0.3.1 test build, updating their DLL. It keeps the patched executable and original executable backup. Unknown DLLs are left unchanged. **Remove patch** remains available for reversal.

## Remove the extension

1. Before removal, delete dynamic Smartlists or replace their tokens with fixed values if you want those lists to remain usable in unmodified Traktor.
2. Close Traktor.
3. Run the patcher as administrator, select the same installation folder and click **Check installation**, then **Remove patch**.
4. Start Traktor normally.

Remove restores the original executable and removes the extension DLL. Your collection and settings remain in place, including any Smartlists you saved. Unmodified Traktor cannot interpret the dynamic tokens.

## Troubleshooting

| What you see | What to do |
| --- | --- |
| Access to a Program Files path is denied | Close the patcher and run it as administrator. |
| Unsupported executable or version | This release requires the exact unmodified 4.5.1 build 21 executable. Do not bypass the check. |
| Cannot apply because Traktor is running | Close all Traktor instances, including other Windows sessions. |
| No Master checkbox beside a supported field | Confirm you applied v0.3.2 to the installation your shortcut launches, then restart Traktor. The normal Key dropdown is expected when Master is unchecked. |
| Recommendation List is empty | Make a loaded track's deck master. Check its BPM/key/genre metadata. Try removing the optional Genre condition. |
| Results use the original BPM despite a tempo change | Choose **Current** beside BPM with Master checked to use the playing tempo. **Original** uses the stored track BPM. |

## Project and development

This project contains only the Dynamic Smart Lists extension. It does not include the separate Beatport offline-limit modification or change streaming service limits.

[Build instructions](docs/BUILDING.md) · [Validation notes](docs/validation.txt)

The repository contains extension and patcher source plus a compact executable delta. It does not distribute a complete Traktor executable, Native Instruments libraries, music or a user profile. The release patcher contains the extension DLL and delta as embedded resources.

The native hooks are specific to this Traktor build. A Traktor update may replace the patched files and requires a separately tested compatible release. The current refresh implementation tracks up to 32 dynamic Smartlist paths per session.

Not affiliated with or endorsed by Native Instruments. Traktor is a trademark of Native Instruments.
