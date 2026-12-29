# Rendu natif : constats et plan (2026-12-09)

Objectif : afficher le jeu avec un moteur de rendu moderne (Metal sur le M4) qui reçoit le flux GX du jeu.
On abandonne l'émulation du GPU façon Dolphin (VideoCommon). Bénéfices attendus : coût CPU et GPU
plus bas, résolution libre, widescreen, textures HD, puis 60 fps.

## Constats
- **Pas de symboles publics** pour Path of Radiance : pas de projet de décompilation, pas de fichier
  `.map` sur le disque.
- SDK GameCube du **10 novembre 2004 (`0x2301`)**, d'après les bannières `<< Dolphin SDK - GX … >>` (OS,
  DVD, VI, PAD, AI, AR, ARQ, DSP, CARD, GX, EXI, SI, THP, GBA). Le moteur 3D du jeu (Intelligent Systems)
  laisse les noms de ses fichiers source : `GActor.c`, `GShape.c`, `GMaterial.c`, `GCamera.c`, `GAnim.c`,
  `Prim2D.c`.
- Écritures directes dans le FIFO GPU (`0xCC008000`), mesurées avec `tools/gx_usage.py` : 3 508 stores,
  répartis dans environ 67 fonctions. Environ 25 sont regroupées vers `0x8022xxxx` (bibliothèque GX du
  SDK). Les autres sont du code du jeu qui envoie ses sommets « en ligne » (`GXPosition3f32` etc. inlinés).
  Conséquence : **intercepter seulement les fonctions GX ne suffit pas**, il faut aussi capter les
  écritures FIFO du code du jeu.
- **Aurora** (`github.com/encounter/aurora`, MIT, C++20, SDL3 + Dawn/WebGPU → Metal) réimplémente le SDK
  (GX, PAD, DVD via nod, CARD, VI, THP, OS en partie). Son GX **écrit un vrai flux FIFO**, qu'un
  `command_processor` décode : registres BP, CP et XF, chargements indexés, tracés. Il gère aussi
  résolution, widescreen, packs de textures et manettes `SDL_Gamepad` (DualSense comprise).
- Ce qu'Aurora ne fait pas avec un flux venant du matériel, car il attend des pointeurs hôte passés par ses
  propres commandes `GX_AURORA_*` :
  - bases des tableaux de sommets (registres CP `0xA0`–`0xAF`) ;
  - adresses de textures et de palettes (registres BP image3 et TLUT) ;
  - `GX_CMD_CALL_DL`, qu'il ignore (« nested ») ;
  - copies EFB et XFB, jetons de synchronisation (draw done, interruptions PE) attendus par l'OS du jeu.

## Architecture proposée
Code du jeu recompilé (DolRecomp)
→ écritures à `0xCC008000` captées par le runtime
→ **adaptateur FIFO → Aurora** (le cœur du travail) :
  - traduction des adresses physiques GameCube en pointeurs dans la RAM émulée ;
  - textures décodées et mises en cache par hash ;
  - display lists suivies récursivement ;
  - copies EFB vers des textures, XFB vers l'écran ;
  - jetons et interruptions renvoyés au jeu
→ `command_processor` d'Aurora → WebGPU → Metal.

Le reste (OS, threads, DVD, audio, manette, carte mémoire) se fait par étapes : d'abord en gardant
ModernGekko, puis en passant par le SDK d'Aurora, ce qui demandera de retrouver les fonctions du SDK dans
le DOL.

## Jalons proposés
1. **Rejouer une image du jeu hors ligne.** Enregistrer une trace FIFO dans Dolphin (Outils → FIFO Player
   → Enregistrer, fichier `.dff`). Un petit outil C++ la relit et la rend avec Aurora. Ça valide
   l'adaptateur (adresses, textures, display lists, copies EFB) sans toucher au CPU ni à l'OS. On peut
   comparer pixel par pixel avec l'image de Dolphin. Le format `.dff` sera relu depuis sa description, sans
   copier de code GPLv2.
2. **Branchement en direct** : le runtime envoie le FIFO du jeu à l'adaptateur à chaque image, et Aurora
   remplace le moteur vidéo de Dolphin.
3. **Runtime maison** : OS, DVD, PAD et CARD via le SDK d'Aurora, après identification des fonctions du
   SDK (comparaison avec dolsdk2004). Ce runtime remplace ModernGekko et sort de la dépendance à Dolphin.
4. Améliorations par jeu : résolution, widescreen, glyphes DualSense, 60 fps.

## Points ouverts
- Dawn : **binaire précompilé retenu** (2026-12-09), `dawn-darwin-arm64` v20260807 publié par l'auteur
  d'Aurora. Aurora `f77492f` est compilé dans `~/dev/_ext/aurora` ; l'exemple `simple` tourne en Metal sur
  le M4.
- Langage : Aurora est en C++, donc le runtime serait en C++ plutôt qu'en Rust/Cranelift (direction
  initiale, non confirmée).
- Licence : le code généré par DolRecomp inclut ses en-têtes runtime (GPL-3.0). Tant qu'on en dépend, le
  port reste GPL. Aurora (MIT) n'ajoute pas de contrainte.
