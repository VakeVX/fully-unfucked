# Fully Unfucked

**Fully Catered duplicate mission fix**: rescues saves stuck in Chapter 4, with one key.

[Italiano](README.it.md)

**You're in the right place if:** Fully Catered is listed twice · the catering trucks have no blips · two trucks
spawn inside each other · the game crashes at the Fully Catered checkpoint · the mission is stuck on "try again
later" · you did Close Surveillance and Delivery Method before Fully Catered and now the story won't continue.
The Italian version of the game calls the mission *Servizio catering*.

You don't have to go back to an older save.

## Fix it

You need a story save of **build 1.0.2.1** and [ViceHook](https://github.com/0x000NULL/vicehook/releases/latest)
0.10.0 or newer, or VISE 0.7.0 or newer, which brings its own. If you use a mod menu, you most likely have one of them
already. The mod is a single file and needs nothing else.

1. Download `FullyUnfucked.asi` from the [latest release](../../releases/latest) and put it **in the folder where your
   other `.asi` mods are**, usually called `mods`.
2. Start the game and load the broken save. **Stay in free roam, away from the trucks.** After about 20 seconds a hint
   says the mission is duplicated. You don't have to wait for it.
3. Press **Page Up** and wait, up to a minute. When it says **FIXED**, save to a **new slot** from the pause menu.

**Page Down** closes any message. They also go by themselves.

Play on: **Team Building**, then **Headliners**, then **VCIA Takedown**. You can delete `FullyUnfucked.asi` now, or leave
it: it does nothing on a healthy save.

**It works the same on Windows and Linux, with any compatibility layer that can run ViceHook or VISE.** Some can't:
[docs/compatibility.md](docs/compatibility.md) says how to tell, and what to do then.

## If something goes wrong

| It says | Do this |
|---|---|
| Nothing at all | Look for `FullyUnfucked-report.txt` next to the mod. If it isn't there, the mod didn't load: [see here](docs/compatibility.md#it-doesnt-start). If it is, it says why. |
| This save doesn't have the bug | Nothing to fix here. Check that you loaded the right save. |
| A mission is running | Finish or quit it, go to free roam, and press Page Up again. |
| The fix was refused, nothing changed | Wait a few seconds and press Page Up again. |
| Couldn't confirm it. Do NOT save | Load your save again. Nothing on disk has changed as long as you didn't save. |
| Duplicated in a way never tested | The mod won't touch it. Please open an issue. |

For an issue, paste the text of `FullyUnfucked-report.txt`. Never attach a save.

## Is it safe?

- **It asks first.** It only looks at the story until you press the key.
- **It touches one mission**, and only when it sees exactly the known duplicate.
- **It checks its own work.** It says FIXED only after it has seen both copies of the mission go away. The game's
  autosave waits in the meantime.
- **Your old save stays as it was** if you save to a new slot. A copy of your saves folder first is still a good idea.
- **You can read it all.** The logic is one short file, [src/unfuck.h](src/unfuck.h). There's no network code, and the
  only file it writes is its report. Releases are built by CI from this source, with a SHA-256, or build it yourself with
  `build.bat`. It isn't code-signed, so an antivirus may ask about it.

The fix itself is confirmed on one playthrough: Team Building, Headliners and VCIA Takedown were all given and the
story went on normally. If it works for you, or doesn't, please open an issue.

## What it does not do

- The mission is finished without playing it, so you don't get what its own script would have given you along the way.
- One leftover Fully Catered line may stay in the mission list. It's harmless. The offline tool of
  [1.0.0](../../tree/v1.0.0#3-tidy-the-mission-list-optional) removes it.
- Other duplicated missions aren't covered.

## More

- [docs/compatibility.md](docs/compatibility.md): layers, Linux, and what to do if it doesn't start.
- [docs/how-it-works.md](docs/how-it-works.md): the cause, what didn't work, why this does, and doing it by hand.
- [LEGAL.md](LEGAL.md): unofficial fan project, no game files, code, assets or keys. Read it before you contribute.

Credits: the `flow` commands and the research behind them are Ethan Aldrich's
[ViceHook](https://github.com/0x000NULL/vicehook) (MIT). With VISE, the mod uses the story
natives of letilav0's [VISE](https://github.com/letilav0/VISE) (MIT).

Licence: GPL-3.0-or-later, see [LICENSE](LICENSE).
