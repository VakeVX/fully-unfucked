# How it works

What the bug is, what the mod does about it, and how to do the same by hand. If you only want to fix your save, you
don't need this page: read the [README](../README.md).

Everything here is about build 1.0.2.1. The notes about the save come from one broken save, in Chapter 4 at 86.1 %. IDs
are 32-bit hashes, written as they appear in the save.

## The bug

The game keeps its story as a graph, the *story flow*. Each step in it is a *node*. An active node can switch on
*content*, for example a mission with its trucks, blips and checkpoints.

Fully Catered has three nodes:

| Node | Content | When it's meant to be on |
|---|---|---|
| `D9573744` | `a28a5f4d` | After Close Surveillance (`1FDF224F`), until Delivery Method is done |
| `BF3459D5` | `af46f8c6` | After Delivery Method (`427A4991`), with one of its two endings |
| `8DBD397B` | `36e707dc` | After Delivery Method, with the other ending |

So the first one is a spare. When Delivery Method ends, the node `858A0B18` cancels `F40FDE92`, the step that leads to
the spare, and everything that hangs from it. Later the real one comes on.

In the broken save `F40FDE92` is cancelled, but `D9573744` is still active. `BF3459D5` is active too, and each one
switches on its own content. The mission then has two sets of trucks and checkpoints. That causes the missing blips, the
trucks inside each other and the crash at the checkpoint.

Nobody knows for sure why the spare stays. The story runs in small steps, a few at a time. If the message that leads to
the spare arrives while the cancel is half done, the spare can come on just after it. A small model of the story does
end up in this state that way, but nobody has seen it happen in the game.

In the save, the active nodes are in block `d9851844` (ScriptFlow, version 4099, program `5b5eeffe`), field `aabfe8db`.

## The fix

The mod finishes what the game left half done. It takes away the spare and leaves the real mission alone:

1. **The node leaves without a result.** ViceHook's console command `flow post D9573744 0` tells the story that the node
   is done, with output 0. That's no output at all, so no other step hears of it and the story doesn't move on.
2. **Its content is switched off**, with native `7467DC6EF5A16C74`. The game makes the same call when a mission ends.
   Step 1 alone leaves the content on.

In the game, the number of active nodes went from 909 to 908, and only `D9573744` left. The save was loaded again, the
mission was played to its end, and the story went on.

Up to 2.1.0 the mod *passed* the spare instead, with `flow pass`. That repairs the save too, but the mission counts as
completed and you don't play it.

## What the mod does

### It looks

Once a second the mod asks the game if the spare's content is on together with one of the two real ones. That costs next
to nothing. The spare alone is normal, and so is a real one alone.

If both are on for ten seconds, and the screen is visible, it reads the list of active nodes. It goes on only if a real
one is active. Without it, the spare could be the only way on for the story.

### It fixes, without asking

1. It takes the two steps above in the same frame. ViceHook can do the first one only in some frames, so the mod tries
   for up to 10 seconds. During a mission ViceHook refuses, and the mod tries again about every 40 seconds.
2. It holds back the game's autosave until everything is checked. It can't hold back a save from the pause menu.
3. It checks once a second that the node is gone and the content is off. It says **FIXED** only after five good checks in
   a row.
4. It ticks the spare off in the mission list, with native `F7049FB4CE6EA969(a28a5f4d, 7)`. Its line would stay open
   otherwise.

If the screen goes dark on the way, another save may be loading. Then the mod says nothing and starts over.

### If it can't

ViceHook can fail, the spare can refuse to go, or it can come back in the same save, even after FIXED. Then nobody knows
what state the story is in, so the mod tells you to close the game without saving. Until you do:

- it tries nothing more;
- it holds back the game's autosave, if ViceHook can do that, and drops the ones that wait;
- it repeats the message every two minutes.

Nobody has seen this in the game.

### What it says

| On the screen | When |
|---|---|
| **FIXED** | The spare is gone and stayed away for five seconds |
| I couldn't fix it | See above |
| This version needs ViceHook | You use VISE, where `flow post` doesn't exist. [What you can do](compatibility.md#if-you-use-vise) |

On a healthy save it shows nothing.

### How it loads

Some launchers load the mod before ViceHook, and some load it twice. So the mod waits up to 3 minutes for
`ViceHook.dll`, looks up the functions it needs by name, and only one copy of it goes on.

## The report

`FullyUnfucked-report.txt`, next to the mod, says what the mod found and showed. The newest lines are at the end. This is
a fix in the mod's tests, where a stand-in plays the part of ViceHook and the game:

```text
2026-12-25 16:03:41  Fully Unfucked 3.0.0, ViceHook 0.30.0 [stand-in] on Windows
2026-12-25 16:03:41  > FIXED. There is one Fully Catered now, and you can play it. Save to a NEW slot from the pause menu.
2026-12-25 16:03:41  Fully Catered isn't duplicated here
```

A line with `>` is a message that was on the screen. The last line comes when the mod has looked at the save again.

## What the story shows afterwards

| Node | Broken save | After the fix | After playing the mission |
|---|---|---|---|
| `D9573744` | Active | Gone | Gone |
| `BF3459D5` | Active | Active | Gone |
| `7D3C5DB2`, where the three meet | - | - | Finished |
| `CAAA3E9F`, the next step | - | - | Active |

Team Building (`23DCA5C3`) is on offer all along, so that's no sign. Headliners waits for Team Building, and VCIA
Takedown waits for both.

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

   Both answers must have `listening 1` near their end. If the second one ends in `is not active`, try `8DBD397B` in its
   place. If you don't find the first one and one of the other two, stop: this isn't the duplicate described here.

2. Take the spare out of the story, then switch its content off:

   ```text
   flow post D9573744 0
   call 0x7467DC6EF5A16C74 0x11D90A8AE6DD51CC 0x8420C201A14B75AB 0
   ```

   If the first line says `try again`, type it again before the second one.

3. Check the result:

   ```text
   flow guid D9573744
   call 0x4EF42D5028285F5F 0x11D90A8AE6DD51CC 0x8420C201A14B75AB
   ```

   The first answer must end in `is not active`, and the second must show `= 0`. If they don't, don't save: close the
   game, start it again and load your save.
4. Save to a **new slot**, and play the mission. Don't use the autosave: the game may have made it between the two lines
   of step 2.

The rules of the story flow come from research by Ethan Aldrich, the author of ViceHook.
