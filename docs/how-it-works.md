# How it works

What the bug is, what the mod does about it, and how to do the same by hand. If you only want to fix your save, you
don't need this page: read the [README](../README.md).

Everything here is about build 1.0.2.1. The notes about the save come from one broken save, in Chapter 4 at 86.1 %. IDs
are 32-bit hashes, written as they appear in the save.

## The bug

The game keeps its story as a graph, the *story flow*. Each step in it is a *node*. An active node can switch on
*content*, for example a mission with its trucks, blips and checkpoints.

Fully Catered has three nodes, one for each way the story can get there:

| Node | Content | Reached from |
|---|---|---|
| `D9573744` | `a28a5f4d` | Close Surveillance (`1FDF224F`) |
| `BF3459D5` | `af46f8c6` | Delivery Method (`427A4991`), via `7AC3E5B2` → `A2F7B784` → `4B8F1864` |
| `8DBD397B` | `36e707dc` | `A6268C01` → `467760FE` |

They are meant to be alternatives. When one of them finishes, the story goes on to the node `7D3C5DB2`. That node joins
the branches and cancels the ones that still wait (`A2F7B784`, `A6268C01`).

If you do both Close Surveillance and Delivery Method before Fully Catered, `D9573744` and `BF3459D5` are **both
active**, and each one switches on its own content. The mission then has two sets of trucks and checkpoints. That causes
the missing blips, the trucks inside each other and the crash at the checkpoint.

In the save, the active nodes are in block `d9851844` (ScriptFlow, version 4099, program `5b5eeffe`), field `aabfe8db`.
The mod reads the same list from the running game.

## The fix

ViceHook has a console command, `flow pass`, that gives a mission its result as if you had finished it. The fix is one
pass, on `D9573744`:

1. The command calls the content's own result handler with code 0. The game makes the same call at the end of a mission.
2. The handler switches the content off, stores result 1, adds the result tokens and queues the port `0x362E5B2F`
   (`completed`).
3. On its next tick the story moves on to the join node, and that cancels `BF3459D5`.

So one pass removes both copies. In the first test, the number of active nodes went from 909 to 908: the copies went
away, and the next steps of the story came on.

