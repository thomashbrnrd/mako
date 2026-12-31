# Install Mako

Mako is at an early stage. It contains no games: you need your own copies, as .iso, .gcm or .rvz files.

## On a Mac

You need a Mac with Apple silicon (M1 or later) and macOS 15 or later.

1. Download [Mako for Mac](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Mac.dmg), open it, and drag Mako into Applications.
2. Open Mako. The first time, macOS blocks it, because Mako is not signed with an Apple developer account. [Here is how to open it](#macos-blocks-mako): it takes a minute, once.
3. Choose the folder with your games. The covers come by themselves.
4. Choose a game, then Install. It takes about half a minute; the first one also downloads 24 MB. Then press Start.

### macOS blocks Mako

The first time only:

1. Open Mako from Applications. A message says that Apple cannot check it. Click "Done", **not** "Move to Trash".
2. Open System Settings (Apple menu, at the top left of the screen), then "Privacy & Security" in the list on the left.
3. Scroll all the way down, to "Security". Next to the line about Mako, click "Open Anyway". The button stays there for about an hour: if it is missing, open Mako again, then come back.
4. If macOS asks again, confirm with "Open Anyway" or "Open", then type your Mac's password.

On a Mac in French: "OK" or "Terminé" (**not** "Placer dans la corbeille"), then Réglages Système > Confidentialité et sécurité > "Ouvrir quand même".

These steps are [Apple's own](https://support.apple.com/en-us/102445).

## On Windows

You need Windows 11, on a PC with an Intel or AMD processor: [which one](#what-your-pc-needs).

1. Download [Mako for Windows](https://github.com/thomashbrnrd/mako/releases/latest/download/Mako-Windows.zip). Right-click it, choose "Extract All", then open Mako in the new folder. Keep the files of that folder together.
2. The first time, Windows warns you, because Mako is not signed. Click "More info", then "Run anyway".
3. Choose the folder with your games. The covers come by themselves.
4. Choose a game, then Install. The first one also downloads what installs them all. Then press Start.

### What your PC needs

| | Minimum | Recommended |
| :-- | :-- | :-- |
| System | Windows 11 | Windows 11 |
| Processor | Intel Core of the 8th generation, AMD Ryzen 2000 | Intel Core i5 of the 12th generation, AMD Ryzen 5 5600 |
| Graphics | The one built into the processor | NVIDIA GeForce GTX 1650 or better |
| Memory | 4 GB | 8 GB |

Only one PC has been measured, close to the recommended one: Ryzen 5 5600, GeForce RTX 4060, 16 GB. Seventeen games keep their full speed there, with at most 60% of one processor core. We also held that PC back, to 4 GB of memory, two slowed cores and the lowest speed of its graphics card: at the games' original resolution, Mario Kart: Double Dash!! and Super Smash Bros. Brawl still ran at full speed. With 4 GB, installing a large game takes longer: 9 minutes for Brawl on four threads. The rest of the table is our estimate: no PC with 4 GB, and no graphics built into a processor, has been tried yet. A game can pause for a fraction of a second the first time it shows an effect; it does not the next time.

The [page of each game](https://thomashbrnrd.github.io/mako/games.html) gives its figures. Games on Windows are new, so [tell us how yours run](https://github.com/thomashbrnrd/mako/issues/new?template=game.yml).

## Your controller

PlayStation, Xbox and Switch controllers are recognised, with nothing to set up. Plug yours in, or choose Pair a Controller in Mako, which opens the Bluetooth settings of your computer: on a PS5 controller, hold Create and the PS button until the light flashes; on an Xbox one, hold the small pairing button on top. With several players, open the controllers screen, at the bottom of the menu, to choose who is player 1, 2, 3 and 4.

No controller? Player 1 can use the keyboard: arrows to move, Space is A, S D F are B X Y, E and R are L and R, T is Z, I J K L are the C stick, 1 to 4 the directional pad, Enter is Start. Escape pauses the game.

To buy one, we suggest two, which work with a cable or Bluetooth.

- **<a href="https://link.amazon/B0cJWrDi2" rel="sponsored noopener">8BitDo Pro 2</a>:** with grips, the more comfortable one for long games. Set its switch to S, so that the buttons follow their letters.
- **<a href="https://link.amazon/B09uMauxW" rel="sponsored noopener">8BitDo SN30 Pro</a>:** small and flat, easy to take along.

*Paid links: as an Amazon Associate, Mako's author earns from qualifying purchases. The price is the same for you.*

To pause a game, hold the two small middle buttons for a second (Create and Options on PS5, View and Menu on Xbox): Mako comes back, and lets you continue or quit the game. Save in the game before you quit it. From the keyboard, quit with ⌘Q on a Mac, Alt+F4 on Windows.

## A Wii game does not appear

Most copies of Wii discs, in .iso or .wbfs, are encrypted. Mako cannot read them, and leaves them out of its menu. [Dolphin](https://dolphin-emu.org), a free app, converts them, once per game:

1. In Dolphin, open the folder with your games.
2. Right-click the game, and choose "Convert File...".
3. Choose the format RVZ, leave the other settings as they are, and click "Convert...".
4. Save the new file in a folder that Mako reads, then open Mako again. You can keep or delete the first file.

A game in a .zip does not appear either: unpack it first.

## Good to know

- **Installing a game:** Mako translates it from your own disc into a program for your computer. Games with an arrow are not installed yet. After an update of Mako, some are installed again by themselves.
- **Which games work:** not all of them. [The list](https://thomashbrnrd.github.io/mako/games.html) says how far each one plays: some stop at their menus.
- **Wii games:** those that accept a GameCube controller can be played; those that need a Wii Remote cannot yet. A Wii game is missing from the menu? [Convert it](#a-wii-game-does-not-appear).
- **Language:** the menus follow your system, in English or French. The settings let you choose another.
- **Saves:** if you played a game in Dolphin on this computer, Mako goes on with the same save, and Dolphin gets it back too.
- **Updates:** [what each version brings](https://thomashbrnrd.github.io/mako/changelog.html). A button appears at the bottom of the menu when a new version is out. Mako then updates itself, only if you say so.
- **Privacy:** to find covers, Mako sends the disc IDs of your games to GameTDB, reads a list of logos on GitHub, looks there for a new version of itself, and downloads from there what installs the games. It sends nothing else.

To report how a game runs, [fill in the form](https://github.com/thomashbrnrd/mako/issues/new?template=game.yml); for anything else, [open an issue](https://github.com/thomashbrnrd/mako/issues). The version of Mako is shown at the bottom of its settings.

Versions before 0.7 cannot update themselves: download the new one, as in step 1.
