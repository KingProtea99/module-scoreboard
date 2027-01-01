# Scoreboard

Points for every player, a combo multiplier for quick hits, the ranking and the awards at the end of a match. You write what is counted as text; the module keeps the tallies.

- Version 0.1.1, engine 0.9.74 or later, requires the `sim` engine module
- State: `scoreboard::Tally`, one per player
- Code: `sim/Score.h` (rules and ranking), `sim/ScoreSystem.cpp` (registered system), `view/ScoreView.h` (results screen), `editor/Demo.cpp` (demo in the editor)

## Adding

```
tools\module.ps1 add -Project <your project> scoreboard
```

Copy `modules/scoreboard/docs/examples/arena.score` to your project's `assets/score/` and edit it.

## Writing what is counted

```
@format score 1

stat knockout
  title Knockouts
  points 100
  award Striker

stat fall
  title Falls
  awardLeast Untouched
```

| Line | Meaning |
|---|---|
| `title` | What the screen shows: a strings key or the text (default: the name) |
| `points` | What one is worth. Left out: only counted |
| `award` | An award for whoever has the most of this |
| `awardLeast` | An award for whoever has the fewest |

Up to 16 stats and 15 awards. "Star of the match" for the most points is always there (`scoreboard.star` in the strings). A `most` award is not given when nobody has any. A tie goes to the player with the better place. A mistake is reported with its file and line, and the board is then empty.

## Designer surface

```
kind Pawn
  use scoreboard
    comboSeconds 3
order
  scoreboard
```

| | Names |
|---|---|
| Events | `scored` (a row's amount is multiplied by the points gained), `combo` and `comboOver` (by the hits) |
| Actions | `count` (with a stat, amount), `breakCombo`, `reset` |

The ranking needs every player's tally at once, so it is made in code.

**Respawns.** A component on `kind Pawn` belongs to one character: a character that respawns starts over. If your characters can fall or die, have the game declare a `Player` kind and put the system there (`kind Player` in game.compose). That takes a little code: `systems.setup(composition, {"Pawn", "Player"}, ...)`, `systems.place(state.parts, "Player", slot, tick)` for every player at match start and when one joins, and `mealkit::sim::Id<PlayerSlot>{slot, 1}` as the id for `systems.act`.

## From code

```cpp
#include "scoreboard/sim/ScoreSystem.h"
// in your PlayerSlot
MEALKIT_FIELD(scoreboard::Tally, tally, {}, "Score");

scoreboard::count(slot.tally, files.book, tuning.score, knockout); // in World::step()
scoreboard::step(slot.tally);                                     // every tick: the combo window
scoreboard::Standing order[scoreboard::kMaxPlayers];
const u32 players = scoreboard::rank(tallies, playingBits, order);
```

## The screen

`assets/ui/score_results.ui` shows the ranking and who got which award. Fill it with `scoreboard::fill(vm, tallies, playingBits, files, ctx.strings, nameOf)`. The screen code takes the engine's strings, so include `mealkit/loc/Strings.h` there.

## Version history

- 0.1.2: the game text in Japanese, Chinese (Simplified and Traditional), Spanish, French, German and Brazilian Portuguese (machine translated)
- 0.1.1: the docs say how to keep scores through a respawn, and what the screen code includes
- 0.1.0: first version
