# Fully Unfucked

**Fix for the duplicated Fully Catered mission.** If the mission is in your list twice and the story is stuck in
Chapter 4, this mod repairs the save you have. It's one file, there's no key to press, and then you can play the
mission.

**Do you use VISE?** This version only works with ViceHook. Download [2.1.0](../../releases/tag/v2.1.0) instead, and
follow [its steps](../../tree/v2.1.0#fix-your-save) from number 2. It repairs the save, but you don't play the mission.

[Italiano](README.it.md)

## Is this your problem?

- Fully Catered is in the mission list twice.
- The catering trucks have no blips.
- Trucks show up inside each other.
- The game crashes at the final checkpoint.

It can happen if you do both **Close Surveillance** and **Delivery Method** before Fully Catered. The mission is then
active twice, and the story can't move on.

## What you need

- **Game build 1.0.2.1.**
- **[ViceHook](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) 0.10.0 or newer.**
  Don't install it together with VISE.

The mod should work on Windows and Linux, wherever ViceHook runs.

## Fix your save
**Back up your saves before you start!**

1. Download `FullyUnfucked.asi` from the [latest release](../../releases/latest).
2. Close the game and put the file in the folder with your other `.asi` mods, usually called `mods`.
3. Start the game and load the broken save. **Stay in free roam, away from the catering trucks.**
4. Wait for **FIXED**. It can take up to a minute. Until then, don't save, don't load and don't start a mission.
5. Save to a **new slot** from the pause menu.
6. You can delete `FullyUnfucked.asi` or leave it where it is. On a healthy save it does nothing by itself.

FIXED goes away after 20 seconds. If you missed it, look in `FullyUnfucked-report.txt`, next to the mod.

## What the messages mean

| Message | What to do |
|---|---|
| FIXED | Save to a new slot from the pause menu. |
| Fully Catered is duplicated in this save, and I couldn't fix it | Don't save. Close the game, start it again and load your save. Until you close it, the mod blocks the autosave, if it can, and repeats the warning every two minutes. If it happens again, open an issue. |
| Fully Catered is duplicated in this save. This version needs ViceHook | You use VISE. Use [2.1.0](../../releases/tag/v2.1.0), or [load the save once with ViceHook](docs/compatibility.md#if-you-use-vise). |
| No message at all | On a healthy save that's normal. Check that you loaded the right save. If you're in the middle of another mission, finish it or quit it, then wait a minute. Still nothing? [Find out why](docs/compatibility.md#it-doesnt-start). |

## Is it safe?

- **It doesn't ask.** If it finds the duplicate, it fixes it right away. On a healthy save it only reads the story.
- **It changes one mission**, and only if it finds exactly the duplicate it knows.
- **It checks the result.** It says FIXED only when the extra copy has stayed away for five seconds. While it works, it
  blocks the game's autosave, if ViceHook lets it.
- **Your old save stays as it was**, if you save to a new slot. From version 0.31.0, ViceHook can also
  [keep copies of your saves](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/files-and-logs.md#copies-of-your-saves).
- **You can read all of it.** The logic is a single file, [src/unfuck.h](src/unfuck.h). The mod has no network code, and
  the only file it writes is its report. Every release is built on GitHub from this source and has its SHA-256, or you
  can build it yourself with `build.bat`. It isn't signed, so an antivirus may ask you to confirm.

## What it doesn't do

- **It doesn't fix other duplicated missions** (for now: open an issue if you know of any).

## More

- [Setup and compatibility](docs/compatibility.md): where the file goes, what to do if nothing happens, Linux, and what
  has been tested.
- [How it works](docs/how-it-works.md): the bug, the fix, the failed attempts, and how to do it by hand.
- [What's new in each version](CHANGELOG.md)
- [Legal](LEGAL.md): this is an unofficial fan project with nothing from the game in it, no files, code, assets or
  encryption keys.

The `flow` commands and the research behind them are by Ethan Aldrich, the author of
[ViceHook](https://github.com/0x000NULL/vicehook) (MIT).

Licence: GPL-3.0-or-later, see [LICENSE](LICENSE).