- Le gain réel face à Dolphin n'est pas mesuré : il le sera au jalon 2.

## Branchement en direct (2026-12-09)
Fait sans passer par une trace Dolphin : notre runtime décode déjà le FIFO, et `runtime/render.cpp` transmet
chaque commande à Aurora (`aurora::gx::fifo::write_data`, en-tête interne), listes d'affichage dépliées.
Écarts entre un flux matériel et ce qu'Aurora attend, corrigés dans l'adaptateur :
- bases des tableaux (CP `0xA0`–`0xAF`) → `GX_AURORA_LOAD_ARRAYBASE` (pointeur dans la RAM émulée) ;
- textures → `GX_AURORA_LOAD_TEXOBJ` après l'image3 ou la référence TLUT ; palettes → `GX_AURORA_LOAD_TLUT`,
  les décalages TMEM étant ramenés à ses 20 emplacements ; contenu haché par Aurora (pas d'identifiant) ;
- copies EFB : source, destination et format vers les commandes `GX_AURORA_LOAD_COPY_*` ;
- scissor (BP `0x20`, `0x21`, `0x59`) : le matériel ajoute 342, Aurora attend des coordonnées brutes ;
- viewport : biais 342 au lieu de 340, et plage de profondeur hors de [0, 1] refusée par WebGPU ;
- tracés coplanaires (`GXSetCoPlanar`, genMode bit 19, 2026-12-26) : l'adaptateur retient le dernier triangle tracé sans ce bit (souvent invisible, « cull
  all »), en tire le plan de profondeur et l'envoie par `GX_AURORA_SET_DEPTH_PLANE` (ajoutée à Aurora) ; le shader écrit alors la profondeur du plan pour chaque
  pixel. Remplacer la ligne de profondeur de la projection ne suffit pas : les arrondis diffèrent d'un modèle à l'autre et le sol masque encore les lignes.

Premier écran correct : avertissement santé et sécurité.

## Écran large et caméra (2026-12-27)
Deux options du moteur, dans `settings.ini` ou en ligne de commande ; dans Mako, réglages « Aspect Ratio » et « Camera ».

- **`widescreen=auto`** (par défaut) : un jeu GameCube s'ouvre en 16:9 s'il est dans la liste des jeux vérifiés, `plays_wide()` de `game_patches.hpp` ; sinon en 4:3. Y entrer demande : les bords
  en mouvement, les menus, l'écran partagé s'il y en a un, et la vitesse. `1` ou `--widescreen` force le 16:9, `0` ou `--original-aspect` le 4:3 (utilisé par `bench_dolphin.py` et
  `compare_images.py`, Dolphin étant en 4:3).
