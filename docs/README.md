# Mako: play your GameCube and Wii games on Mac and Windows

Mako turns the games you own into programs for your computer. Choose one in a menu made for the TV, install it in about half a minute, and play with your controller.

**[Download for Mac](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Mac.dmg)** **[Download for Windows](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Windows.zip)**

*macOS 15 on Apple silicon, or Windows 11 on Intel and AMD. No games included, and [not every game works yet](https://thomashbrnrd.github.io/mako/games.html). Your system asks for a confirmation at the first launch: [how to install](https://thomashbrnrd.github.io/mako/install.html).*

<picture><source srcset="images/mako-menu-dark.png" media="(prefers-color-scheme: dark)"><img src="images/mako-menu.png" alt="Mako's menu, with made-up games"></picture>

## The menus

<table>
<tr>
<td width="50%" valign="top"><picture><source srcset="images/mako-install-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-install.webp" alt="A game's page, with its picture; a ring around the button shows the progress" width="100%"></picture><br><b>Install, then play</b><br>Choose the folder with your games: their covers come by themselves. Each game is installed once.</td>
<td width="50%" valign="top"><picture><source srcset="images/mako-home-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-home.webp" alt="A paused game, with two large buttons, Continue and Quit Game, and the batteries of the controllers below" width="100%"></picture><br><b>HOME menu</b><br>Hold the two middle buttons of the controller for a second to pause, then continue or quit.</td>
</tr>
<tr>
<td width="50%" valign="top"><picture><source srcset="images/mako-controllers-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-controllers.webp" alt="Four players, each with their controller and its battery" width="100%"></picture><br><b>Up to four players</b><br>PlayStation, Xbox and Switch controllers. The PS5 one is the best tested. Everyone presses a button to choose their place.</td>
<td width="50%" valign="top"><picture><source srcset="images/mako-settings-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-settings.webp" alt="Eleven settings, among them the resolution, the aspect ratio, the camera and the sound" width="100%"></picture><br><b>Few settings</b><br>Resolution, widescreen or original picture, button icons, camera, light or dark, English or French. Mako also tells you when a new version is out, and installs it if you accept.</td>
</tr>
</table>

*Your own games appear with their covers. On a Mac, the batteries are not shown yet.*

## Widescreen

GameCube games were made for square televisions. Mako can fill yours: the view shows more on both sides, nothing is stretched, and the counters move to the edges.

Each game is checked before it opens this way: **Mario Kart: Double Dash!!**, up to four players, and **The Legend of Zelda: The Wind Waker** so far. The others keep their original picture. To have it back everywhere, choose Original under Aspect Ratio in the settings.

## Before you start

- **Games**<br>Not every game works yet: [the list](https://thomashbrnrd.github.io/mako/games.html) says how far each one plays. You need your own copies, as .iso, .gcm or .rvz files.
- **Wii**<br>Games that need a Wii Remote are not supported. Encrypted discs [must be converted first](https://thomashbrnrd.github.io/mako/install.html#a-wii-game-does-not-appear).
- **Windows**<br>Seventeen games have been measured, by a script and on one PC, with a GeForce RTX 4060: all keep their full speed, some with a short pause now and then. [What your PC needs](https://thomashbrnrd.github.io/mako/install.html#what-your-pc-needs). [Tell us how yours run](https://github.com/thomashbrnrd/mako/issues/new?template=game.yml).

## Performance

<!-- games -->

Of the 19 games tried, 13 are playable. Mako gives the processor less work than Dolphin in 11 of the 11 measured. The table gives the instructions needed for one frame, in each game's heaviest scene, and the difference in energy.

| Game | Mako | Dolphin | Difference | Energy |
| :-- | --: | --: | --: | --: |
| Fire Emblem: Path of Radiance | 15.2 M | 43.2 M | −65% | −87% |
| Mario Kart: Double Dash!! | 36.7 M | 43.6 M | −16% | −21% |
| Mario Kart Wii | 42.7 M | 44.8 M | −5% | −39% |
| Super Smash Bros. Brawl | 30.9 M | 32.2 M | −4% | −16% |
| Mario Power Tennis | 38.0 M | 45.3 M | −16% | +9% |
| Super Smash Bros. Melee | 23.7 M | 26.7 M | −11% | −47% |
| Super Mario Strikers | 30.7 M | 34.4 M | −11% | −34% |
| Zelda: Twilight Princess | 63.9 M | 65.2 M | −2% | −64% |
| Zelda: The Wind Waker | 75.7 M | 76.8 M | −1% | −39% |
| Fire Emblem: Radiant Dawn | 25.2 M | 30.8 M | −18% | −48% |
| Pokémon XD: Gale of Darkness | 32.1 M | 102.6 M | −69% | −84% |

<!-- /games -->

Why: Mako is a static recompiler. It translates a game's PowerPC code into a native program when you install it, where the Dolphin emulator translates it during play.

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
