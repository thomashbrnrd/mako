# Les jeux natifs sur Windows et Linux

Souhait de l'utilisateur (2026-12-26). Pas commencé : ceci dit ce qui est prêt et ce qui manque, d'après une lecture du code, sans essai sur PC.
Le lanceur, lui, existe déjà sur Windows (`docs/lanceur.md`).

## Pourquoi ce n'est pas une nouvelle traduction
Le jeu est traduit du PowerPC vers du **C**, pas vers de l'ARM. clang en fait ensuite du code pour le processeur de la machine, ARM ou x86. Les deux sont petit-boutistes : la
conversion des données de la console, gros-boutistes, est la même.

## Déjà portable
- Le recompilateur, la sémantique des instructions (`ppc/ppc_sem.h`, vecteurs de clang compris), les jeux traduits, le son, le disque, les cartes mémoire.
- Aurora (Direct3D 12 et Vulkan) et SDL3 ; Dawn est fourni compilé pour Windows et Linux.

## À écrire
1. **Changement de thread** (`fiber_switch`, `runtime/native.cpp`) : 20 lignes d'assembleur arm64. Il en faut l'équivalent x86-64, et Windows garde d'autres registres que Linux. Attention
   aussi à `setjmp` / `longjmp` d'une pile à l'autre sur Windows.
2. **Accès rares à la mémoire** (`PPC_RARE_CALL`, `ppc/memory.cpp`) : assembleur arm64, avec un repli en C déjà prévu ailleurs. Seule la vitesse en dépend.
3. **Système** : `mmap` (`ppc/memory.cpp`), tube de pilotage (`runtime/control.cpp`), lecture du disque (`recomp/src/disc.cpp`), dossiers de l'utilisateur, menus.
   Linux a presque tout cela à l'identique.
4. **Compilateur chez le joueur** : clang doit accompagner Mako, sur Mac aussi. C'est la vraie question du produit, sur les trois systèmes.

## À vérifier
- **Virgule flottante** : `fma` exige un processeur avec FMA3 (sinon juste, mais très lent) ; NaN et conversions hors limites diffèrent entre ARM et x86. `tests/test_dolphin.cpp` compare
  3 552 cas aux réponses de Dolphin et tourne sans console ni jeu.
- **Performances** : tout a été mesuré sur M4. x86-64 a 16 registres généraux contre 31 : les registres du jeu gardés en local y tiendront moins bien.

## Ordre proposé
1. Linux x86-64, sans image, sur un serveur de GitHub : `ctest` seulement (aucun contenu de jeu n'y va).
2. Un jeu sans image, sur un PC avec le disque du joueur : journal matériel identique à celui du Mac (`--max-mmio`).
3. L'image, puis Windows, puis la mesure face à Dolphin sur le même PC.