- **Règles générales**, dans `widen()` de `render.cpp` :
  - la projection de chaque dessin 3D est resserrée, donc la scène montre plus de décor sur les côtés ; en écran partagé à quatre, autour du centre de chaque quart (une vue qui touche le bord
    droit prouve que l'écran est partagé ; une texture se dessine depuis la gauche) ;
  - la 2D garde ses proportions ; `screen_sides.hpp` regroupe les éléments qui se touchent : un groupe entièrement à gauche va au bord gauche, à droite au bord droit, sinon il reste au
    centre. Ce qui est caché hors de l'écran le reste ;
  - une image qui commence par un fond 2D, ou sans aucune vue 3D, est un menu : tout y reste au centre, ses colonnes et ses mots ensemble (avertissement de Pokémon XD, dont le texte partait à gauche). Un rectangle qui remet aussi la profondeur à zéro n'est pas un fond, il efface l'écran ;
  - ce qui couvre toute la largeur (fondus, fonds, même en morceaux qui se touchent) est étiré ;
  - la largeur est celle de l'image affichée, pas de la zone de dessin : Path of Radiance dessine sur 640 points et en montre 608 ;
  - un dessin 3D qui montre une copie de l'écran là où il se trouve (chaleur, eau) lit cette copie resserrée d'autant (`narrow_screen_copy`) : sans cela, Peach était en double dans Sunshine ;
  - un haut morceau du groupe central qui dépasse d'un seul côté est la bordure d'un cache (la longue-vue de Wind Waker) : elle suit le bord de l'écran, le reste le centre (`border()`) ;
  - la zone de découpe suit ce qu'elle coupe (`move_scissor`) : sinon la jauge de souffle de Wind Waker perdait sa moitié droite. Case « a scissor in a wide picture » de notre disque, joué en 16:9 ;
  - une vue 3D en miroir (échelle horizontale négative) est une interface à plat, traitée comme la 2D (Pokémon XD, 2026-12-29) : ses barres de vie et ses menus flottaient au bord du 4:3. Case
    « an interface seen by a mirrored camera » de notre disque ;
  - Aurora ne lit la projection que si ses sept registres arrivent ensemble.
- **D'abord, le 16:9 du jeu s'il en a un** (demande de l'utilisateur, 2026-12-29) : ne pas élargir nous-mêmes. Super Mario Strikers a le sien, dans ses options ([wiki de Dolphin](https://wiki.dolphin-emu.org/index.php?title=Super_Mario_Strikers)) ;
  Mako ne s'en sert pas encore. Ne jamais étirer : plus de décor, mêmes proportions.
- **Par jeu** : `flat_scenery()`, les fonds de menu qui sont des modèles 3D (Wind Waker) ; `world_label()`, les étiquettes qui suivent un objet (« P1 » dans Double Dash) ; `patch_culling()`, ce que
  le jeu accepte de dessiner. Wind Waker, Double Dash et Sunshine sautent tout ce qui sort du 4:3 : personnages et arbustes surgissaient sur les côtés (vu par l'utilisateur). Dans les trois, une
  constante lue par ce seul calcul donne la moitié de l'angle de vue ; les deux tiers élargissent d'un tiers au moins.
  Quand la constante sert ailleurs (Pokémon XD), c'est l'instruction qui change, avant la traduction : `kPatches`, `recomp/src/dol.cpp`.
- **Trouver ce qu'un jeu cache** : resserrer bien plus la projection (0,45) dans une copie d'essai du moteur. Ce que le jeu ne dessine pas devient un vide au milieu de l'image ; une capture
  normale ne le montre pas.
- **Coût** (un passage chacun, millions d'instructions par image) : Double Dash à quatre joueurs, 20,1 en 4:3 et 20,3 en 16:9 ; Wind Waker, scène calme de l'île, aucun mesurable.

| Jeu | 16:9 | Vu | Reste à faire |
|---|---|---|---|
| Double Dash | d'office | menus, un, deux et quatre joueurs ; quatre joueurs sur dix circuits | six circuits, batailles |
| Pokémon XD | d'office | menus, combats à deux et à quatre Pokémon, laboratoire, personnages près des bords | transition en mosaïque entre deux menus : quelques tuiles en 4:3 pendant un tiers de seconde ; les messages courts vont au bord, les longs restent au centre |
| Wind Waker | d'office | Outset, menus, longue-vue, nage, deux parties de l'utilisateur | deux bandes plus sombres autour de « SAVE » ; gravures de la légende étirées |
| Sunshine | sur demande | choix du fichier, piste d'atterrissage, pause | la suite du jeu ; une partie de l'utilisateur |
| Path of Radiance | sur demande | menus, carte du prologue | les unités et les fleurs disparaissent près du bord : `8004E300` compare leur position à 0 et 608 (`80377348`, seul lecteur), mais ce zéro sert partout, il faudrait changer le code traduit ; le titre du résumé de la carte est étiré |
| Melee | sur demande | menus, quatre combats, trois terrains | ciel trop étroit (coins noirs) ; étiquettes « CP » écartées de leur combattant ; loupe au milieu de l'image |

- **`modern_camera=1`** (par défaut ; `--original-camera` l'enlève) : dans Wind Waker, le stick droit tourne la vue dans le sens où il penche, l'inverse de l'original. `game_patches.hpp`
  change le signe de la vitesse horizontale des dix caméras libres (table en `8035B2E8`, 0x84 octets par caméra, vitesse en `+0x68`, `+0x54` pour la verticale). La baguette lit le stick
  ailleurs ; pas encore essayée. Une partie enregistrée avant ce changement se rejoue avec `options --original-camera`.

## Netteté au loin et bords lissés (2026-12-28)
- **Filtrage anisotrope** (`lib/gfx/texture.cpp` d'Aurora) : 16 au lieu de ce que demande le jeu (1 le plus souvent), pour les textures à niveaux de détail et filtre lisse. Sur Luigi Circuit, les panneaux
  du fond deviennent lisibles et le damier du bord de piste va plus loin. Coût non mesurable : 47,6 M d'instructions par image contre 47,5 sur l'île de Wind Waker, 60 images/s tenues dans Strikers.
- **Bords lissés (MSAA 4×)** : essayé, écarté. Wind Waker relit la profondeur de l'image, ce qu'Aurora ne sait pas faire avec ce mode (« Depth tex copies from multisampled EFB targets are not
  supported », le jeu s'arrête) ; Strikers tient 60 images/s. À trois fois la résolution d'origine, les bords sont déjà nets : le gain ne vaut pas d'écrire cette copie.

## Zones copiées en image agrandie (2026-12-28)
Bande orange au bord droit de Twilight Princess : le halo du jeu réduit l'image par copies successives. Agrandie, la zone copiée finit entre deux pixels ; Aurora arrondissait vers l'extérieur et emportait
une colonne que le jeu n'avait pas redessinée, encore pleine du décor. `map_logical_scissor` prend maintenant les pixels dont le centre est dans la zone, comme le dessin. Forêt : 98,4 → 99,5 % identique
à Dolphin (`tests/routes/GZ2P01/forest.txt`). Case « a copy ending between two pixels » de notre disque.

**Textures magenta puis image figée** : ce n'est pas le jeu, la carte graphique a redémarré (un autre programme peut en être la cause). Vérifier avant de chercher :
`log show --last 1h --predicate 'eventMessage CONTAINS "Caused GPU"'`. Le jeu, lui, continue sans image jusqu'à ce qu'on le relance.
