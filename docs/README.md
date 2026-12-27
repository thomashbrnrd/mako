# Mako: play your GameCube and Wii games on Mac and Windows

Mako turns the games you own into programs for your computer. Choose one in a menu made for the TV, install it in about half a minute, and play with your controller.

**[Download for Mac](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Mac.dmg)** · **[Download for Windows](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Windows.zip)** · [How to install](https://thomashbrnrd.github.io/mako/install.html)

<picture><source srcset="images/mako-menu-dark.png" media="(prefers-reduced-motion: reduce) and (prefers-color-scheme: dark)"><source srcset="images/mako-menu.png" media="(prefers-reduced-motion: reduce)"><source srcset="images/mako-video-dark.webp" media="(prefers-color-scheme: dark)"><img src="images/mako-video.webp" alt="Mako's menu, with made-up games: one is chosen, installed, played, paused with the HOME menu, then left"></picture>

**[See the site](https://thomashbrnrd.github.io/mako/)**: the menus, [the games tried](https://thomashbrnrd.github.io/mako/games.html) with how each compares with Dolphin, and [what's new](https://thomashbrnrd.github.io/mako/changelog.html).

Not every game works yet, and on Windows no real game has been checked so far.

## Build from source

On a Mac, with Xcode's command line tools and Homebrew:

```
brew install cmake ninja sdl3 zstd
launcher/build.sh
open build/launcher/Mako.app
```

How it works: [the architecture](https://github.com/thomashbrnrd/mako/blob/main/docs/architecture.md). To help: [how to contribute](https://github.com/thomashbrnrd/mako/blob/main/CONTRIBUTING.md).

## Legal

[MIT license](https://github.com/thomashbrnrd/mako/blob/main/LICENSE). Mako contains no game, artwork or translated code: you need your own copies. Not affiliated with or endorsed by Nintendo. Game names belong to their owners.
