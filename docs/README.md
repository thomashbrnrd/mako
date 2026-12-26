# Mako: your childhood games, back on the TV

Play your GameCube and Wii games on your Mac or PC, the way you remember them: plug it into the TV, pick up a controller, choose a game.

**[Download Mako](https://thomashbrnrd.github.io/mako/install.html)**

*A personal experiment, for Apple silicon Macs and Windows 11. For now, the download runs every game with Dolphin, which it can install for you.*

## Which GameCube and Wii games run on the Mac today

<!-- games -->

- **4 games playable**<br>Out of 16 tried as native programs; 8 more get into the game. There are still flaws to fix.
- **−41% processor energy**<br>For each frame, compared with Dolphin: the average of the 10 games measured.
- **−15% processor instructions**<br>For each frame too, in the same 10 games.

<!-- /games -->

**[See the games, one by one](https://thomashbrnrd.github.io/mako/games.html)**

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

[How Mako is built, in two drawings](https://github.com/thomashbrnrd/mako/blob/main/docs/architecture.md)

## The technical question: can it beat a JIT?

That is what I want to find out. Dolphin's just-in-time compiler (JIT) is excellent, after years of careful work. Translating ahead of time (AOT) leaves a compiler more time to optimise. So far it often does better, though not in every game.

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
