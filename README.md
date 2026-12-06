# Dynamic Smart Lists & Advanced Search

For Traktor Pro.

Find your next track with **Smart Lists that follow the master deck** and **Advanced Search for Track Collection and Beatport**.

An unofficial community extension for **Traktor Pro 4.5.1 build 21 · Windows x64**.

![Dynamic Smart Lists and Advanced Search: follow the master track or search Collection and Beatport, with either feature installed separately or together](docs/images/feature-overview.png)

The combined installer lets you choose any of the following features.

| Feature | What it does |
| --- | --- |
| **Dynamic Smart Lists** | Recommendation lists that automatically follow the master track, using Traktor's native matching operators. |
| **Advanced Search** | Combine search fields for Track Collection or Beatport, with optional values from the master track. Filter by Offline Locker membership in your collection or an open playlist. |
| **Interface Scaling** | Adjust Traktor window size, menu text and Playlist Favorites independently of Windows display scaling. |

This is a **lightweight patch to your existing Traktor executable**, with a small extension DLL beside it. It is not a replacement Traktor installation. **The patcher does not open, edit, migrate or replace your track collection, music files, playlists or existing Smart Lists.** Your normal profile, settings, root folder and shortcuts are used. Lists you create or edit inside Traktor are saved by Traktor as usual.

Please still **back up your collection and settings before installing**. The original-executable copy made by the patcher only backs up the program file.

## Download

