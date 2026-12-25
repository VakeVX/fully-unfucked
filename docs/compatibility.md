# Setup and compatibility

Where the file goes, what to do when nothing happens, and what has been tested. To fix your save, start with the
[README](../README.md).

**The mod should run wherever ViceHook 0.10.0 or newer runs.** It only talks to `ViceHook.dll` and has no code of its own
for any launcher or operating system. It needs no menu and no other file. The game has to be build 1.0.2.1, because the
mod knows the story of that build only. If you use VISE, [read this first](#if-you-use-vise).

On this page, your *launcher* is the program that runs the game on your PC. Some pages call it a layer or a runner.

## Where the file goes

**In your launcher's `mods` folder**, with your other `.asi` mods. `ViceHook.dll` is usually in that folder too.

ViceHook's wiki lists
[the mods folder of every launcher it knows](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md). On
Linux it's the same folder, inside the Wine or Proton prefix. [Here's how to find it](#linux-and-mac).

## It doesn't start

Load a save and wait until the game has been running for 3 minutes. Then look for `FullyUnfucked-report.txt` next to the
mod and read its last lines.

| What you find | What to do |
|---|---|
| No report | Nothing loaded the mod. Check that it's in the [right folder](#where-the-file-goes) and that mods are turned on in your launcher. Some launchers start without mods after a crash. If yours did, close the game the normal way and start it again. |
| `ViceHook.dll isn't loaded, and this mod needs it` | The mod was loaded, but ViceHook didn't come within 3 minutes. Install ViceHook. If you have it, `ViceHook.log` says why it didn't start. |
| `this ViceHook.dll is too old` | Update ViceHook to 0.10.0 or newer. |
| `Fully Unfucked`, then its version and ViceHook's | The mod is running. The next lines say what it found. |
| `Fully Catered isn't duplicated here` | This save is healthy. Check that you loaded the right one. |
| `a mission is running, so not now` | Finish the mission or quit it. The mod tries again by itself. |

If a message shows in the game but there's no report, the mod can't write to that folder.

These help too:

- **`ViceHook.log`**, next to `ViceHook.dll`. It says that `FullyUnfucked.asi` is `loaded` or
  `already loaded`. Both are fine, because some launchers load the mod before ViceHook does.
  [ViceHook's troubleshooting page](https://github.com/0x000NULL/vicehook/blob/main/docs/TROUBLESHOOTING.md) explains
  the other lines.
- **`install.bat -Doctor`**, run from the folder you unzipped ViceHook in. It checks every mods folder and changes
  nothing.

## If you use VISE

[VISE](https://github.com/letilav0/VISE) brings a `ViceHook.dll` of its own, so that ViceHook's mods can run there. That
one can't take a single step out of the story, and that's how this version works. The mod notices it, says so in the game
and changes nothing. You can choose:

- **To play the mission**, load the save once with [ViceHook](https://github.com/0x000NULL/vicehook) and let the mod fix
  it there. The fix is in the save, so you can go back to VISE afterwards. Nobody has reported doing that yet.
- **To stay with VISE**, use [Fully Unfucked 2.1.0](../../../releases/tag/v2.1.0). It fixes the save too, but the mission
  counts as completed and you don't play it.

Don't install ViceHook and VISE together. Two files named `ViceHook.dll` in one game can crash it.

## Which launchers can run it

ViceHook has [a page for each launcher](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md). What it
says about yours decides:

| Your launcher | This mod |
|---|---|
| Loads mods | Works as in the README |
| Loads mods after you turn on a setting | Turn that on first |
| Needs ViceHook's loader, or a script hook you add by hand | Set that up first, as ViceHook's page says |
| Can't load ViceHook, or takes only its own kind of mod | Can't run. [Fix the save in another launcher](#your-launcher-cant-load-vicehook) |

## Linux and Mac

The file and the folder are the same as on Windows, inside the Wine or Proton prefix. ViceHook's `install.sh` prints the
folders it used. You can also search for them:

```sh
find ~ -name ViceHook.dll -not -path '*ViceHook-backup*' 2>/dev/null
```

The mod goes in the folder with that file. Ignore the `bin` folder of a ViceHook release you unzipped, and a
`ViceHook.dll` next to `vise_core.dll`: that one is VISE's.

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

The fix works in the game on Windows, with ViceHook 0.30.0. Newer versions should work too.

Nobody has reported from Linux or Mac yet. If you try it there, [tell us how it went](../../../issues/new/choose).
