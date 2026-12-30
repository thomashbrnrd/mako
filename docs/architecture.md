# How Mako is built

The **launcher**, which everyone sees, and the **recompiler** with its engine, which turns a game into a native library. On a Mac the launcher loads that library
and gives it a part of its window; elsewhere, and for tests, the same game is a program of its own. Dolphin is separate, never modified, for the games that are not ready.

## From the disc to a native game

```mermaid
flowchart LR
  disc[("The player's disc<br>.iso .rvz .nkit<br>its program and its modules")] --> rec["Recompiler<br>recomp/"]
  loaded["Other code seen while playing<br>(unpacked by the game)"] --> rec
  rec -->|"one C function<br>for each of the game's"| cc["C compiler<br>+ profile of a real race, fight…"]
  sem["Meaning of each<br>PowerPC instruction<br>ppc/"] --> cc
  engine["Engine<br>runtime/"] --> cc
  cc --> game["Native game<br>one library per game"]
  dolphin["Dolphin's interpreter<br>3,552 answers kept in tests/"] -.->|checks| sem
```

All of this happens on the player's own machine: no disc, picture or translated code is ever in this repository.

## While you play

```mermaid
flowchart TB
  pads(["Controllers"]) --> launcher
  subgraph launcher["Mako, the launcher — launcher/"]
    page["The menu: a web page<br>web/"] <-->|messages| main["Discs, players, saves, downloads<br>main.cpp, on SDL3"]
    main --- shell["Window and system services<br>shell_mac.mm, shell_win.cpp"]
  end
  main -->|"a game that is ready:<br>loaded, start, pause, quit"| native
  main -->|"any other"| dolphin["The player's own Dolphin"]
  subgraph native["Native game — runtime/"]
    code["The game's code,<br>translated"] <--> console["The console around it<br>clock, threads, disc, sound chip,<br>memory cards, controllers"]
    code -->|"drawing commands"| gx["Graphics<br>gx.cpp, render.cpp"]
  end
  gx --> aurora["Aurora, on Metal (Mac) or Vulkan (PC)"]
  console --> sdl["SDL3: sound, controllers"]
  native <--> saves[("One save per game,<br>shared by both sides")]
  dolphin <--> saves
```

## Where to look

| Folder | What it does |
|---|---|
| `recomp/` | Reads discs, finds the functions, writes the C code |
| `ppc/` | What each instruction does, shared by the translated code and the reference interpreter |
| `runtime/` | The rest of the console, and the picture |
| `compiler/` | On trial: the C compiler to ship with Mako, made of LLVM's libraries |
| `launcher/` | The menu, on macOS and Windows |
| `tools/`, `tests/` | Building the games, comparing with Dolphin, scripted plays |

Keep this page true: a change that moves one of these boxes changes the drawing in the same commit.
