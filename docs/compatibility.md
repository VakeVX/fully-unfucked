# Setup and compatibility

Where the file goes, what to do when nothing happens, and what has been tested. To fix your save, start with the
[README](../README.md).

**The mod should run wherever ViceHook 0.10.0 or newer, or VISE 0.7.0 or newer, runs.** It only talks to `ViceHook.dll`
and has no code of its own for any launcher or operating system. It needs no menu and no other file. The game has to be
build 1.0.2.1, because the mod knows the story of that build only.

On this page, your *launcher* is the program that runs the game on your PC. Some pages call it a layer or a runner.

## Where the file goes

**In your launcher's `mods` folder**, with your other `.asi` mods. It's the same folder with ViceHook and with VISE.

- With ViceHook, `ViceHook.dll` is usually in that folder too.
- With VISE, `ViceHook.dll` is in another folder, next to `vise_core.dll`. That's fine. The launcher loads the mod from
  `mods`, and the mod finds VISE's `ViceHook.dll` by itself.
- If your launcher doesn't load mods but you have VISE, use VISE's `plugins` folder, next to `vise_core.dll`. VISE loads
  the mod from there. Nobody has reported trying that with this mod yet.

ViceHook's wiki lists
[the mods folder of every launcher it knows](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md). On
Linux it's the same folder, inside the Wine or Proton prefix. [Here's how to find it](#linux-and-mac).

## It doesn't start

Load a save and wait until the game has been running for 3 minutes. Then look for `FullyUnfucked-report.txt` next to the
mod and read its last lines.

| What you find | What to do |
|---|---|
| No report | Nothing loaded the mod. Check that it's in the [right folder](#where-the-file-goes) and that mods are turned on in your launcher. Some launchers start without mods after a crash. If yours did, close the game the normal way and start it again. |
| `ViceHook.dll isn't loaded, and this mod needs it` | The mod was loaded, but ViceHook didn't come within 3 minutes. Install ViceHook or VISE. If you have one of them, its own log says why it didn't start. |
| `this ViceHook.dll is too old` | Update ViceHook to 0.10.0 or newer, or VISE to 0.7.0 or newer. The game shows this message too. |
| `Fully Unfucked`, then its version and ViceHook's | The mod is running. Press Page Down. The answer is on the screen and in the report. |

If the mod answers in the game but there's no report, it can't write to that folder.

These help too:

- **`ViceHook.log`**, next to `ViceHook.dll`, if you use ViceHook. It says that `FullyUnfucked.asi` is `loaded` or
  `already loaded`. Both are fine, because some launchers load the mod before ViceHook does.
  [ViceHook's troubleshooting page](https://github.com/0x000NULL/vicehook/blob/main/docs/TROUBLESHOOTING.md) explains
  the other lines.
- **`install.bat -Doctor`**, run from the folder you unzipped ViceHook in. It checks every mods folder and changes
  nothing.
- **`vise.log`**, next to `vise_core.dll`, if you use VISE. It doesn't mention the mod when your launcher loaded it from
  `mods`. From `plugins`, it calls the mod a "plain ASI" that VISE doesn't call. Both are normal.

## ViceHook or VISE

There are two different files named `ViceHook.dll`. One is [ViceHook](https://github.com/0x000NULL/vicehook). The other
comes with [VISE](https://github.com/letilav0/VISE), so that ViceHook's mods can run there. The mod works with both and
notices which one it has.

- **Install only one of them.** Two in one game can crash it.
- **With VISE**, the first line of the report says `pass through VISE`. If VISE refuses the fix, the reason is in
  `vise.log`, in a line with `Story Flow pass`.
- **VISE Menu scrolls with Page Up and Page Down.** Close it before you answer the mod.
- **ViceHook before 0.14.0 and VISE before 0.9.0** can't show the game's hint box. There, the mod repeats a short
  notification for as long as the message is valid. Nobody has tried that in the game yet.

## Which launchers can run it

ViceHook has [a page for each launcher](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md), and
VISE has [a list of its own](https://github.com/letilav0/VISE#install-30-seconds). What they say about yours decides:

| Your launcher | This mod |
|---|---|
| Loads mods | Works as in the README |
| Loads mods after you turn on a setting | Turn that on first |
| Needs ViceHook's loader, or a script hook you add by hand | Set that up first, as ViceHook's page says |
| Can't load ViceHook or VISE, or takes only its own kind of mod | Can't run. [Fix the save in another launcher](#your-launcher-cant-load-vicehook) |

## Linux and Mac

The file and the folder are the same as on Windows, inside the Wine or Proton prefix. ViceHook's `install.sh` prints the
folders it used. You can also search for them:

```sh
find ~ \( -name ViceHook.dll -o -name vise_core.dll \) -not -path '*ViceHook-backup*' 2>/dev/null
```

- A `ViceHook.dll` next to `vise_core.dll` is VISE's. The mod doesn't go there, but
  [in your launcher's `mods` folder](#where-the-file-goes).
- Any other `ViceHook.dll` is in the folder where the mod goes. Ignore the `bin` folder of a ViceHook release you
  unzipped.

What to know:

- On Wine, use ViceHook 0.27.1 or newer. Versions 0.25.0 to 0.27.0 could crash there when the game starts.
- A native Linux launcher that loads only `.so` mods can't run this mod.
- Nobody has reported a run on Linux or on a Mac yet. On a Mac, ViceHook itself is still a preview.

[ViceHook on Linux and Mac](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/linux-mac.md) has the details.

## Your launcher can't load ViceHook

The fix ends up in the save, so it has to run only once, in any launcher. **Nobody has reported moving a save between
two launchers for this yet**, so keep the backup.

1. Close the game. Copy the whole game data folder of your launcher to a safe place, with both `saves` and `storage` in
   it.
2. Set up a launcher that ViceHook supports, with the same game build. Copy **both** folders into its data folder.
3. Fix the save there and save to a new slot.
4. Copy `saves` and `storage` back.

## What has been tested

| What | Result |
|---|---|
| The fix by hand (`flow pass`), with ViceHook 0.9.1 on Windows | It worked. Team Building, Headliners and VCIA Takedown were all given afterwards |
| Version 2.0.0 in the game, with ViceHook 0.30.0 on Windows | It worked on two broken saves: both copies went away. The first save, fixed and loaded again, doesn't have the duplicate. On the second one Team Building was already done, and Headliners started a few minutes after the fix |
| Version 2.0.0 in the game, with VISE 0.9.7 on Windows and the mod in `mods` | It worked on the first of those two saves. The save made afterwards has the mission as completed |
| Version 2.1.0 in the game | **Not tried yet.** The fix is the one of 2.0.0. The keys, the messages and what happens after a fix that can't be confirmed are new |
| Version 2.1.0 outside the game | The logic is tested on a stand-in game, and the finished file with four kinds of stand-in `ViceHook.dll`. `tests/windows.bat` runs both |
| ViceHook 0.31.0 | Not tried yet. Its code for `flow pass` is the same as in 0.30.0 |
| Linux and Mac | No run reported yet |

A report from your setup helps, also when it just works: [open an issue](../../../issues/new/choose).
