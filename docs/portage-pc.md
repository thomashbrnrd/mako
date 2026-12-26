# Les jeux natifs sur Windows et Linux

Souhait de l'utilisateur (2026-12-26). **Un programme GameCube à nous est traduit, joué et photographié sous Linux et Windows** par GitHub, avec sa fenêtre et son image (2026-12-26).
**Aucun vrai jeu n'y a encore été essayé.** Le lanceur, lui, existe déjà sur Windows (`docs/lanceur.md`).

## Pourquoi ce n'est pas une nouvelle traduction
Le jeu est traduit du PowerPC vers du **C**, pas vers de l'ARM. clang en fait ensuite du code pour le processeur de la machine. ARM et x86 rangent les octets dans le même ordre : la
conversion des données de la console est la même.

## Vérifié
- **Linux et Windows, à chaque push** qui touche le moteur (`.github/workflows/engine.yml`) : compilation, `ctest` (dont un programme à nous traduit puis exécuté : mêmes 3 552 réponses que
  Dolphin), puis `tests/demo_disc.py` fabrique un petit disque à nous, traduit et construit comme un jeu ; `tests/show_demo.py` le joue, photographie l'écran et vérifie les couleurs. La photo
  est jointe à chaque passage. Ces serveurs n'ont pas de carte graphique : l'image y est calculée par le processeur, et les performances n'y disent rien. Aucun contenu de jeu n'y va.
- **Path of Radiance en x86-64, sur le Mac par Rosetta**, sans image : journal matériel, son et mémoire identiques à la version ARM sur 8 millions d'accès, vidéo d'intro comprise.
  Pour refaire l'essai (zstd n'est là qu'en ARM : disque ISO seulement) :
  `cmake -S . -B <dossier> -G Ninja -DCMAKE_BUILD_TYPE=Release -DPPC_GEN_DIR=$PWD/build/gen -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_C_FLAGS=-march=x86-64-v3
  -DCMAKE_CXX_FLAGS=-march=x86-64-v3 -DCMAKE_EXE_LINKER_FLAGS=-Wl,-undefined,dynamic_lookup`.

## Choix
- **Changement de thread** (`runtime/fiber.cpp`, testé par `tests/test_fiber.cpp`) : une version arm64 et une x86-64 pour macOS et Linux ; sous Windows, les fibres du système, qui doit
  connaître chaque pile. L'assembleur de `ppc/memory.cpp` n'est qu'une accélération arm64, le C ordinaire sert ailleurs.
- **Mémoire en miroir sous Windows** (`ppc/memory.cpp`) : mêmes adresses que sur Mac, par `VirtualAlloc2` et `MapViewOfFile3` (Windows 10 1803 au moins) ; le reste de l'espace n'est pris qu'à
  la première écriture ou lecture.
- **Compilateur sous Windows** : le clang livré avec Visual Studio ; ses bibliothèques refusent un clang plus ancien.
- **Piège des en-têtes de Microsoft** : un `std::map` y tasse ses éléments à 8 octets. Une structure qui contient un entier de 128 bits doit dire `alignas(16)`, sinon plantage.
- **Dossiers** : `Settings::directory()` : `%APPDATA%\ppcrecomp` sous Windows, `~/.local/share/ppcrecomp` sous Linux.
- **Processeur minimal : x86-64-v3** (depuis 2013), pour sa multiplication-addition fusionnée ; sans elle, chacune est un appel lent.

## Reste à faire
1. **Un vrai jeu sur un vrai PC**, Windows puis Linux, avec le disque du joueur : image, son, manette, sauvegarde ; même journal que sur le Mac.
2. **Réglages en jeu** : la barre de menus est propre au Mac ; ailleurs, options de la ligne de commande et `settings.ini`, en attendant Mako.
3. **Outils** : `tools/games.py`, `drive.py` et les bancs supposent encore un Mac.
4. **Performances face à Dolphin, sur le même PC** : tout a été mesuré sur M4, et x86-64 a 16 registres généraux contre 31.
5. **Compilateur chez le joueur** : clang doit accompagner Mako, sur Mac aussi. C'est la vraie question du produit, sur les trois systèmes. Celui de la machine ne convient pas : un PC n'en a
   pas, un Mac demande les outils d'Apple, et les versions varient. Le LLVM de Homebrew pèse 230 Mo, environ 80 compressés, toutes cibles comprises. Vitesse du code : la même que
   le clang d'Apple (`docs/optimisations.md`). La session du lanceur a essayé le jeu seul en bibliothèque (`game.dylib`, 20 s, sans outils d'Apple), chargé par un moteur déjà compilé.
