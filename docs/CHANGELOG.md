# Changes

## v0.5.2 and Windows Scaling Fix v1.0.1

- Add **Locker → is → Yes / No** to Dynamic Smart Lists.
- Add **Locker** to Track Collection Advanced Search, including open collection playlists.
- Apply **Menu text size** to the Smart List editor and both Advanced Search dialogs. Native bounds grow with the controls, up to the available monitor area.
- Support updates from Traktor Extensions v0.5.1 and Windows Scaling Fix v1.0.0.

## v0.4.5

- Fix missing Master controls when switching between text fields on the same Smartlist rule, including Producer → Artist and Mix → Label.
- Refresh controls after the native selected-field notification, including when the editor model is reused.
- Retarget checked Master values between supported text fields; clear dynamic state when switching to an unsupported field while preserving ordinary fixed text.
- Preserve native BPM/Key controls and Original / Current selectors.
- Passed isolated dialog checks, native model and query regressions, 100 text transition cycles, 17 patcher checks and upgrade/reversal from v0.4.4. User confirmed the fix works on the main installation.

## v0.4.4

- Provide Dynamic Smart Lists and Advanced Search in one lightweight, reversible patcher, with either feature or both selectable independently.
- Add native Advanced Search for Track Collection and Beatport. Combine Artist, Title, BPM, Key, Mix, Genre and Label as AND conditions.
- Add Master Artist, BPM, Key, Genre and Label to Advanced Search, including Original / Current choices for BPM and Key.
- Add Advanced Search to the context menu of Search directly under Beatport, above the native import commands.
- Accept Clear followed by an empty Search; remember choices separately for Collection and Beatport.
- Retain the existing Dynamic Smart Lists functionality and native matching operators.
- Fix Original / Current dropdown skin height and redraw behavior. Correct form invalidation and remove the extra context-menu divider.
- Increase patcher height so its buttons remain fully visible.
- Tested locally by the user; native query/control checks, 200 toggle cycles, 400 selections, patcher install/removal and previous-release upgrade/reversal checks passed.

Development history: v0.4.0-test introduced the combined package; v0.4.1-test added Advanced Search Master values; v0.4.2-test corrected context-menu placement. v0.4.3-test was withdrawn after live testing found an incorrect form repaint call. v0.4.4-test corrected that call and dropdown geometry; the final patcher also increases window height. The released native extension is identical to the tested v0.4.4-test extension.

## v0.3.2

- Add Master checkboxes for Artist, Title, Release/Album, Label and Remixer.
- Support native autocomplete text models so Genre and the added fields expose their checkboxes correctly.
- Retarget a checked text rule when changed to another supported text field.
- Use owned native copies for all resolved text, retaining the v0.2.2 Genre crash fix.
- Preserve Original / Current BPM and Key, native operators and fixed-value controls.
- Native checks passed for the actual autocomplete models, saved tokens, missing data, 3,000 added-field ownership cycles, 1,600 Genre cycles and BPM/Key regressions. User confirmed the corrected build works and appears stable.

v0.3.1 was a local test build with a missing-checkbox regression; use v0.3.2. Comment, Comment2, Mix and Catalogue Number remain excluded.

## v0.2.2

- Fix Genre Master heap corruption for genre strings longer than 15 bytes by allocating an owned native copy.
- Add Original / Current selectors for master BPM and Key, with native popup styling and relative width.
- Retain Genre Master, existing lists, fixed-value controls and native matching operators.
- Support direct upgrades from v0.1.0, v0.2.0 and both v0.2.1 test builds.
- Passed 1,600 native ownership checks, 13 patcher checks and upgrade/reversal checks. User confirmed the Genre fix works in live testing.

v0.2.1 was tested locally; these changes are published together in v0.2.2.

## v0.2.0

- Retain native numeric BPM entry, Key dropdown, Genre input and operators.
- Add a compact **Master** checkbox for BPM, Key and Genre. Checked values show an empty disabled input; unchecked values use the native editor.
- Give value inputs 44% more width than the first checkbox prototype by shortening the label from Use Master to Master.
- Preserve saved original/current tokens and older fixed values.
- Keep the existing native BPM tolerance, harmonic matching and automatic master-track refresh.
- Add **Update patch** for the recognised v0.1.0 extension, preserving the executable and original backup. Apply and Remove remain available.

Windows x64, exact Traktor Pro 4.5.1 build 21 only. No Beatport Advanced Search or offline-limit changes are included.

## v0.1.0

Initial token-based Dynamic Smart Lists extension and reversible standalone patcher.
