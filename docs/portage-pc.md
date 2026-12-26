# Les jeux natifs sur Windows et Linux

Souhait de l'utilisateur (2026-12-26). **Le moteur sans image fonctionne en x86-64** (2026-12-26) ; pas encore d'image sous Linux, rien sous Windows.
Le lanceur, lui, existe déjà sur Windows (`docs/lanceur.md`).

## Pourquoi ce n'est pas une nouvelle traduction
Le jeu est traduit du PowerPC vers du **C**, pas vers de l'ARM. clang en fait ensuite du code pour le processeur de la machine. ARM et x86 rangent les octets dans le même ordre : la
conversion des données de la console est la même.

## Vérifié
- **Linux x86-64**, à chaque push qui touche le moteur (`.github/workflows/engine.yml`, ~1 min 20) : compilation, `ctest` (dont les 3 552 cas comparés à Dolphin), puis traduction et
  compilation d'un programme à nous (celui de `tools/dolphin_semantics.py`). Aucun contenu de jeu n'y va. Ce programme est construit, pas exécuté.
- **Path of Radiance en x86-64, sur le Mac par Rosetta**, sans image : journal matériel, son et mémoire identiques à la version ARM sur 8 millions d'accès, vidéo d'intro comprise.
  Pour refaire l'essai (zstd n'est là qu'en ARM : disque ISO seulement) :
  `cmake -S . -B <dossier> -G Ninja -DCMAKE_BUILD_TYPE=Release -DPPC_GEN_DIR=$PWD/build/gen -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_C_FLAGS=-march=x86-64-v3
  -DCMAKE_CXX_FLAGS=-march=x86-64-v3 -DCMAKE_EXE_LINKER_FLAGS=-Wl,-undefined,dynamic_lookup`.

## Choix
- **Changement de thread** : `runtime/fiber.cpp`, une version arm64 et une x86-64 (macOS et Linux), testées par `tests/test_fiber.cpp`. C'est le seul code du moteur à écrire pour chaque
  processeur ; l'assembleur de `ppc/memory.cpp` n'est qu'une accélération arm64, le C ordinaire sert ailleurs.
- **Processeur minimal : x86-64-v3** (depuis 2013), pour sa multiplication-addition fusionnée ; sans elle, chacune est un appel lent.

## Reste à faire
1. **Un jeu sans image sur un vrai PC Linux**, avec le disque du joueur : même journal que sur le Mac.
2. **L'image sous Linux** : Aurora et SDL3 (Vulkan), dossiers de l'utilisateur, menus (la barre de menus est propre au Mac).
3. **Windows** : autre convention d'appel pour `fiber.cpp`, `setjmp` / `longjmp` d'une pile à l'autre, `mmap` (`ppc/memory.cpp`), tube de pilotage (`runtime/control.cpp`), lecture du
   disque (`recomp/src/disc.cpp`).
4. **Performances face à Dolphin, sur le même PC** : tout a été mesuré sur M4, et x86-64 a 16 registres généraux contre 31.
5. **Compilateur chez le joueur** : clang doit accompagner Mako, sur Mac aussi. C'est la vraie question du produit, sur les trois systèmes.
6. Trois comportements indéfinis en C dans `ppc/ppc_sem.h`, trouvés par `-fsanitize=undefined` : dépassement signé de `mulli`, conversion de NaN en entier dans `ppc_quantized` (types 4
   et 5). Même résultat sur ARM et x86 aujourd'hui. `-fsanitize=address` ne finit pas (sans doute les 4 Gio réservés pour la mémoire du jeu).
