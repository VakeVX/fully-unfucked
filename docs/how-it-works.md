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
`aabfe8db`. That list is what `unfuck.py check` reads.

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
  sends that bit only for content whose name it knows. `unfuck.py tidy` sets these offline.

The key difference from the offline edits is that a live pass goes through the game's own handler, so the
content registry is updated in memory, and the game writes it into the next save itself.
