# Where it works

**The rule: where ViceHook 0.10.0 or newer, or VISE 0.7.0 or newer, runs, this mod should run too**, on Windows or Linux. It has no code of its own
for any compatibility layer or operating system. It only talks to `ViceHook.dll`. It needs no menu and no other file.
The other requirement is build 1.0.2.1: ViceHook's story commands know no other.

It can't work where ViceHook can't load. No mod could change that. There's still a way out, see
[below](#your-layer-cant-load-vicehook).

## What has been tested

| | |
|---|---|
| The fix itself (`flow pass`) | Confirmed in game once, on Windows, with ViceHook 0.9.1 |
| The 2.0.0 mod in game, with VISE | Confirmed on Windows, on one save: both copies went away, and the save made afterwards has the mission as completed. Loaded again, it doesn't have the duplicate |
| The 2.0.0 mod in game, with ViceHook | Confirmed on Windows, with ViceHook 0.30.0, on the same broken save: both copies went away. The save made afterwards, loaded again, doesn't have the duplicate |
| The 2.0.0 mod outside the game | The logic on a stand-in game, and the compiled file under Wine with a stand-in `ViceHook.dll` |
| Linux, in game | No run reported yet |

A report from your setup helps, also when it just works: [open an issue](../../../issues/new/choose).

## ViceHook or VISE?

There are two different files named `ViceHook.dll`. One is ViceHook. The other comes with
[VISE](https://github.com/letilav0/VISE), to run ViceHook's mods, and it doesn't have the `flow pass` command. The mod
notices which one is there and asks VISE for the same pass in VISE's own way. You don't have to do anything. The first
line of the report says `pass through VISE` when it does.

If VISE refuses, the reason is in `vise.log`. Keep only one of the two in your setup: two hooks can crash the game.

## Which kind of layer do you have?

ViceHook keeps the list, by name and with each mods folder:
[Other layers](https://github.com/0x000NULL/vicehook/blob/main/docs/INSTALL.md#other-layers). What it says there
decides:

| Your layer | This mod |
|---|---|
| Loads ViceHook from a mods folder | Works as in the README |
| Loads mods only after you turn on a setting | Turn it on first |
| Has no mods loader, but ViceHook's optional loader starts there | Add that loader first, as ViceHook's page says |
| Has no way to load ViceHook, or takes only its own kind of mod | Can't run. Fix the save [in another layer](#your-layer-cant-load-vicehook) |

## Where the file goes

In the folder your layer loads `.asi` mods from, next to the ones you already have. `ViceHook.dll` may be in another
folder. If you have no other mods, put it next to `ViceHook.dll`.

**On Linux it's the same folder**, inside the Wine or Proton prefix. ViceHook's `install.sh` prints the folders it used.
Or search for it:

```sh
find ~ -name ViceHook.dll -not -path '*ViceHook-backup*' 2>/dev/null
```

Ignore the `bin` of a ViceHook release you unzipped. On Wine, ViceHook's changelog lists a startup crash in 0.25.0 to
0.27.0, so use 0.27.1 or newer there. A Linux-native layer that loads only `.so` mods can't run ViceHook.

## It doesn't start

`FullyUnfucked-report.txt` appears next to the mod once you're in the game.

| | |
|---|---|
| There's no report | The layer didn't load the file. Is it in the folder your other `.asi` mods load from? Are mods turned on? A layer may also start in a safe mode without mods after a crash |
| "ViceHook.dll isn't loaded" (after 3 minutes) | Install ViceHook, or check that your layer can run it |
| "this ViceHook.dll is too old" | Update ViceHook to 0.10.0 or newer, or VISE to 0.7.0 or newer |
| The first line has a ViceHook version, but nothing happens in game | Press Page Up. The answer is in the report too |

## Your layer can't load ViceHook

The fix ends up in the save, so it only has to run once, anywhere. **Nobody has reported trying this between two layers
yet**, so keep the backup.

1. Back up the whole game data folder of your layer, both `saves` and `storage`.
2. Set up a layer that ViceHook supports, with the same game build, and copy **both** folders into its data folder.
3. Fix the save there and save to a new slot.
4. Copy `saves` and `storage` back.
