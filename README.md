# Fully Unfucked

**Fully Catered duplicate mission fix**: rescues saves stuck in Chapter 4.

[Italiano](README.it.md)

Fixes the story mission **Fully Catered** (Chapter 4) when it gets **duplicated** and can't be finished, without
going back to an older save.

**You're in the right place if:** Fully Catered is listed twice · the catering trucks have no blips · two trucks
spawn inside each other · the game crashes at the Fully Catered checkpoint · the mission is stuck on "try again
later" · you did Close Surveillance and Delivery Method before Fully Catered and now the story won't continue.
The Italian version of the game calls the mission *Servizio catering*.

> Unofficial fan-made fix, for story saves of **build 1.0.2.1** only. It contains no game files, code, assets or
> keys. Confirmed on one playthrough so far: after the fix, Team Building, Headliners and VCIA Takedown were all
> given and the story went on normally. If it works for you, or doesn't, please open an issue. Read
> [LEGAL.md](LEGAL.md) before you contribute.

## Symptoms

- Fully Catered shows up **twice** in the mission list.
- The catering trucks have **no blips** on the map.
- Touching an unmarked truck spawns **two trucks inside each other**.
- The game **crashes** at the mission checkpoint, or the mission goes to "try again later".
- Because the mission is mandatory, the story can't continue.

## Cause

Fully Catered has variants, one for each mission that can lead to it. If you play **both Close Surveillance and
Delivery Method** before Fully Catered, the story flow makes **two variants live at the same time**
(`D9573744` and `BF3459D5`). Both register their trucks and checkpoints, and they collide.

Editing the save offline does not help: when the save loads, the game turns the second variant back on. What
works is finishing one variant **live, in game**, the same way a mission end does. The story then closes the
other variant by itself. [docs/how-it-works.md](docs/how-it-works.md) has the details and the dead ends.

## 1. Check your save (optional, read-only)

`unfuck.py check` tells you whether a save has the bug. It never writes.

You need:
- Python 3.9 or newer.
- [Save Garage](https://github.com/NotHGM/save-garage), whose engine reads the saves, with its
  `requirements.txt` installed. Tested with commit `d0767100`.
- The keys file Save Garage uses. Its README explains where to get it. This repository does not include or link
  any keys.

```
python unfuck.py --save-garage C:\tools\save-garage --keys C:\path\to\keys-file check "<your saves folder>"
```

You can also set the `SAVE_GARAGE` and `SAVE_KEYS` environment variables. The path can be the saves folder, one
`SARCnnnn~...` save folder, or its `vN` folder. Example output:

```
SARC0011   Delivery Method
    active: BF3459D5  Fully Catered (variant after Delivery Method, content af46f8c6)
    active: D9573744  Fully Catered (variant after Close Surveillance, content a28a5f4d)
    mission list: a28a5f4d=256, af46f8c6=256
    DUPLICATE: two Fully Catered variants are active at once. This is the bug.
```

The exit code is 2 if any save has the duplicate, 0 if none does, and 1 on errors.

## 2. The fix (in game)

You need [ViceHook](https://github.com/0x000NULL/vicehook) **0.9.1** or newer (tested: 0.9.1, commit `baeb45c`).
Its `flow` console commands do the work.

1. **Back up** your whole saves folder.
2. Load the broken save. Stay in **free roam**. **Don't start Fully Catered**, and don't go near the trucks.
3. Open the ViceHook console and type:
   ```
   flow guid D9573744
   ```
   The line must end with `result 0  listening 1 ...`. If it says `not active`, stop: this save is in a different
   state. Run `unfuck.py check` on it, or open an issue.
4. Run the fix:
   ```
   flow pass D9573744
   ```
5. Wait a couple of seconds, then check:
   ```
   flow guid D9573744
   flow guid BF3459D5
   ```
   Both must say `is not active`.
6. **Save to a new slot.** Don't overwrite your old save.
7. Optionally, run `unfuck.py check` on the new save. It should say `Fully Catered is done` and
   `Team Building is on offer`.

From here, play on: **Team Building**, then **Headliners**, then **VCIA Takedown**.

**About the "(error)" mark.** After `flow pass`, ViceHook prints
`not sent: Discovery bit and stats-bus messages (the content name hash is unknown)`. That line is expected. The
pass itself succeeded if it reports that the handler returned and queued port `0x362E5B2F`. The only thing missing
is the mission-list bit, which the optional step 3 fixes.

### If the ViceHook console won't open: FlowFile

`FlowFile.asi` is a tiny ViceHook plugin in [flowfile/](flowfile/). It runs `flow` commands from a text file
instead of the overlay console.

1. Build it with `flowfile\build.bat`, from "x64 Native Tools Command Prompt for VS". Or take `FlowFile.asi` from
   a release, which CI builds from this source along with its SHA-256.
2. Put it next to `ViceHook.dll`, in the mods folder that gets loaded, and start the game. `flowout.txt`
   appears in that folder, ending with `FlowFile ready`.
3. Write the commands from step 2 into `flowcmd.txt` in the same folder, one per line. FlowFile runs them within
   a second, appends the answers to `flowout.txt`, and empties `flowcmd.txt`.
4. Remove `FlowFile.asi` when you're done.

FlowFile only reads `flowcmd.txt` and writes `flowout.txt` in its own folder. It calls only ViceHook's exported
`scriptRegister`, `scriptWait` and `flowRun`. It has no network code.

## 3. Tidy the mission list (optional)

The pass can't send the mission-list bit, so Fully Catered may still be listed. To clean that up offline, run
this on the **new** save:

```
python unfuck.py --save-garage ... --keys ... tidy "<saves folder>\SARC0012~..." --out C:\unfuck-out
```

It works only on a save where Fully Catered is already done. It changes **only** the mission-list block: the
variant you finished is marked done, as the game would have done, and the cancelled variant is removed. It writes
a copy. Copy its `0` and `1` over the save's, keeping a backup.

## What it does not do

- The live pass finishes the mission without playing it, so you don't get what the mission's own script would
  have given you along the way. The story itself moves on normally.
- It doesn't touch any other mission, and it doesn't rewind anything.
- Other duplicated missions aren't covered. The same approach (`flow pass` on one variant while it's an idle
  offer) may work for them, but it's untested.

## Security

Everything here is small enough to read in a few minutes, and nothing connects to the network. Build FlowFile
yourself, or compare a release's SHA-256 with the one in the CI log.

## Credits

- Save reading: [Save Garage](https://github.com/NotHGM/save-garage) (GPL-3.0).
- The `flow` commands and the story-flow research behind them: Ethan Aldrich's
  [ViceHook](https://github.com/0x000NULL/vicehook) (MIT).

## License

GPL-3.0-or-later, since `unfuck.py` uses Save Garage's GPL-3.0 engine. See [LICENSE](LICENSE) and
[LEGAL.md](LEGAL.md).
