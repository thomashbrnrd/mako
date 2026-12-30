# Les jeux natifs sur Windows et Linux

Souhait de l'utilisateur (2026-12-26). **Un programme GameCube à nous est traduit, joué et photographié sous Linux et Windows** par GitHub, avec sa fenêtre et son image (2026-12-26).
**Les jeux de référence y tournent** depuis le 2026-12-29, sur un PC (Ryzen 5 5600, GeForce RTX 4060) : chiffres sur la fiche de chaque jeu, section « On Windows ». Linux : aucun vrai jeu essayé. Le lanceur, lui, existe déjà sur Windows (`docs/lanceur.md`).

## Pourquoi ce n'est pas une nouvelle traduction
Le jeu est traduit du PowerPC vers du **C**, pas vers de l'ARM. clang en fait ensuite du code pour le processeur de la machine. ARM et x86 rangent les octets dans le même ordre : la
conversion des données de la console est la même.

## Vérifié
- **Linux et Windows, à chaque push** qui touche le moteur (`.github/workflows/engine.yml`) : compilation, `ctest` (dont un programme à nous traduit puis exécuté : mêmes 3 552 réponses que
  Dolphin), puis `tests/demo_disc.py` fabrique un petit disque à nous (une case par défaut d'image déjà rencontré dans un jeu : sa couleur si le moteur est juste, magenta ou vide sinon ; en ajouter une à chaque nouveau défaut, et vérifier qu'elle devient fausse quand on le remet), traduit et construit comme un jeu ; `tests/show_demo.py` le joue, photographie l'écran et vérifie les couleurs. La photo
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

## Vulkan plutôt que Direct3D 12 (2026-12-30, décidé avec l'utilisateur)
Même vitesse et mêmes images, mais la moitié de l'attente, ou moins, quand un effet est nouveau. Un passage chacun, effets inconnus de Mako et du pilote (un nombre différent glissé dans chacun),
temps perdu en pauses de plus de 40 ms (Ryzen 5 5600, RTX 4060) :
| | Direct3D 12 | Vulkan |
|---|---|---|
| Melee | 3,8 s, 26 pauses | 2,0 s, 19 |
| Brawl | 6,8 s, 61 pauses | 3,3 s, 34 |
| Pokémon XD | 2,6 s, 24 pauses | 0,8 s, 10 |
| Mario Power Tennis | 4,5 s, 26 pauses | 1,6 s, 13 |

Avec la lecture des sommets sans branches (`docs/optimisations.md`) : Melee 1,0 s, Brawl 2,2, Pokémon XD 0,3, Mario Power Tennis 0,8.
- Un effet : 5 ms pour le traduire, puis 30 à 40 ms dans le pilote (75 à 85 avec Direct3D 12).
- Il prend le relais si Vulkan ne démarre pas ; `PPC_D3D12=1` le force. Seule une carte NVIDIA a été essayée.

## Mesurer sur le PC Windows : pièges (2026-12-29)
- **Écran en veille ou jeu caché** : Windows ne montre plus que 4 images/s (250 à 268 ms chacune). Réveiller l'écran une seule fois avant la mesure : le faire en boucle crée deux à-coups par seconde.
- **Fichiers rouverts souvent** : l'antivirus relit un fichier à chaque fermeture (carte mémoire : 4,6 s de blocage). Garder le fichier ouvert.
- **Un doublement par seconde n'est pas de nous** : Windows règle parfois cet écran à 59,000 Hz au lieu de 59,95 ; lire `DwmGetCompositionTimingInfo` avant d'accuser le moteur.
- **Notre journal date la fin du travail du jeu, pas l'écran** : Mario Party 6 y paraît irrégulier (p99 à 32 ms), mais chaque image reste affichée un rafraîchissement juste (601 sur 601, capture du bureau).
- **Fermer le jeu, ne jamais le tuer** : après un jeu Direct3D 12 tué, le pilote NVIDIA peut laisser l'affichage du jeu suivant à 2 images/s (Vulkan, 10 fois sur 13) ou figé (Direct3D 12, 10 sur 14), jusqu'à la fin, et parfois aux lancements
  suivants. Fermé par sa fenêtre : 0 sur 20. Après un jeu Vulkan, même tué : 0 sur 58. Rien à corriger dans Mako ; recréer la surface n'y change rien, et l'ouvrir en `Mailbox` fige le jeu suivant.
- **Strikers, une anomalie non expliquée** (2026-12-30, 0.15.4) : un passage sur quatre avec des pauses jusqu'à 8 s pendant 45 s ; rien dans le journal de Windows ; les trois suivants normaux (pire image du match : 57 ms).
- **`Mailbox`** : pas mieux que `Fifo`, une quarantaine d'images par seconde arrivent à l'écran au lieu de 59 (Mario Party 6, capture du bureau de Windows).
- **Temps des images** : la sortie d'un programme reste en mémoire sous Windows ; le moteur la vide à chaque image.