| Edition | Download | Guide |
| --- | --- | --- |
| **Windows Scaling Fix** | [v1.0.1](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/tag/windows-scaling-v1.0.1) | [Scaling setup and removal](docs/WINDOWS-SCALING-FIX.md) |
| **Traktor Extensions (combined)** | [v0.5.2](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/tag/v0.5.2) | [Install and activate](#install-and-activate) |

Each download is a self-contained Windows installer for **Traktor Pro 4.5.1 build 21, x64**. Use the combined installer if you want scaling alongside Dynamic Smart Lists or Advanced Search. The editions use different loaders. Remove one with its own installer before switching to the other. The previous [v0.4.5 release](https://github.com/musicbotlab/traktor-dynamic-smartlists/releases/tag/v0.4.5) is also available.

## Install and activate

These steps are for the combined installer. For scaling alone, follow the [Windows Scaling Fix guide](docs/WINDOWS-SCALING-FIX.md).

1. Close Traktor in every Windows session.
2. Right-click the downloaded EXE and choose **Run as administrator**.
3. Select the installation folder, normally `C:\Program Files\Native Instruments\Traktor Pro 4`.
4. Click **Check installation**.
5. Select the features you want. Enable **Interface Scaling** if you want the scaling controls described in the [scaling guide](docs/WINDOWS-SCALING-FIX.md).
6. Click **Apply patch**. For an earlier recognised patch, click **Update patch** instead.
7. Start Traktor using your usual shortcut.

There is no helper to launch or additional activation switch. To change enabled features, close Traktor, run the patcher, check the installation, change the checkboxes and click **Apply selections**. Keep Dynamic Smart Lists enabled if you use lists with Master or Locker rules.

The patcher verifies the exact supported executable, updates it and places `TraktorNativeTokens.dll` beside it. It saves the original as `Traktor Pro 4.exe.dynamic-original` for reversal. This is a program backup, **not a backup of your collection or settings**.

## Dynamic Smart Lists

Create a Recommendation List that follows the master track:

1. In the browser tree, right-click your **Playlists** area or a playlist folder and choose **Create Smartlist**.
2. Name it **Recommendation List** and leave **Match all conditions** checked.
3. Add **BPM → is around**, tick **Master**, then choose **Original** or **Current**.
4. Add **Key → is matching**, tick **Master**, then choose **Original** or **Current**. Use **is** for exact key matching instead of harmonic compatibility.
5. Optionally add **Genre → is** or **contains**, and tick **Master**.
6. Click **OK**. Load a track, make its deck **MASTER**, and select your Recommendation List.

![Recommendation List with BPM is around, Key is matching and Genre is, using Master values](docs/images/smartlist-master.png)

This example uses **Current** for BPM and Key. Choose **Original** in either dropdown if you prefer the track's stored metadata. The checked Master boxes make the rules follow the master track; the blank Genre value is expected while Master is enabled.

Results refresh automatically as the master track changes. Traktor's native operators provide BPM tolerance, harmonic matching and text comparisons. Leave **Master** unchecked to use the normal fixed-value controls.

| Master field | Available values |
| --- | --- |
| BPM | **Original** stored BPM or **Current** playing BPM |
| Key | **Original** stored key or **Current** playing key |
| Genre, Artist, Title, Release/Album, Label, Remixer | The master track's metadata |

Start with BPM and Key. Genre can narrow results sharply if tags are inconsistent. A master clock alone does not supply track metadata: a loaded deck must be master. Missing required metadata returns no matches. Existing token-based lists remain supported; no tokens need to be typed manually.

### Combine Master values with normal rules

You can mix dynamic conditions and ordinary fixed rules in the same Smartlist. In this example, BPM, Key, Genre and Artist follow the master track, while Label and Remixer use typed text. Release Date and Play Count retain their ordinary native controls.

![Expanded Smartlist combining Master values with fixed Label, Remixer, Release Date and Play Count conditions](docs/images/smartlist-mixed-rules.png)

This is an illustration of the available controls, not a required recommendation recipe. With **Match all conditions** enabled, every row must match; the extra restrictions can easily produce zero results. Start with fewer rows and add conditions as needed. Release Date and Play Count are normal Traktor filters, not additional Master fields.

### Filter by Beatport Offline Locker

Add **Locker → is → Yes** to show Beatport tracks in your Offline Locker. Choose **No** for Beatport tracks outside the locker. You can combine Locker with your other Smart List conditions. Enable **Dynamic Smart Lists** to use this field.

## Advanced Search

Select the source first:

- **Track Collection:** select your collection or open one of its playlists, then open **Search In → Advanced** from the search bar's filter menu.
- **Beatport:** select **Beatport → Search**, then **Search In → Advanced**. You can also right-click **Search directly under Beatport** and choose **Advanced Search**.

**From the search-bar menu:** click the small dropdown beside the magnifying glass and choose **Advanced**. The screenshot shows Track Collection selected.

![Search-bar dropdown with Advanced at the top while Track Collection is selected](docs/images/collection-advanced-menu.png)

**Beatport shortcut:** expand Beatport, then right-click its **Search** entry and choose **Advanced Search**.

![Advanced Search command on the Search entry directly under Beatport](docs/images/beatport-search-shortcut.png)

1. Fill in any combination of **Artist, Title, BPM, Key, Mix, Genre and Label**.
2. Enter a **single BPM**; Traktor supplies its usual search range.
3. To use the master track, tick **Master** beside Artist, BPM, Key, Genre or Label. For BPM and Key, choose **Original** or **Current**. The fixed entry is cleared while Master is enabled.
4. In Track Collection or an open collection playlist, set **Locker** to **Yes** or **No** to filter by Offline Locker membership. A blank selection skips this filter.
5. Click **Search**. All entered conditions must match (**AND**); blank fields are ignored.
6. To reset, click **Clear**, then **Search**. An empty search is allowed.

![Beatport Advanced Search combining fixed Artist and Label with Master Current BPM and Original Key](docs/images/advanced-search-master.png)

Here, **Sandy Rivera** and **Defected** are fixed Artist and Label entries, while BPM uses the master's **Current** value and Key uses its **Original** value. Blank Title, Mix and Genre fields are ignored. The Track Collection dialog adds the **Locker** dropdown.

For example, try **BPM 174**, **Key A Minor**, and a genre matching your source's tags. Collection uses native BPM and harmonic-key operators. Beatport uses its catalogue BPM range and exact key-name matching; its range can differ from Collection. There is no separate tolerance or half-tempo setting.

**Each source is searched separately**, with its own saved choices. Advanced Search reads Master values when you submit the search; submit again to use another master track. Dynamic Smart Lists provide automatic ongoing refresh.

Locker membership comes from Traktor’s local Beatport cache. **No** means a Beatport track is outside your locker. Streaming and download eligibility are separate. Local music files are excluded from both Locker values. If the cache is missing, unreadable, or ambiguous across multiple accounts, the Locker filter returns no matches. Beatport continues to use your normal account and subscription.

## Update or remove

To update: close Traktor, run the latest patcher as administrator, select the same installation and click **Check installation → Update patch**. Your original executable backup is retained. Unknown executables and extension DLLs are left unchanged.

To remove:

1. Replace Master rules with fixed values and remove Locker rules first if you want those Smart Lists to remain useful in unmodified Traktor.
2. Close Traktor in every Windows session.
3. Run the patcher as administrator, select the installation, then **Check installation → Remove patch**.
4. Start Traktor normally.

Removal restores the original executable and removes the extension DLL and feature configuration. Your collection and settings stay in place, including saved lists. Master and Locker rules require the extension.

## Troubleshooting

| What you see | What to do |
| --- | --- |
| Program Files access denied | Run the patcher as administrator. |
| Unsupported executable | Use the exact supported Traktor 4.5.1 build 21 installation. |
| Traktor is running | Close all instances, including other Windows sessions. |
| No Master checkbox or Advanced entry | Check the feature is enabled for the installation your shortcut launches; restart after patching. |
| Empty Recommendation List | Make a loaded deck master, check its metadata and remove optional Genre rules to broaden matches. |
| Search finds nothing | Try fewer conditions. Genre spelling and metadata differ between sources. |
| BPM follows the stored value | With Master checked, choose **Current** to use the playing tempo. |

## About the project

Offered **as is, without warranty**. Please keep your own collection and settings backups. This unofficial extension has been tested locally, but may crash or behave differently with another setup. Not affiliated with or endorsed by Native Instruments or Beatport.

The repository contains extension/patcher source and a compact executable delta. It does not distribute a full Traktor executable, vendor libraries, music, credentials or a user profile. No Beatport offline-limit modification is included. Native hooks are specific to this build; a Traktor update may replace patched files and require a separately tested compatible release. Up to 32 dynamic Smartlist paths are tracked per session.

[Build instructions](docs/BUILDING.md) · [Release history](docs/CHANGELOG.md) · [Validation notes](docs/validation.txt)
