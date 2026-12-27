# Mako: a launcher for GameCube and Wii games, on Mac and Windows

Mako shows the games you own in a full-screen menu, made for a TV and a controller. It translates each one into a program for your computer when you install it.

**[Download for Mac](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Mac.dmg)** **[Download for Windows](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Windows.zip)**

*macOS 15 on Apple silicon, or Windows 11 on Intel and AMD. No games included. Your system asks for a confirmation at the first launch: [how to install](https://thomashbrnrd.github.io/mako/install.html).*

<picture><source srcset="images/mako-menu-dark.png" media="(prefers-reduced-motion: reduce) and (prefers-color-scheme: dark)"><source srcset="images/mako-menu.png" media="(prefers-reduced-motion: reduce)"><source srcset="images/mako-video-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-video.webp" alt="Mako's menu, with made-up games: one is chosen, installed, played, paused with the HOME menu, then left"></picture>

## The menus

<table>
<tr>
<td width="50%" valign="top"><picture><source srcset="images/mako-install-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-install.webp" alt="A game's page, with its picture; a ring around the button shows the progress" width="100%"></picture><br><b>Install, then play</b><br>About half a minute per game, once.</td>
<td width="50%" valign="top"><picture><source srcset="images/mako-home-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-home.webp" alt="A paused game, with two large buttons, Continue and Quit Game, and the batteries of the controllers below" width="100%"></picture><br><b>HOME menu</b><br>Pause from the controller, then continue or quit.</td>
</tr>
<tr>
<td width="50%" valign="top"><picture><source srcset="images/mako-controllers-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-controllers.webp" alt="Four players, each with their controller and its battery" width="100%"></picture><br><b>Up to four players</b><br>Everyone presses a button to choose their place.</td>
<td width="50%" valign="top"><picture><source srcset="images/mako-settings-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-settings.webp" alt="Nine settings, among them the resolution, the aspect ratio and the sound" width="100%"></picture><br><b>Few settings</b><br>Resolution, aspect ratio, button icons, light or dark.</td>
</tr>
</table>

*The video and the pictures show made-up games, and the installation is sped up. Your own games appear with their covers. On a Mac, the batteries are not shown yet.*

## Features

- **Library**<br>Reads .iso, .gcm and .rvz files from the folders you choose. Covers come from GameTDB.
- **Controllers**<br>PlayStation, Xbox and Switch controllers, up to four players. The PS5 controller is the best tested.
- **HOME menu**<br>Hold the two middle buttons for a second to pause the game, then continue or quit.
- **Updates**<br>Mako tells you when a new version is out, and installs it when you accept.
- **Limits**<br>Not every game works yet: see [the list](https://thomashbrnrd.github.io/mako/games.html). Wii games that need a Wii Remote are not supported, and encrypted Wii discs [must be converted first](https://thomashbrnrd.github.io/mako/install.html#a-wii-game-does-not-appear). On Windows, only a small test disc has been checked so far.

## Performance

Mako is a static recompiler: it translates a game's PowerPC code into a native program when you install it, where the Dolphin emulator translates it during play.

<!-- games -->

Of the 18 games tried, 6 are playable. The table gives the processor instructions needed for one frame, in each game's heaviest scene, and the difference in energy.

| Game | Mako | Dolphin | Difference | Energy |
| :-- | --: | --: | --: | --: |
| Fire Emblem: Path of Radiance | 15.2 M | 43.2 M | −65% | −87% |
| Mario Kart: Double Dash!! | 36.7 M | 43.6 M | −16% | −21% |
| Mario Kart Wii | 42.7 M | 44.8 M | −5% | −39% |
| Super Smash Bros. Brawl | 30.9 M | 32.2 M | −4% | −16% |
| Mario Power Tennis | 38.0 M | 45.3 M | −16% | +9% |
| Fire Emblem: Radiant Dawn | 25.2 M | 30.8 M | −18% | −48% |

<!-- /games -->

*Apple M4, three times the original resolution, 60 frames per second. Energy varies by up to a quarter between runs. [All games](https://thomashbrnrd.github.io/mako/games.html) · [Measurements](https://github.com/thomashbrnrd/mako/tree/main/docs/benchmarks) · [Architecture](https://github.com/thomashbrnrd/mako/blob/main/docs/architecture.md)*

## About the project

Mako is a personal, open source project under the [MIT license](https://github.com/thomashbrnrd/mako/blob/main/LICENSE). Most of the code is written with AI, under supervision, and checked against Dolphin by automatic tests.

[Dolphin](https://dolphin-emu.org) is its reference: the tests and the pictures are compared with it. Thank you to everyone who has contributed to it.

<!-- on GitHub only -->

## Build from source

On a Mac, with Xcode's command line tools and Homebrew:

```
brew install cmake ninja sdl3 zstd
launcher/build.sh
open build/launcher/Mako.app
```

In French: [the launcher](https://github.com/thomashbrnrd/mako/blob/main/docs/lanceur.md), [building a native game](https://github.com/thomashbrnrd/mako/blob/main/docs/construire.md).

## Contribute

Tell us how your games run, or send a change: [how to contribute](https://github.com/thomashbrnrd/mako/blob/main/CONTRIBUTING.md).

## Legal

Mako contains no game, artwork or translated code. You need your own copies.

Not affiliated with or endorsed by Nintendo. Game names belong to their owners.
