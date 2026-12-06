# Dynamic Smart Lists & Advanced Search for Traktor

Hi everyone! I've made a lightweight patch to the existing Traktor executable that adds two things I wanted: recommendation Smart Lists that follow the master track, and an Advanced Search dialog for your collection and Beatport. **You can install either feature separately, or both together.**

![Dynamic Smart Lists and Advanced Search for Traktor](images/feature-overview.png)

**Dynamic Smart Lists**

Tick **Master** beside a Smartlist rule to use metadata from the master track instead of a fixed value. For example:

- **BPM → is around → Master → Original**
- **Key → is matching → Master → Current**
- Optionally **Genre → is / contains → Master**

Select the list while mixing and it refreshes as the master track changes. It uses Traktor's existing BPM tolerance and harmonic matching. For BPM and Key you can choose **Original** metadata or the **Current** playing value. Artist, Title, Release/Album, Label and Remixer can also follow the master track. Leave Master unticked to use the usual fixed-value controls.

**Advanced Search**

Combine **Artist, Title, BPM, Key, Mix, Genre and Label** in one search. All entered fields must match; blank fields are ignored. It works with **Track Collection** and **Beatport Search**, each searched separately.

Artist, BPM, Key, Genre and Label can use the master track, with Original / Current choices for BPM and Key. Enter a single BPM and Traktor supplies its normal range. Collection searches use native harmonic key matching; Beatport searches use the catalogue's exact key matching.

Open it from **Search In → Advanced**, or right-click **Search directly under Beatport → Advanced Search**. **Clear → Search** resets the filters. Master values are read when you submit the search; Smart Lists are the part that refreshes automatically.

**New in v0.5.2**

You can now filter Beatport tracks by **Offline Locker** membership. In a Smart List, pick **Locker → is → Yes** or **No**. In **Track Collection Advanced Search**, use the **Locker** dropdown with your collection or a playlist open. **No** means the track is outside your locker. Streaming and download eligibility depend on your account and the track’s availability.

If you use **Interface Scaling** in the combined patcher, **Menu text size** now also sizes the Smart List editor and both Advanced Search dialogs.

**Get it running**

This is for **Traktor Pro 4.5.1 build 21 on Windows x64 only**. Download the single patcher EXE, close Traktor, run the patcher as administrator, and choose Dynamic Smart Lists, Advanced Search, or both. Apply the patch, then launch Traktor normally. If you already have the patch, choose **Update patch**. It uses your usual collection and settings, with no helper to start each time. **The patcher only changes program files; it does not edit your collection, music, playlists or existing Smart Lists.** Lists you create inside Traktor are saved by Traktor as usual. The same patcher can update or remove it, and saves the original executable for reversal.

**Download and illustrated guide:** https://github.com/musicbotlab/traktor-dynamic-smartlists

Beatport requires your usual supported account/subscription. This doesn't change offline storage limits or provide access to music.

A friendly disclaimer: this is an unofficial community project, offered **as is, without warranty**. Please back up your collection and settings before trying it. The patcher saves the original program executable, but it doesn't back up your music library. It's working well in my testing, but I can't promise it won't crash or cause problems with your setup. Not affiliated with Native Instruments or Beatport.

Hope it's useful—feedback is welcome!
