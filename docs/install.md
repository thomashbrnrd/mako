# Install Mako

Mako is at an early stage. It contains no games: you need your own copies, as .iso, .gcm, .rvz or .wbfs files.

## On a Mac

You need a Mac with Apple silicon (M1 or later) and macOS 15 or later.

1. Download [Mako for Mac](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Mac.dmg), open it, and drag Mako into Applications.
2. Open Mako. The first time, macOS blocks it, because Mako is not signed with an Apple developer account. Go to System Settings > Privacy & Security, scroll down, and click "Open Anyway" next to Mako.
3. Choose the folder with your games. The covers come by themselves.
4. Start a game. Three games install in Mako itself: see “Native games” below. For the others, the first time, Mako offers to install [Dolphin](https://dolphin-emu.org), the free app that runs them, from its official site. If you already have it, Mako uses yours.

## On Windows

You need Windows 11, on a PC with an Intel or AMD processor.

1. Download [Mako for Windows](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Windows.zip). Right-click it, choose "Extract All", then open Mako in the new folder. Keep the files of that folder together.
2. The first time, Windows warns you, because Mako is not signed. Click "More info", then "Run anyway".
3. Choose the folder with your games. The covers come by themselves.
4. Start a game. The first time, Mako offers to install [Dolphin](https://dolphin-emu.org), the free app that runs the games, from its official site. Windows may ask your permission, for libraries from Microsoft that Dolphin needs. If you already have Dolphin and Mako does not find it, choose "I Have It" and show it Dolphin.exe.

The Windows version is recent, and has been tried on few computers.

## Your controller

PlayStation, Xbox and Switch controllers are recognised, with nothing to set up. Plug yours in, or pair it in the Bluetooth settings of your computer: on a PS5 controller, hold Create and the PS button until the light flashes; on an Xbox one, hold the small pairing button on top. With several players, open the controllers screen, at the bottom of the menu, to choose who is player 1, 2, 3 and 4.

To pause a game, hold the two small middle buttons for a second (Create and Options on PS5, View and Menu on Xbox): Mako comes back, and lets you continue or quit the game. Save in the game before you quit it. From the keyboard, quit with ⌘Q on a Mac, Alt+F4 on Windows.

## Good to know

- **Wii games:** those that accept a GameCube controller work straight away, like GameCube games. Those that need a Wii Remote are set aside for now.
- **Saves:** they are Dolphin's own, in their usual place.
- **Native games:** on a Mac, Fire Emblem: Path of Radiance, Mario Kart: Double Dash!! and Mario Power Tennis show an Install button. Mako translates the game from your own disc, then plays it without Dolphin. The other games run with Dolphin, and so does everything on Windows.
- **Updates:** [what each version brings](https://thomashbrnrd.github.io/mako/changelog.html). From version 0.7 on, a button appears at the bottom of the menu when a new version is out. Mako then updates itself, only if you say so. An older version is updated by hand, as in step 1.
- **Privacy:** to find covers, Mako sends the disc IDs of your games to GameTDB, reads a list of logos on GitHub, looks there for a new version of itself, and downloads from there what installs the native games. If you ask it to install Dolphin, it downloads it from dolphin-emu.org, and Microsoft's libraries from Microsoft. It sends nothing else.

To report a problem, [open an issue on GitHub](https://github.com/thomashbrnrd/mako/issues), with the version shown at the bottom of Mako's settings.
