# How it works

These notes come from one broken save (Chapter 4, 86.1 %), build 1.0.2.1. Node IDs are story-flow node IDs, and
content IDs are 32-bit hashes, both as they appear in the save.

## The story flow around Fully Catered

| Node | Content | Reached from |
|---|---|---|
| `D9573744` | `a28a5f4d` | Close Surveillance (`1FDF224F`) |
| `BF3459D5` | `af46f8c6` | Delivery Method (`427A4991`), via `7AC3E5B2` → `A2F7B784` → `4B8F1864` |
| `8DBD397B` | `36e707dc` | via `A6268C01` → `467760FE` |

The variants are meant to be alternatives. When one finishes, its port leads to the join node `7D3C5DB2`, which
cancels the branches still waiting (`A2F7B784`, `A6268C01`). If both Close Surveillance and Delivery Method are
done before Fully Catered is played, `D9573744` and `BF3459D5` are **both active** content nodes. Each one has its
content switched on, so the mission gets two sets of trucks and checkpoints. That causes the missing blips, the
interpenetrated trucks and the checkpoint crash.

In the save, the active nodes are in block `d9851844` (ScriptFlow, version 4099, program `5b5eeffe`), field
`aabfe8db`. The mod reads the same list from the running game.

## What didn't work (so you don't have to try it)

- **Removing `af46f8c6` or `a28a5f4d` from the mission list (block `940e954d`).** The list entry goes away, but
  the game re-adds it at load, and the mission stays doubled.
- **Writing completion records (block `5299e475`) and marking the list entries done.** It only hides the list
  entry.
- **A save editor's offline "complete mission" on either node.** The flow state persists, but at load the
  game turns content `a28a5f4d` back on. Nobody knows yet where the save keeps the set of content that is switched
  on.
- **Killing one of the two `0x47E81803` script threads.** They are a generic mission launcher shared with Team
  Building, not the duplicate. The mission goes to "try again later", and the controller starts them again.
- **Adding or removing airport-heist board unlocks** (`e9bcf3c7`): no change.
- **A save editor's "rewind" to before the branch.** Not tried, because it would change the state of about 60 other
  missions.

## What worked

ViceHook's `flow pass D9573744`, run live while the mission is an idle offer. It calls the content's own result
handler with code 0, the same call a mission end makes. The handler switches the content off, stores result 1,
adds the result tokens and queues port `0x362E5B2F` (`completed`). On the runner's next tick the flow moves on.
In the test, the number of active nodes went from 909 to 908, and `BF3459D5` was cancelled through the join.

The save the game wrote straight afterwards shows:

- `D9573744` and `BF3459D5` are not active. `7D3C5DB2`, `A2F7B784` and `A6268C01` are finished.
  `CAAA3E9F` and `14C75192` are newly active.
- The completion record for `a28a5f4d` was written by the game. Token `5bc6d720` is set.
- Team Building (`23DCA5C3`) is on offer. Headliners waits for Team Building. VCIA Takedown waits for Team
  Building and Headliners.
- Still the same: the mission-list bit for `a28a5f4d` (256 instead of 384) and the `af46f8c6` entry. `flow pass`
  sends that bit only for content whose name it knows. The `unfuck.py tidy` of [1.0.0](../../../tree/v1.0.0#3-tidy-the-mission-list-optional)
  sets these offline.

The key difference from the offline edits is that a live pass goes through the game's own handler, so the
content registry is updated in memory, and the game writes it into the next save itself.

## What the mod adds

`src/unfuck.h` runs that same `flow pass D9573744`, with these rules around it:

- **When:** only if `D9573744` and `BF3459D5` are both active and `8DBD397B` isn't. The hook itself refuses during a
  mission. ViceHook can do a pass only in frames that run the story's program, so the mod tries again for up to 10
  seconds when the answer is "try again", and stops if the screen fades out for another save.
- **How often it looks:** one look at the story searches the script heaps, up to 0.3 s in a long session. So the mod
  looks after the screen fades in, until it gets the same answer twice, and then once every five minutes.
- **How:** through ViceHook's `flow pass`. VISE's own `ViceHook.dll` has no such command, so there the mod calls VISE's
  native `_FLOW_PASS_NODE` (`5649534553544F09`) and waits for its status. It makes the same checks and calls the same
  result handler.
- **Success is what the story does, not what the command prints.** ViceHook marks a good pass as an error, because of
  the list bit it can't send. So the mod waits until both nodes are gone, for up to 10 seconds. If the flow stops
  being readable or the number of nodes jumps, another save was loaded, and it doesn't claim a fix.
- **Saves:** the game's autosave is held while the mod works. If a pass can't be confirmed, it stays held for 10
  minutes, so there's time to load the old save again. A save from the pause menu can't be held.
- **The list bit:** after a confirmed fix it calls native `F7049FB4CE6EA969(a28a5f4d, 7)`, the call ViceHook makes
  for missions whose name hash it knows. Bit 7 is 128, and 256 + 128 = 384, the value of a finished entry. The entry
  of the cancelled variant (`af46f8c6`) isn't touched, so it stays at 256. Seen in a save made right after the fix.
- **What the save shows afterwards** (2.0.0, through VISE): `a28a5f4d` has the game's own completion record and 384 in the
  mission list. `D9573744` and `BF3459D5` are gone. `7D3C5DB2`, `A2F7B784` and `A6268C01` are finished, and `CAAA3E9F` is
  newly active. `14C75192`, new after the first fix ever made, isn't active here, so it's not a sign to rely on. Neither
  is Team Building (`23DCA5C3`): it was already on offer in the broken save.
- **Loading:** layers load the mods folder in different orders, and some load a file twice. The mod waits for
  `ViceHook.dll`, looks its functions up by name, and only one copy goes on.

## By hand

If the mod doesn't work for you and you have ViceHook (not VISE), this is what it does, in ViceHook's console. Load the
broken save, stay in free roam, away from the trucks:

```
flow guid D9573744
flow pass D9573744
flow guid D9573744
flow guid BF3459D5
```

The first line must end with `result 0  listening 1 ...`. If it says `not active`, stop. If the pass says "try again", do.
Its "not sent: Discovery bit" line is expected. After a few seconds the last two must both say `is not active`. Then save
to a **new slot**.
