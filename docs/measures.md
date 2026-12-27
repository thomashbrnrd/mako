# How the games are measured

What the figures of [the games](https://thomashbrnrd.github.io/mako/games.html) mean, and how they are obtained.

## State

| State | Meaning |
| :-- | :-- |
| **Perfect** | Playable, played at length, with no known flaw. |
| **Playable** | A match, a race or a chapter played to its end, the save read back after a restart, music and sound effects checked by ear, full speed, and ten minutes of play without trouble. |
| **In game** | It plays, but one of these is missing. |
| **Menus** | It stops before play. |
| **Does not start** | Nothing is shown. |

No game has been played through yet.

## Picture match

The share of the picture that looks the same as in Dolphin, on the same screens played the same way. The figure of a game is the average of the screens compared.

- **The same** means at most 16 apart, out of 255, on every colour, at the console's own resolution.
- **What moves is left out**: an animation never falls at the same instant on both sides.
- **Not judged**: the place and the proportions of the picture, the rest of the game, and its sound.
- **The reference** is Dolphin, not a real console.

## Performance

Mako and Dolphin play the same scene, the heaviest one measured: a map, a race or a fight. Both run on an Apple M4, at three times the original resolution.

### Instructions per frame

The work asked of the processor for one frame, in millions of instructions. It is the steadiest measure from one run to the next.

### Energy per frame

What the processor spends on one frame, in millijoules: battery and heat. It varies by up to a quarter between runs, and some games have been measured only once.

### Frame time, 99th percentile

How smooth it is: 99 frames out of 100 are at least that quick. 16.7 ms is a perfect 60 frames per second.

### Why not processor use?

It misleads, and so does processor time, given on the page of each game. Mako often keeps a core busy for longer than Dolphin does, but macOS runs it mostly on the efficiency cores, slower and far more frugal.

[All the measurements](https://github.com/thomashbrnrd/mako/tree/main/docs/benchmarks)

## Written for this game

Every disc goes through the same translation. The page of each game says what Mako's code has for one game only.

- **Button icons** are a comfort. **The address of a module**, a game's second program, only makes it faster.
- **A new game may still need work**: several showed something missing, which was then added for every game.
- **For speed only**, some games are also compiled with a recording of how they are played, made by a script.

## Accuracy of the translation

It is checked against Dolphin's interpreter, instruction by instruction: 139 instructions, 3,552 cases, no unexplained difference.
