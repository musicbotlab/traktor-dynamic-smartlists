# Changes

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