## Reste à faire
1. **Un vrai jeu sur un vrai PC Linux** ; sous Windows, le son et la manette restent à essayer à la main.
   Ce que le moteur demande à Windows (relevé sur GitHub, 2026-12-27) : `MSVCP140`, `MSVCP140_ATOMIC_WAIT`, `VCRUNTIME140` et `VCRUNTIME140_1`, absentes d'un PC neuf, donc à
   livrer à côté de lui (Visual Studio les fournit pour cela) ; le reste vient avec Windows 10 ou est déjà copié par la construction.
2. **Réglages en jeu** : la barre de menus est propre au Mac ; ailleurs, options de la ligne de commande et `settings.ini`, en attendant Mako.
3. **Outils** : `tools/games.py`, `drive.py` et les bancs supposent encore un Mac.
4. **Performances face à Dolphin, sur le même PC** : tout a été mesuré sur M4, et x86-64 a 16 registres généraux contre 31.
5. **Compilateur chez le joueur** : à livrer avec Mako, sur les trois systèmes. Essai concluant sur Mac, ci-dessous.

## Compilateur embarqué : `mako-cc` (essai du 2026-12-26)
Dossier `compiler/`, sur `main` depuis le 2026-12-26 avec les écrans Install. `mako-cc FICHIERS JEU SORTIE` compile, sur tous les cœurs, le C que `ppcrecomp emit` a écrit dans JEU, et en fait une bibliothèque ; le moteur la joue avec `--code SORTIE`.
- **De quoi il est fait** : clang et `lld`, l'éditeur de liens de LLVM, réduits au processeur de la machine. `compiler/get_llvm.sh` prend la source officielle (180 Mo, empreinte vérifiée), `compiler/build.sh` construit
  (10 min sur le M4) ; les fichiers qui l'accompagnent (`mako-cc-files` : quelques en-têtes, dont ceux de `ppc/`) vont avec la version du moteur. Rien d'autre n'est demandé à la machine, ni Xcode ni Visual Studio.
- **Taille** (Mac) : 80 Mo, 20,5 Mo compressés (xz), éditeur de liens compris.
- **Moteur et jeu ne partagent aucun nom** (`ppc/ppc_game.h`) : la bibliothèque ne montre que `mako_game`, et le moteur y remplit la table des 16 fonctions que le jeu appelle (17 sous Windows). Même mécanisme sur les trois
  systèmes, et deux copies du moteur ne peuvent pas se mélanger. Un même moteur joue tous les jeux ; un jeu lié à son moteur marche toujours comme avant.
- **Durée**, sur le M4 : Double Dash 24 à 28 s, Brawl 1 min 33 à 1 min 43. Jusqu'à 1,9 Go de mémoire. Le C de `ppcrecomp` s'y ajoute, en moins d'une seconde pour un jeu GameCube.
- **Même jeu** : journaux de Double Dash (1,5 M d'accès matériels, son compris) et de Brawl (300 000) identiques au bit près à ceux des versions normales ; course à deux joueurs à l'image correcte ;
  les 3 552 réponses de Dolphin (test `compiled`, avec `-DMAKO_CC=…`).
- **Vitesse**, Double Dash en course, en M d'instructions par image : 34,1 à 34,6 lié et profilé ; 36,0 à 36,4 à part avec un moteur profilé ; 36,8 à 37,6 avec un moteur sans profil ; Dolphin 42,6 à 43,6.
  Le profil du **jeu** ne sert à rien ici, celui du **moteur** fait gagner 1,3 M : le moteur livré devra être construit avec un profil. `-O2` et des fichiers regroupés n'apportent rien.

- **Linux et Windows** : `.github/workflows/compiler.yml` construit `mako-cc` sur les trois systèmes et lui fait compiler le programme que Dolphin a exécuté : 3 552 bonnes réponses partout. LLVM y prend 40 min la première
  fois, puis il est gardé en réserve. Ce programme n'a ni threads ni image : **aucun vrai jeu** n'a encore été compilé et joué sur PC (le C de Double Dash y compile, sans fonction manquante).

**Fusion** (décidé avec l'utilisateur le 2026-12-26) : avec les écrans « Install » de Mako (branche `install-game`), pas avant, pour ne reconstruire les jeux qu'une fois.

Reste à faire : signer la bibliothèque produite selon ce que macOS exige d'une app distribuée (`lld` la signe déjà pour cette machine), refaire la bibliothèque quand le moteur change, puis « Installer ce jeu » dans Mako.