Editing the save file [doesn't do this](#what-didnt-work). A pass goes through the game's own handler, so the game also
updates what it has switched on in memory, and then writes that into the next save itself.

## What the mod does

### It reads the story

When the screen becomes visible, the mod reads the list of active nodes and looks for the three above.

| Active now | What the mod does by itself |
|---|---|
| None or one of the three | Nothing. The save is healthy |
| `D9573744` and `BF3459D5`, but not `8DBD397B` | It offers the fix |
| Any other two, or all three | It says once that the fix was never tested on this. It won't touch the save |
| The list can't be read | Nothing. This is the main menu, a loading screen or another build |

One look can take up to 0.3 seconds in a long session, because it searches the script memory of the game. So the mod
looks until it gets the same answer twice, and then only after the next fade or after five minutes. It believes "can't
be read" only after four times in a row, because ViceHook or VISE can fail for a moment.

### It asks

The offer comes when the story *changes* to the known duplicate. It comes once, after the screen has been visible for 15
seconds, and not during a mission.

A fade alone doesn't bring it back. The screen fades when a save loads, but also when you die, and neither ViceHook nor
VISE says which it was. So if you load the same broken save again, you may have to press Page Down.

### It fixes

1. If the game is autosaving, the mod waits until that's done, for up to 30 seconds. Then it holds back the next
   autosaves while it works. It can't hold back a save from the pause menu.
2. It reads the story again, and goes on only if it still finds the known duplicate.
3. It runs `flow pass D9573744`. ViceHook refuses that during a mission, and can do it only in some frames. The mod
   tries for up to 10 seconds, and stops if the screen fades out.
4. It reads the story until none of the three nodes is active, for up to 10 seconds. This decides if the fix worked, not
   what the command prints: ViceHook marks even a good pass as an error, because of the list entry in step 5.
5. It ticks the mission off in the mission list, with native `F7049FB4CE6EA969(a28a5f4d, 7)`. ViceHook makes the same
   call itself, but only for missions whose name hash it knows. Bit 7 is 128, and 256 + 128 = 384, the value of a
   finished entry. The entry of the other copy, `af46f8c6`, stays at 256, so one line can stay in the list.

A fade in step 4, a list that can't be read or a jump of more than 100 active nodes can mean that another save is
loading. The mod then waits until the screen is visible and the story gives the same answer twice, for up to two
minutes. After that it leaves the mission list alone, because it can't tell which save this is.

### It says how it ended

| What the mod found | What it says |
|---|---|
| No copy is active any more | **FIXED** |
| The same, but the screen faded, the story jumped, or ViceHook had refused | This save doesn't have the duplicate now |
| The pass never started or was refused, and nothing shows a change | The fix didn't start and nothing changed |
| Anything else | The fix ran but I couldn't confirm it. Do NOT save |

Nobody has seen the last one in the game. After it, the mod can't know what state the story is in, so it stays on the
safe side until the game is closed. In every frame it holds the game's autosaves and drops the ones that wait. It
repeats the warning every minute, and it can't start another fix. Reloading the plugins doesn't end this.

### With VISE

VISE brings its own `ViceHook.dll`, and that one has no `flow pass`. There the mod calls VISE's native `_FLOW_PASS_NODE`
(`5649534553544F09`) and waits for its status. It makes the same checks and calls the same result handler.

### How it loads

Some launchers load the mod before ViceHook, and some load it twice. So the mod waits up to 3 minutes for
`ViceHook.dll`, looks up the functions it needs by name, and only one copy of it goes on. It doesn't matter which folder
that `ViceHook.dll` is in. That's why the mod runs from the launcher's `mods` folder with VISE too.

## The keys

| On the screen | Page Up | Page Down |
|---|---|---|
| The offer to fix | Starts the fix | Checks again |
| Another message | Closes it | Checks, and shows the result instead |
| Nothing | Nothing | Checks, and shows the offer or the result |
| "Working on it" | Nothing | Nothing |
| "Do NOT save" | Closes it until the next minute | Shows it again |

- Page Up doesn't count in the first half second of a message, because that press was meant for something else.
- Page Down doesn't count for 5 seconds after each use. When the game starts, it doesn't count until the first check has
  a result, or until 60 seconds have passed.
- The mod reads only the keyboard.

## The report

`FullyUnfucked-report.txt`, next to the mod, says what the mod found, did and showed. The newest lines are at the end,
and an empty line separates the sessions. If the file grows over 256 KB, its older half is removed.

This is a fix in the mod's tests, where a stand-in plays the part of ViceHook and the game:

```text
2026-12-24 01:38:57  Fully Unfucked 2.1.0, ViceHook 0.30.0 [stand-in] on Windows. PAGE UP: answer the message, PAGE DOWN: check the save
2026-12-24 01:38:57  this save: DUPLICATE
2026-12-24 01:38:57  > Fully Catered is duplicated in this save. PAGE UP: fix it. Otherwise this goes away by itself.
2026-12-24 01:38:57  > Working on it. This can take up to a minute. Don't save, load or start a mission.
2026-12-24 01:38:57  flow pass:
runner 00000001  state 00000002  active nodes 902
calling the result handler 0x14823C with code 0 (port 362E5B2F)
the handler returned. By its code it switched the content off
not sent: Discovery bit and stats-bus messages (the content name hash is unknown)
2026-12-24 01:38:57  mission list bit sent
2026-12-24 01:38:57  > FIXED. Now save to a NEW slot from the pause menu. PAGE UP: close.
```

- The first line has the versions of the mod and of ViceHook, and the game's build in brackets. With VISE it also says
  `pass through VISE`, and on Linux `Wine/Proton`.
- A line with `>` is a message that was on the screen.
- After `flow pass:` comes ViceHook's whole answer. The `not sent` line is normal: the mod sends that bit itself, on the
  next line.

## What the save shows afterwards

This is what the game wrote right after two of the fixes:

| In the save | By hand, with ViceHook 0.9.1 | Version 2.0.0, with VISE |
|---|---|---|
| `D9573744`, `BF3459D5` | Not active | Not active |
| `7D3C5DB2`, `A2F7B784`, `A6268C01` | Finished | Finished |
| `CAAA3E9F` | Newly active | Newly active |
| `14C75192` | Newly active | Not active, so it's not a sign to rely on |
| Completion record of `a28a5f4d` | Written by the game | Written by the game |
| `a28a5f4d` in the mission list | 256, still open | 384, finished |
| `af46f8c6` in the mission list | Still there | Still there, at 256 |

After the fix by hand, token `5bc6d720` was set as well. The offline tool of
[1.0.0](../../../tree/v1.0.0#3-tidy-the-mission-list-optional) can finish the entries that stay in the list.

Team Building (`23DCA5C3`) is on offer after the fix, but it already was in the broken save, so that's no sign either.
Headliners waits for Team Building, and VCIA Takedown waits for both.

## What didn't work

So you don't have to try it:

- **Removing `af46f8c6` or `a28a5f4d` from the mission list** (block `940e954d`). The entry goes away, but the game adds
  it again when it loads the save, and the mission stays doubled.
- **Writing completion records** (block `5299e475`) **and marking the list entries as done.** That only hides the entry.
- **"Complete mission" in a save editor, on either node.** The story flow keeps the change, but when the save loads, the
  game switches `a28a5f4d` on again. Nobody knows yet where the save keeps the set of content that is switched on.
- **Stopping one of the two `0x47E81803` script threads.** They aren't the duplicate. They're a general mission launcher
  that Team Building uses too. The mission goes to "try again later", and the story controller starts them again.
- **Adding or removing airport-heist board unlocks** (`e9bcf3c7`). Nothing changed.
- **"Rewind" in a save editor, to before the branch.** Not tried, because it would change about 60 other missions.

## By hand

You can do the same without the mod, in
[ViceHook's console](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/console.md).
[Copy your saves](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/first-ten-minutes.md#1-copy-your-save)
first. Then load the broken save and stay in free roam, away from the trucks.

1. Check that both copies are there:

   ```text
   flow guid D9573744
   flow guid BF3459D5
   ```

   The first answer must have `result 0  listening 1` near its end. If either one ends in `is not active`, stop: this
   isn't the duplicate described here.

2. Pass the first one:

   ```text
   flow pass D9573744
   ```

   If it says `try again`, type it again. The line `not sent: Discovery bit ...` is expected.

3. Wait a few seconds and type the two lines of step 1 again. Now both must end in `is not active`. If they don't, don't
   save: close the game, start it again and load your save.
4. Save to a **new slot**.

Don't use the story page of ViceHook's menu for this. It lists missions by name only, so you can't tell the two copies
apart.

**With VISE** there's no `flow` command, but VISE Menu has the same pass. Nobody has reported trying it on this bug.
Open **World & Time > Mission Replay / Stage Launcher > Active Story Nodes** and pick the Fully Catered with
`0xD9573744` in its description. Press **Skip / Pass Active Node** twice within 3 seconds. Then use **Refresh Active
Story Nodes**: both copies must be gone from the list before you save.
