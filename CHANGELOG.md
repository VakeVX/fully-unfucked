# Changelog

## 2.1.0

Same fix, same single file, same key. This version makes it simpler to use and harder to get wrong.

To update, close the game and replace `FullyUnfucked.asi` with the new one. If this is your first time,
[here are the steps](https://github.com/VakeVX/fully-unfucked#fix-your-save).

- **Page Up only works when the mod asks**, so the fix can't start by accident. Page Down checks the save again if you
  missed the message, and never changes anything.
- **The offer comes once**, for 20 seconds, and no longer every five minutes. Page Down brings it back.
- **If the mod can't confirm a fix, it asks you to close the game.** Until you do, it keeps the game from autosaving, if
  it can. Before, the game could still autosave after 10 minutes.
- **No more wrong FIXED** when you load another save while the mod checks its work. FIXED also needs all three variants
  of the mission to be gone now.
- If the fix doesn't start, the message gives the reason when the mod knows it.
- With ViceHook before 0.14.0 or VISE before 0.9.0, messages now stay for as long as they should. If your version is too
  old for the mod, it says so in the game.
- `FullyUnfucked-report.txt` keeps the earlier sessions, with dates. It stays under about 256 KB.
- For developers: the same source and compiler now give the same file, `sha256sum -c` can read the checksum, and the
  finished file has its own tests, which run on Windows for every change.

## 2.0.0

- **New: `FullyUnfucked.asi`, one file that does it all in game.** Put it with your other mods, load the save, press Page
  Up. It finds the duplicate, fixes it, checks the result and says what to do next. It needs only ViceHook or VISE: no menu, no
  Python, no Save Garage and no keys file.
- After the fix it also ticks the mission off in the mission list (one leftover line can stay).
- `FullyUnfucked-report.txt` has everything an issue needs.
- [docs/compatibility.md](docs/compatibility.md): which layers can run it, Linux, and what to do if it doesn't start.
- Removed: `unfuck.py`, FlowFile and the long manual. The mod does their work, and the console steps are in
  [docs/how-it-works.md](docs/how-it-works.md#by-hand). The old tools are still in
  [1.0.0](../../tree/v1.0.0).

## 1.0.0

- First release: `unfuck.py`, FlowFile and the console steps.
