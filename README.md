# Fully Unfucked

**Fix for the duplicated Fully Catered mission.** If the mission is in your list twice and the story is stuck in
Chapter 4, this mod repairs the save you have. It's one file, and all it takes is one key.

[Italiano](README.it.md)

## Is this your problem?

- Fully Catered is in the mission list twice.
- The catering trucks have no blips.
- Trucks show up inside each other.
- The game crashes at the final checkpoint.

It happens if you do both **Close Surveillance** and **Delivery Method** before Fully Catered. The mission is then active
twice, and the story can't move on.

## What you need

- **Game build 1.0.2.1.**
- **[ViceHook](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) 0.10.0 or newer, or
  [VISE](https://github.com/letilav0/VISE#install-30-seconds) 0.7.0 or newer.** Don't install both.

The mod should work on Windows and Linux, wherever ViceHook or VISE runs.

## Fix your save
**Back up your saves before you start!**

1. Download `FullyUnfucked.asi` from the [latest release](../../releases/latest).
2. Close the game and put the file in the folder with your other `.asi` mods, usually called `mods`.
3. Start the game and load the broken save. **Stay in free roam, away from the catering trucks.**
4. After about 20 seconds a message confirms that you have the problem. Press **Page Up** while it's on the screen.
5. Wait for **FIXED**. It can take up to a minute. Until then, don't save, don't load and don't start a mission.
6. Save to a **new slot** from the pause menu.
7. You can delete `FullyUnfucked.asi` or leave it where it is. On a healthy save it does nothing by itself.

The offer comes up by itself once and goes away after 20 seconds. If you missed it or it didn't work, press Page Down to
bring the message back.

## What the messages mean

| Message | What to do |
|---|---|
| Fully Catered is duplicated in this save | This is the offer. Press Page Up to start the fix. |
| FIXED | Save to a new slot from the pause menu. |
| This save doesn't have the Fully Catered bug | Nothing to fix. Check that you loaded the right save. |
| A mission is running. Fully Catered is duplicated in this save | You're in the middle of another mission. Finish it or quit it, then press Page Down. |
| The fix didn't start and nothing changed | Press Page Down, then Page Up on the offer. If it happens again, close the game, start it again and load the broken save first. If the mod knows the reason, it's in the message. |
| This save doesn't have the duplicate now | The duplicate is gone. But the screen went dark or the story changed a lot during the check, so the mod can't tell if this is still the same save. If you didn't load another one, it's fixed: save to a new slot. |
| The fix ran but I couldn't confirm it. Do NOT save | Don't save. Close the game, start it again and load your save. Until you close it, the mod blocks the autosave, if it can, and repeats the warning every minute. If the message says that the game may have autosaved, don't load the autosave. If it happens again, open an issue. |
| Fully Catered is duplicated in a way this fix was never tested on | The mod won't touch this save. Open an issue. |
| I can't read the story | Load a story save, then press Page Down. If you already have one loaded, open an issue. |
| this ViceHook.dll is too old | Update ViceHook to 0.10.0 or newer, or VISE to 0.7.0 or newer. |
| No message at all | Wait until the game has been running for a minute, then press Page Down. Still nothing? [Find out why](docs/compatibility.md#it-doesnt-start). |

## Is it safe?

- **It asks first.** Until you press Page Up on the offer, it only reads the story.
- **It changes one mission**, and only if it finds exactly the duplicate it knows.
- **It checks the result.** It says FIXED only when no copy of the mission is active any more. While it works, it blocks
  the game's autosave, if ViceHook or VISE lets it.
- **Your old save stays as it was**, if you save to a new slot. From version 0.31.0, ViceHook can also
  [keep copies of your saves](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/files-and-logs.md#copies-of-your-saves).
- **You can read all of it.** The logic is a single file, [src/unfuck.h](src/unfuck.h). The mod has no network code, and
  the only file it writes is its report. Every release is built on GitHub from this source and has its SHA-256, or you
  can build it yourself with `build.bat`. It isn't signed, so an antivirus may ask you to confirm.

## What it doesn't do

- **You don't play the mission.** It counts as completed, so you don't get what its script would have given you along the
  way (money, etc.).
- **One Fully Catered line may stay in the list.** It's harmless. The offline tool of
  [1.0.0](../../tree/v1.0.0#3-tidy-the-mission-list-optional) can remove it, but it needs Python and a bit of setup.
- **It doesn't fix other duplicated missions** (for now: open an issue if you know of any).

## More

- [Setup and compatibility](docs/compatibility.md): where the file goes, what to do if nothing happens, Linux, and what
  has been tested.
- [How it works](docs/how-it-works.md): the bug, the fix, the failed attempts, and how to do it by hand.
- [What's new in each version](CHANGELOG.md)
- [Legal](LEGAL.md): this is an unofficial fan project with nothing from the game in it, no files, code, assets or
  encryption keys.

The `flow` commands and the research behind them are by Ethan Aldrich, the author of
[ViceHook](https://github.com/0x000NULL/vicehook) (MIT). With VISE, the mod uses the story natives of
[VISE](https://github.com/letilav0/VISE) (MIT), by letilav0.

Licence: GPL-3.0-or-later, see [LICENSE](LICENSE).