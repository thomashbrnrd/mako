# Mako: your childhood games, back on the TV

Play your GameCube and Wii games on your Mac or PC, the way you remember them: plug it into the TV, pick up a controller, choose a game.

**[Download Mako](https://thomashbrnrd.github.io/mako/install.html)**

*A personal experiment, for Apple silicon Macs and Windows 11. For now, the download runs every game with Dolphin, which it can install for you.*

## Which GameCube and Wii games run on the Mac today

<!-- games -->

16 games tried so far as native programs: 4 are playable, and 8 more get into the game. There are still flaws to fix.

| Game | Console | State | How far |
|---|---|---|---|
| Fire Emblem: Path of Radiance | GameCube | Playable | Prologue, battles and saves, played with a controller. |
| Mario Kart Wii | Wii | Playable | With a GameCube controller: a full Grand Prix, battles, up to four players. |
| Mario Kart: Double Dash!! | GameCube | Playable | Full races, two players on one screen. |
| Super Smash Bros. Brawl | Wii | Playable | With a GameCube controller: menus and fights. |
| Asterix & Obelix XXL | GameCube | In game | Reaches the first level. |
| Fire Emblem: Radiant Dawn | Wii | In game | With a GameCube controller: the prologue map, 3D battles and battle saves. |
| Gauntlet: Dark Legacy | GameCube | In game | Reaches the first area. |
| Mario Party 6 | GameCube | In game | A party starts and reaches the board. |
| Mario Power Tennis | GameCube | In game | A match can be played. |
| Super Mario Strikers | GameCube | In game | A match can be played; the field stays black for its first seconds. |
| Super Smash Bros. Melee | GameCube | In game | Fights can be played; the picture is slightly too wide. |
| Zelda: Twilight Princess | GameCube | In game | Save creation and the opening scenes. |
| Harry Potter and the Goblet of Fire | GameCube | Menus | Main menu. |
| Monster Hunter Tri | Wii | Menus | Opening video and title screen. |
| New Super Mario Bros. Wii | Wii | Menus | First screens; needs a Wii Remote, not emulated yet. |
| Zelda: Four Swords Adventures | GameCube | Menus | Save creation and the opening story. |

<!-- /games -->

**[Game by game: what works, and what does not yet](https://thomashbrnrd.github.io/mako/games.html)**

## A console menu, on your Mac

Turning on a GameCube or a Wii was simple: a menu, a controller, and you were playing. Mako brings that back on a Mac. Everything is done with the controller, from the sofa. No settings to go through, no files to edit.

![Mako's menu: a grid of games, with settings, controllers, the time and a quit button below](images/mako-menu.png)

*Shown with made-up games. Yours appear with their own covers.*

- **Your games find their place**<br>Mako looks through your games folder, then fetches the covers and logos.
- **One button to play**<br>The game fills the screen Mako is on, as sharp as that screen: 4K on a 4K TV.
- **One gesture to come back**<br>Hold the two small middle buttons of the controller for a second, and you are in the menu again.

## Play with your PS5 controller

The DualSense works over Bluetooth, with nothing to set up. In Fire Emblem: Path of Radiance, the game's own button icons even turn into ✕ ○ □ △. Other common controllers are recognised too, though not all have been tried.

Friends over? Each player presses a button in turn, and that order, from player 1 to player 4, holds in every game.

![The controllers screen: two DualSense controllers, as player 1 and player 2](images/mako-controllers.png)

## How it works

Dolphin translates the console's code while you play, and does it very well. Mako explores another way: translating it beforehand.

1. **Read your disc**<br>You provide a copy of a game you own. Mako finds the program inside, along with its functions.
2. **Translate it**<br>The game's functions become native Apple silicon code, on your own machine. The result stays there. Until a game is ready, Mako plays it with Dolphin, if you have it.
3. **Play**<br>Graphics go to Metal, at the resolution you choose. Sound, saves and controllers are handled by Mako.

## The technical question: can it beat a JIT?

That is what I want to find out. Dolphin's just-in-time compiler (JIT) is excellent, after years of careful work. Translating ahead of time (AOT) leaves a compiler more time to optimise. Here is where it stands, better or worse: −40% means 40% less work for the processor, or 40% less energy, than with Dolphin.

<!-- measures -->

| Mako compared with Dolphin | Instructions per frame | Processor energy per frame |
|---|---|---|
| **Average** | <span title="10 games measured">**−14%**</span> | <span title="10 games measured">**−41%**</span> |
| Fire Emblem: Path of Radiance (map) | <span title="Mako 15.2 M, Dolphin 43.2 M">**−65%**</span> | <span title="Mako 0.7 mJ, Dolphin 5.4 mJ">**−87%**</span> |
| Mario Kart: Double Dash!! (race) | <span title="Mako 36.7 M, Dolphin 43.6 M">**−16%**</span> | <span title="Mako 5.2 mJ, Dolphin 6.6 mJ">**−21%**</span> |
| Mario Kart Wii (race) | <span title="Mako 42.7 M, Dolphin 44.8 M">**−5%**</span> | <span title="Mako 6.2 mJ, Dolphin 10.1 mJ">**−39%**</span> |
| Super Smash Bros. Brawl (fight) | <span title="Mako 32.7 M, Dolphin 30.7 M">+7%</span> | <span title="Mako 4.0 mJ, Dolphin 4.4 mJ">**−9%**</span> |
| Mario Power Tennis (match) | <span title="Mako 38.0 M, Dolphin 45.3 M">**−16%**</span> | <span title="Mako 7.3 mJ, Dolphin 6.7 mJ">+9%</span> |
| Super Smash Bros. Melee (fight) | <span title="Mako 23.7 M, Dolphin 26.7 M">**−11%**</span> | <span title="Mako 3.2 mJ, Dolphin 6.0 mJ">**−47%**</span> |
| Super Mario Strikers (match) | <span title="Mako 30.7 M, Dolphin 34.4 M">**−11%**</span> | <span title="Mako 3.1 mJ, Dolphin 4.7 mJ">**−34%**</span> |
| Zelda: Four Swords Adventures (story) | <span title="Mako 40.6 M, Dolphin 43.6 M">**−7%**</span> | <span title="Mako 2.2 mJ, Dolphin 6.5 mJ">**−66%**</span> |
| Zelda: Twilight Princess (scene) | <span title="Mako 63.9 M, Dolphin 65.2 M">**−2%**</span> | <span title="Mako 3.4 mJ, Dolphin 9.4 mJ">**−64%**</span> |
| Fire Emblem: Radiant Dawn (fight) | <span title="Mako 25.2 M, Dolphin 30.8 M">**−18%**</span> | <span title="Mako 3.0 mJ, Dolphin 5.8 mJ">**−48%**</span> |

Last measured on 26 December 2026. Mako needs fewer instructions in 9 of these 10 games, and less energy in 9.

<!-- /measures -->

Each game is measured in its heaviest scene, on an Apple M4, at three times the original resolution. And Dolphin runs far more games, far more completely. [All the measurements](https://github.com/thomashbrnrd/mako/tree/main/docs/benchmarks)

## A personal project, and a big thank you to Dolphin

Mako is an experiment, made first of all for myself. It is built largely with AI, under supervision: I set the direction, make the decisions and try the games; the AI writes most of the code. Automatic tests and the comparison with Dolphin act as safeguards.

I have always been a big fan of [Dolphin](https://dolphin-emu.org) and the work of its contributors. Mako checks its pictures and its speed against it, and relies on it for the games it cannot translate yet; it does not aim to replace it. Thank you to everyone who has contributed to it. To play the whole library today, Dolphin is the one to install.

## Try it

**[Install Mako, step by step](https://thomashbrnrd.github.io/mako/install.html)**

To build it yourself on a Mac, with Xcode's command line tools and Homebrew:

```
brew install cmake ninja sdl3 zstd
launcher/build.sh
open build/launcher/Mako.app
```

More, in French: [the launcher](https://github.com/thomashbrnrd/mako/blob/main/docs/lanceur.md), [building a native game](https://github.com/thomashbrnrd/mako/blob/main/docs/construire.md).

Mako contains no game, and never will: no disc image, no artwork, no translated code. You need your own copy.

Mako's own code is under the [MIT license](https://github.com/thomashbrnrd/mako/blob/main/LICENSE): reuse it freely, and keep the notice.

An independent project, not affiliated with or endorsed by Nintendo. Game names belong to their owners.
