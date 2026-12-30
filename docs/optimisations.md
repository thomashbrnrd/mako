# Optimisations et améliorations (liste vivante)

But : la version jouable la plus économe possible sur le M4 (CPU, chaleur, batterie). On note ici chaque
piste, avec ce qu'elle doit rapporter, ce qu'elle coûte et quand la faire. Mesurer avant et après
(`docs/comparaison.md`, protocole : 90 s depuis le lancement, temps CPU total du processus).

État au 2026-12-09 : **66 s de CPU sur 180 s, contre 99 s pour Dolphin** au mieux de ses réglages, son compris
(séquence : avertissement, vidéo, écran-titre en musique).

## Déjà acquis
- **Pas d'attente active** : les boucles d'attente du jeu sont repérées à la compilation et l'horloge saute au
  prochain événement ; la cadence (`Hardware::pace`) dort avec `sleep_until`. Dolphin, par défaut, tourne en
  boucle entre deux images (`PrecisionFrameTiming`), ce qui lui coûte la moitié de son CPU.
- **Code compilé à l'avance** par clang `-O2`, fonction par fonction : pas de JIT, pas de cache de blocs à
  invalider, pas de compteur de cycles mis à jour à chaque bloc (le backend C de DolRecomp le fait).
- **Rendu natif** : le flux GX va à Aurora (Metal), sans émulation du GPU ni copies EFB émulées pixel à pixel.
- **Threads** : un changement de thread de l'OS est une bascule de pile native (fibre), pas une
  ré-interprétation.

## Profil d'une scène de jeu (2026-12-10)
Carte du prologue, `sample` 10 s à vitesse normale (60 images/s) :
- **Avant** : 29 % d'un cœur ; premier poste, l'interpréteur (`ppc::execute` + `ppc::decode`, ~670
  échantillons). Les interruptions entrent par les vecteurs en mémoire basse (interprétés) et tout le
  gestionnaire suivait dans l'interpréteur, dont l'effet audio du jeu (`f_8026D110`, boucle de 160
  échantillons).
- **Correctif** : l'interpréteur appelle en natif toute fonction recompilée qu'il atteint (`ppc_call`). Après :
  23 % d'un cœur, l'effet audio en natif.
- Restent visibles : l'interpréteur pour `OSLoadContext` (à chaque changement de thread) et les vecteurs ;
  `XXH3` (Aurora hache chaque texture liée) ; `f_800B5028` (code du jeu).

### Après `OSLoadContext` en natif (2026-12-10)
`OSLoadContext` est recompilé avec un `rfi` qui ne fait que poser PC et MSR ; `ppc_load_context` l'appelle en
natif. Traces identiques sur 1,5 million d'accès. Sur la carte du prologue (curseur immobile), le gain ne se
voit pas : ~35 % d'un cœur avant comme après (écart de mesure). Profil `sample` 10 s, échantillons actifs :
code du jeu (`f_800B5028` 91, `f_8026D110` 28), verrous et copies côté Aurora/Dawn (mutex 72, `memmove` 68,
comptage de références Dawn ~60), hachage des textures `XXH3` 58, `gettimeofday` 58 (origine à trouver),
envoi au GPU (IOKit 41), notre émulation du matériel (`Exi::interrupt_pending` 24, `host_spr_written` 22,
`run_events` 18, `Hardware::write` 18), interpréteur résiduel (vecteurs d'exception) 21. Plus de poste
dominant : les gains suivants viendront de plusieurs petites pistes (6, 7, 8 et le matériel émulé).

### Petites pistes mesurées (2026-12-10)
Carte du prologue, deux fenêtres de 20 s à vitesse normale (l'écart entre mesures est d'environ ±1,5 point) :
- `mtspr` ne prévient plus le runtime pour LR, CTR et XER (le code généré les réduit à une écriture) ; la
  ligne d'interruption des périphériques EXI n'est relevée qu'après un transfert. **36 % → 33,5 %.** Gardé.
- Identifiants et versions de textures pour Aurora (empreinte au plus une fois par image au lieu de chaque
  liaison) : **pas de gain** (35 %), chaque texture n'étant liée qu'environ une fois par image ici. Retiré.
- Traitement GX d'Aurora sur un thread séparé (`GX_PROCESSING_THREAD` au lieu de `DRAIN`) : **pas de gain**
  (35 %), la contention de verrous n'est pas réduite. Retiré.
- `f_800B5028`, la fonction du jeu la plus chaude, est son gestionnaire de voix sonores (256 voix, 200 fois
  par seconde) : du vrai travail, pas une attente à endormir.

## Mario Kart, démo de course (2026-12-10)
*(Ancienne mesure, faite sans le savoir en ×4,5 ; voir `docs/benchmarks/` pour les chiffres à conditions égales.)*
Notre port consomme ~40 % d'un cœur sur 120 s de vidéo, titre et démos (dispersion ±5 points entre trois mesures,
`tools/bench_dolphin.py GM4P01 --only ours`). Presque tout sur le thread principal (`ps -M` : ~30 s sur 110 s), le
fil de rendu d'Aurora reste léger. Profil `sample` 10 s en démo de course, pas de poste dominant : notre adaptateur
GX (`AuroraSink::command` 186, `vertex_layout` 58, `Gx::command` 54), le code du jeu (`f_8017CC78` 90,
`f_800A9774` 65…), `ldexp` (138 avec son stub), `Hardware::write` 75 (chaque mot écrit dans le FIFO GX passe par
le chemin lent des accès matériels), `memmove` 73. Une course fait ~13 000 tracés GX par image (2 joueurs) :
Mario Kart est bien plus bavard que Fire Emblem, et le flux est décodé deux fois (chez nous, puis par Aurora).
- Fait : `ldexp` venait de `psq_l`/`psq_st` (échelle GQR calculée à chaque accès, même pour les flottants qui
  ne l'utilisent pas) ; remplacé par une puissance de deux écrite dans l'exposant, et seulement pour les types
  quantifiés. Résultat identique au bit près ; gain non mesurable dans la dispersion.

## Ce que le compilateur doit savoir (2026-12-24)
Profil de la course de Mario Kart (`tools/profile_scene.py`), instructions par image, son et rendu compris :
**105,5 M au départ, 53,8 M après ce qui suit** ; mesures face à Dolphin dans `docs/benchmarks/`. L'essentiel des
gains du code généré vient de pièges de clang, invisibles sans lire l'assembleur :
- **Pas d'alias** : `PPCState* restrict` et `noescape` sur tous les appels ; les chemins lents reçoivent `s->self`.
  Le compilateur sait alors que la RAM émulée et les chemins lents ne touchent pas aux registres. Exception : les
  fonctions qui appellent `OSSaveContext` (`setjmp`), émises sans `restrict`. Conséquence : les registres ne sont à
  jour en mémoire qu'aux appels et aux points sûrs (l'empreinte des registres est donc relevée aux exceptions et à
  l'arrêt, plus à chaque accès matériel).
- **`_FORTIFY_SOURCE=0`** : macOS transforme `memcpy` en `__memcpy_chk`, opaque pour cette analyse.
- **Champs de CR paresseux** (piste 4) : un champ garde la différence des opérandes, pas ses quatre bits
  (`ppc_sem.h`, « condition fields ») : 12 → 5 instructions par comparaison entière, 20 → 8 en flottant.
- **Arrondi de frC** omis quand l'émetteur sait que l'opérande est déjà un simple (variantes `_sc`, quatre
  multiplications sur cinq).
- **Flottants vectoriels** : `psq_l`/`psq_st` et les paired singles en NEON, repli exact pour les cas rares.

- **RAM en miroir** (piste 5, `PPC_MIRRORED_RAM` dans `ppc_state.h`) : une réserve de 4 Gio disposée comme la voit le
  jeu (RAM en 0, 0x80000000 et 0xC0000000, cache verrouillé en 0xE0000000, mémoire vierge ailleurs). Un accès ne teste
  plus qu'un bit (30, à 1 pour le matériel), sans gestionnaire de faute ; ceux de r1, r2 et r13 (pile, petites données)
  n'en testent aucun. 58,4 → 53,8 M. À 0, la version portable (WebAssembly) reste disponible.
- **Vecteur d'exception du SDK en natif** (piste 2, `run_sdk_vector` dans `native.cpp`) : 34 instructions, identiques
  dans les trois jeux à trois mots près. Une vingtaine d'interruptions par image chez Mario Kart, mais ~6 µs chacune
  dans l'interpréteur : le processeur sort de veille, caches froids. Chemins lents : 225 → 93 échantillons.
- `psq_l`/`psq_st` d'un seul flottant en ligne ; `psq_st` vers le tube GX (matrices) en une fois.
- Sans effet mesurable : `-mcpu=native` ; LLVM 23 au lieu du clang 17 d'Apple (2026-12-26, course de Double Dash, LTO et même profil : 34,3 et 34,4 M d'instructions par image contre
  34,1 à 34,5 ; même journal matériel). Mako peut donc embarquer un LLVM libre sans perte. GCC n'est pas une option : le code s'appuie sur des extensions de clang (`preserve_all`, `noescape`).

Côté GX : tube d'écriture en ligne (`PPCPipe`), écritures CP, BP et XF redondantes ignorées (60 % des BP, 90 % des
CP), listes d'affichage ne contenant que des tracés transmises d'un bloc. Aurora : son fil de rendu ne se réveille
plus 1 000 fois par seconde (`patches/aurora.patch`).

### Course de Mario Kart : de 52,7 à ~41,5 M d'instructions par image (2026-12-24)
Mesures de `tools/profile_scene.py` (5 s, ±1 M d'un passage à l'autre) ; face à Dolphin : `docs/benchmarks/GM4P01.md`.
- **Listes d'affichage en un seul tracé indexé** (52,7 → 45,6 M) : la liste est analysée une fois, ses bandes de
  triangles converties en indices, puis envoyée d'un bloc (`GX_AURORA_DRAW_INDEXED`, ajouté à Aurora).
- **Écritures BP redondantes** écartées dès le décodeur, **appels indirects** par table directe (`ppc_call_indirect`) :
  45,6 → ~44 M.
- `psq_l`/`lfd` sans test d'adresse (un registre matériel ne se lit pas par 8
  octets), `stfs`/`psq_st` sans contrôle d'exactitude quand la valeur est déjà un simple : ~44 → ~43 M.
- **Textures** (43 → 41,5 M) : Aurora attachait 8 textures et 8 échantillonneurs à chaque changement ; il n'attache
  plus que les emplacements utilisés. Étiquettes de débogage de Metal coupées en Release.

Essayé sans suite : `-O3` pour le code généré (déjà actif) ; registres volatils morts au retour (sur cinq fichiers,
3,4 % des écritures en moins au mieux, pour une analyse risquée).

### Registres locaux, LTO et profil de jeu (2026-12-24)
Course à vitesse libre, instructions par image (tout le processus) : 42,7 M au départ ; registres locaux 41,4 ;
avec le profil 40,3 ; avec le LTO **39,1 à 39,5 M**.
- **Registres en variables locales** (piste 3, `recomp/src/locals.*`) : dans une boucle, un seul accès mémoire à chemin
  lent suffit pour que clang garde les registres du jeu en mémoire, malgré `restrict`. Chaque fonction travaille donc
  sur une copie locale, chargée avant le premier usage et rendue aux appels et aux retours : lectures de registres
  divisées par deux. Ce que lit et écrit chaque instruction est décrit une seule fois (`recomp/src/effects.*`),
  et vérifié contre la sémantique par `tests/test_effects.cpp`. Exception : les fonctions à `setjmp`.
- **Chemins lents qui préservent tous les registres** (`preserve_all`), flottants compris. Apple clang 17 compile mal
  une telle fonction dès que son cadre dépasse 504 octets (`[sp, #0x200]` devient `[sp, #-0x200]`) : la sauvegarde est
  donc écrite en assembleur (`RARE_CALL_OVER`, `ppc/memory.cpp`), ne pas l'écrire en C.
- **LTO et profil** (piste 9) : `tools/record_profile.py <ID>` joue un trajet versionné avec un exécutable instrumenté et
  règle `PPC_PROFILE`. Trajet différent de la scène du banc, pour ne pas mesurer ce qu'on a appris. À refaire après un
  gros changement du code généré. Les options spéciales de clang d'avant (`-capture-tracking…`,
  `-fno-split-cold-code`) n'apportent plus rien : retirées.

Restent : le code du jeu (la moitié du fil principal), une quinzaine de passes de rendu par image, le hachage des
textures (~6 % du fil principal ; 265 liaisons par image pour 175 textures distinctes entre deux invalidations, soit
1,6 Mo sur 2,5 à hacher de toute façon : au mieux ~2 %, sans suivi des écritures), `Gx::command` et `flush_pipe`.
**Dolphin garde l'avantage** sur la course : en temps CPU à 60 images/s (39 contre 48 %) et en énergie à vitesse libre
(11,6 contre 18,4 mJ/image). À 60 images/s, macOS place 25 à 47 % de notre travail sur les cœurs lents, contre 9 % pour
Dolphin : temps et cycles n'y sont donc pas comparables, et notre énergie y est plus basse (5,3 contre 7,3 mJ).

### Mario Kart Wii : menu de 65 à 37 M d'instructions par image (2026-12-25)
Le menu joue des vidéos dans ses vignettes. Trois causes, trois corrections communes à tous les jeux :
- **Cache verrouillé et entiers quantifiés** : les décodeurs vidéo y écrivent sans cesse, par un chemin qui sauvegardait tous
  les registres. L'adresse est déjà mappée : accès direct (`is_direct`, `ppc/memory.cpp`).
- **Textures nommées** (piste 6) : 20 à 58 Mo hachés par image pour 2 à 12 utiles. Chaque texture a une identité et une version,
  qui avance quand le jeu invalide son cache, à chaque copie et à chaque image : une empreinte au plus entre deux.
- **Profil de jeu** : course 46,6 → 43,8 M.

**Prix du temps** : l'horloge avance de 20 unités par verrou et de 400 par changement de contexte. Avec 100 par verrou, les batailles
de Mario Kart Wii se figeaient ; avec 20 seulement, deux fils de Fire Emblem qui se passent la main tournaient cinq fois plus (16 →
40 M). Après tout changement de ces prix, mesurer `GFEP01 map` et `RMCP01 race` avec `tools/profile_scene.py`, et jouer
`tests/routes/RMCP01/battle.txt`.

### Radiant Dawn : l'horloge des threads de repos et les tables de saut (2026-12-25)
- **Trois sortes de boucles d'attente** (`PPC_WAIT_*`, `ppc/ppc_runtime.h`) : attente active (l'horloge saute au prochain événement) ;
  boucle sans fin d'un thread de repos (elle saute seulement si le tour précédent n'a croisé aucun autre point sûr, donc rien fait) ;
  boucle qui travaille jusqu'à ce qu'une variable change (jamais de saut).
  Depuis le 2026-12-26, la troisième sorte comprend aussi les boucles qui demandent « fini ? » à travers un pointeur de fonction
  (`asks_through_pointer`) : sans point sûr, l'interruption attendue n'arrivait jamais (Astérix se figeait 2 fois sur 10 ; 15 parties sur 15 passent).
- **Une boucle qui lit une liste n'attend pas** (Harry Potter, 2026-12-28) : `case AVANCE: p += 128; continue;` revient à la même tête que le cas inconnu, qui relit la même adresse et ressemble,
  lui, à une attente. L'horloge sautait à chaque commande lue : 7 images/s dans le premier niveau au lieu de 25, processeur au repos. Dès qu'un autre retour vers la tête travaille, le temps n'y
  saute plus. 22 boucles changent sur 18 jeux (Harry Potter, Wind Waker, Sunshine, Melee, Gauntlet, Astérix) ; les autres jeux gardent le même code (`ppcrecomp waitloops`).
- **Erreur commise puis corrigée** : la première version sautait aussi dans la troisième sorte. Plus de 400 ms perdues par seconde
  émulée, combat à 30 images/s au lieu de 60. Les traces ne pouvaient pas le voir (natif et interpréteur partagent la règle) :
  après un changement de l'horloge, **lire les images/s du banc**, pas seulement les instructions par image.
- **Tables de saut** dont la base passe par un registre gardé (`constant`, `recomp/src/analysis.cpp`) : 6 de plus ici, 8 dans Mario
  Kart Wii, 14 dans Brawl ; ces `switch` partaient dans l'interpréteur.
- Résultat : carte de 40,8 à 25,2 M d'instructions par image, combat de 40,1 à 25,3 M (profil de jeu compris).
- **Essayé deux fois et retiré** : revérifier les textures seulement quand le GPU a fini (jeton, fin de tracé, fin d'image) plutôt qu'à chaque
  invalidation. 1,6 % d'instructions en moins, aucun gain en cycles sur trois passages : chacune reste relue une fois par image. Pour gagner, il
  faudrait savoir quelle mémoire a changé.
- **Cœurs rapides ou économes** : le banc affiche désormais la part du temps passée sur les cœurs rapides. Sans elle, les cycles trompent.

### Combat de Brawl : de 39,0 à environ 31 M d'instructions par image, sans limite de vitesse (2026-12-25)
Mesures successives sur la même scène (5 s, passages uniques, image vérifiée) ; chaque étape sert aussi aux autres jeux.
- **Matrices écrites dans le cache verrouillé** (`ppc_psq_store_slow`) : chemin direct pour les flottants. 39,0 → 36,2 M.
- **Listes d'affichage préparées par série** (`runtime/gx.cpp`) : une liste qui change d'état entre ses tracés n'était pas gardée. Chaque série de
  tracés entre deux changements l'est désormais. → environ 32,6 M.
- **Accès mémoire toujours intégrés** (`PPC_SEM`, `ppc/ppc_state.h`) : un seul appel qui reçoit l'adresse des registres locaux oblige clang à les garder
  **tous** en mémoire dans la fonction. C'était le cas de 5 à 6 % des fonctions ; il n'en reste presque aucune. Avec un profil refait : → environ 31,9 M.
- **Copie de matrices sans branchement** dans Aurora (`store_xf_f32s`). → 30,6 à 31,6 M.
- **Sans effet, retiré** : sauter les chargements XF indexés redondants (un tiers d'entre eux) ; 36,4 contre 36,2 M.
- **Profil périmé** : refait sous le même nom, il ne relançait aucune compilation. Le build dépend maintenant de son contenu (`CMakeLists.txt`).

### Code chargé en cours de partie (2026-12-26)
Beaucoup de jeux chargent du code pendant la partie : modules `.rel`, ou blocs compressés à leur façon (Mario Tennis). Il restait interprété. La console exige qu'on
invalide son cache d'instructions (`icbi`) là où du code vient d'être écrit : ce signal suffit, sans rien connaître du jeu.
1. En jouant (`--render`), un bloc inconnu dont le code s'exécute est gardé dans `~/Library/Application Support/ppcrecomp/<ID>/code/` (contenu du jeu : jamais dans le dépôt).
2. `ppcrecomp emit … --loaded <ce dossier>` (fait par `tools/rebuild.py`) traduit ses fonctions pour l'adresse où il était.
3. À chaque `icbi`, une fonction est mise en service si la mémoire contient exactement ses instructions, retirée sinon. Une erreur ne peut donc que ralentir.

**Modules traduits dès l'installation (2026-12-27)** : `ppcrecomp emit` trouve lui-même les `.rel` du disque (compressés en Yaz0 et dans `RELS.arc` compris, `recomp/src/modules.cpp`) et les
traduit une fois, pour n'importe quelle adresse. Avant, Mako installait un jeu sans rien connaître de ses modules : un joueur les interprétait à chaque partie, pour toujours.
- Chaque module est lié à une adresse fictive (`PPC_MODULE_BASE`, après la mémoire de la GameCube). Son code ajoute `moved`, l'écart avec l'adresse réelle, à tout ce qui est une adresse à lui.
- Une valeur que l'éditeur de liens du jeu complète (moitié d'adresse, appel vers un autre module) est lue dans l'instruction en mémoire ; celles qui visent le programme principal sont
  connues d'avance.
- Mise en service quand le jeu invalide la fin d'une section (`runtime/loaded_code.cpp`) : le module est reconnu par la liste que tient le SDK (`0x800030C8`), puis toutes ses instructions sont
  comparées, sauf les champs complétés. Une différence, et il est interprété.
- Instructions par image, avant / après, chez un joueur qui vient d'installer : Wind Waker (île) 61,2 → 48,6 M, Twilight Princess (premières scènes) 79,1 → 70,2, Mario Party 6 (plateau)
  30,7 → 26,7. Plus aucun bloc inconnu sur ces trajets, contre 42 (Twilight Princess), 5 et 11 (Brawl). Autant que ce que nos parties avaient appris (48,5 sur l'île).
- Prix : `game.lib` de 18 à 46 Mo (Wind Waker), 71 (Twilight Princess), 69 (Mario Party 6), 98 (Brawl) ; `emit` prend 2 à 4 s ; compilation de Wind Waker : 109 s, machine chargée.
- Restent retenus en jouant, puis traduits pour une seule adresse (points 1 à 3) : les blocs compressés à la façon d'un jeu (Mario Tennis, Monster Hunter), les `.rel.LZ` de New Super Mario
  Bros. Wii, et tout module chargé dans la seconde mémoire de la Wii.
- Vérifié par une case de notre disque (`tests/demo_disc.py`) : sa couleur vient d'un module, et l'essai échoue si la traduction n'a pas servi.

**Arrêts de 1 à 3 s dans Wind Waker : expliqués (2026-12-28).** Ce n'était pas la vitesse. Les mêmes images de la même partie, rejouée sans aucun effet préparé d'avance, prennent 8 ms au
lieu de 1,2 à 2 s. Le journal de macOS (`log show`) montre pour 8 des 11 arrêts un menu de la barre qui s'ouvre puis un choix, à la milliseconde près : le jeu s'arrête tant qu'un menu est ouvert.
Un autre est le démarrage ; les deux derniers (1,1 s, dans la première partie) n'ont rien laissé dans le journal. À vérifier d'abord la prochaine fois qu'un joueur signale un arrêt net.

Aussi : les tables de `switch` de GCC (distances ajoutées à l'adresse de la table), que nous ne reconnaissions pas.

### Où en sont les autres jeux (2026-12-26, un passage chacun ; Tennis, Brawl et Strikers : trois)
Instructions par image, nous / Dolphin : Tennis 38 / 45, Four Swords 44 → 41 / 44, Melee 32 → 28 / 25, Twilight Princess 93 → 73 / 65, Strikers 40 → 31 / 34 (trois passages).
Énergie : devant partout, Strikers compris (3,1 mJ / 4,7). D'où vient le gain :
- **Mémoire virtuelle du SDK** (`is_direct`, `ppc/memory.cpp`) : Strikers y garde beaucoup de ses données ; chaque octet passait par le chemin des registres matériels,
  qui sauvegarde une quarantaine de registres. Elle est maintenant lue et écrite directement : −25 %. Essayé avant, sans aucun effet : la vue non cachée (`0xC0…`).
- **Pipelines d'Aurora** (`g_readyPipelines`, `patches/aurora.patch`) : à chaque changement d'état, la description du pipeline était hachée deux fois et recopiée sous un
  verrou, même déjà prêt. Une table des clés prêtes : −8 % sur Twilight Princess, −4 % sur Tennis.
- **Profils de jeu** : `tools/record_profile.py` marche pour tout jeu qui a un banc (il joue le banc, puis bouge une minute). Avant, il jouait par erreur la version normale.
- **Code chargé en jeu** : Twilight Princess 94 → 85, Mario Party 6 32 → 28.
Écartés : Mario Party 6 (26 / 38, mais Dolphin y tourne à 50 images/s) et Gauntlet (autre cadence aussi), Astérix (passage de Dolphin perturbé).
Combats et matchs ne sont pas les mêmes des deux côtés (hasard, adversaires) : Brawl passe de 30,7 à 32,7 parce que le combat a changé (personnage invoqué, caméra
reculée) ; seuls des écarts nets y veulent dire quelque chose.

### Twilight Princess et Melee (2026-12-26)
Quatre gaspillages, tous génériques : Twilight Princess 73 → 63,9 (Dolphin 65,2), Melee 27,5 → 23,7 (Dolphin 26,7, de 25,2 à 27,9
selon le passage) ; trois passages chacun. À surveiller : la pire image de Twilight Princess, 50 ms contre 39 chez Dolphin (p99 meilleur chez nous, 35 contre 38).
- **Points sûrs tranquilles** (`quiet_until_`, `runtime/hw.cpp`) : une boucle d'attente qui travaille interroge le matériel des milliers de fois par image (15 % du
  fil principal de Melee). On retient l'heure du prochain événement ; avant elle, et tant que personne ne touche au matériel, la réponse est « rien ».
- **Commandes GX par paquets** (`PPC_PIPE_SIZE`) : elles partaient par 32 octets comme sur la console. Elles partent ensemble, au plus tard quand le jeu regarde
  l'horloge ou le matériel (`Hardware::sync`) : il ne peut pas voir la différence.
- **Description d'un pipeline** (Aurora) : ~2,5 Ko remis à zéro, recopiés et hachés à chaque changement d'état, pour 16 étages TEV quand le jeu en utilise 2 ou 3. Seuls les
  étages utilisés sont touchés ; ce que le shader lit (`ShaderInfo`) est gardé par pipeline ; les uniformes (3,8 Mo par image) sont écrits directement à leur place.
- **Écritures BP redondantes** : reconnues avant d'entrer dans le décodeur complet, dont le prologue coûtait plus que le travail.

Brawl en profite sans rien d'autre : 30,9 M contre 32,2 pour Dolphin (trois passages, plages séparées : 30,8–30,9 et 31,8–32,3), menu 10,9 contre 14,1. Avance
mince, dans des combats qui ne sont pas les mêmes ; à égalité sans limite de vitesse (30,9 / 30,7, et plus d'énergie chez nous : 13,1 mJ contre 10,3). Essayés sur lui,
sans effet : un profil de jeu refait, et les textures à palette (0,2 Mo hachés par image sur 4). Le reste est étalé : sa fonction la plus lourde pèse 1,8 %.

Preuve d'équivalence : journal matériel (1,5 M d'accès, horloge comprise) et son identiques à l'octet près, avant et après, sur Fire Emblem et Mario Kart.
Écarté : ne pas renvoyer des uniformes identiques (5 % seulement le sont). Les matrices et le coût de Dawn par tracé : section suivante.

### Le coût de Dawn par tracé (2026-12-28)
Un tracé de Twilight Princess coûtait ~9 900 instructions au fil de rendu, pilote Metal compris ; il en coûte ~7 400. En M d'instructions par image, avant → après :
Twilight Princess 69,5 → 64,3 et Double Dash 36,6 → 35,2 (trois passages chacun, plages séparées) ; Path of Radiance 15,3 → 14,8 et Wind Waker 60,6 → 59,4 (un passage).
- **Une liaison pour beaucoup de tracés** (`open_uniform`, `UniformWindowSize`) : `SetBindGroup` à chaque tracé, pour déplacer les uniformes, coûtait plus que le tracé. Une fenêtre de 64 Ko
  reste liée ; chaque tracé y donne son indice, dans les valeurs immédiates qu'il envoyait déjà.
- **Matrices utiles seulement** (`uses_all_matrices`) : la courante et celles des textures, au lieu de 30, sauf quand les sommets choisissent. Uniformes d'un menu de Twilight Princess :
  3 779 → 1 024 Ko par image.
- **Cycles, énergie, carte graphique : pas de gain démontré**, les écarts sont dans le bruit. Sans limite de vitesse, un départ sur deux ou trois reste bloqué à 120 images/s, l'ancien moteur
  comme le nouveau : comparer les temps de carte graphique seulement entre départs non bloqués (2,2 ms / 2,3 en Double Dash).
- Les shaders changent : ceux déjà gardés sur le disque sont recompilés une fois.
- Reste, si besoin : les valeurs immédiates (64 octets à chaque tracé), que l'on pourrait lire dans un tampon par `firstInstance`.

### Reconnaître les textures (2026-12-28)
Le contenu de chaque texture est relu à chaque image, au cas où le jeu l'aurait changé : 1 à 5,7 Mo par image selon le jeu, 0,5 instruction par octet avec XXH3.
- **Hachage par l'AES du processeur** (`content_hash`, `patches/aurora.patch`) : 0,22 instruction par octet, 2,2 fois plus rapide (ARM) ; x86 aussi (1,3 fois, sous Rosetta), XXH3 ailleurs.
  Essai à part : 795 000 textures presque semblables, aucune confusion.
- **Listes d'affichage** : quatre calculs de front au lieu d'un, 0,13 → 0,05 M de cycles pour 0,6 Mo (essai à part).
- M d'instructions par image, avant → après : Radiant Dawn 22,1 → 21,5 et Mario Kart Wii 40,5 → 38,8 (trois passages, médianes, le premier de Radiant Dawn écarté : voir dessous), Double Dash 35,7 → 34,8 et
  Path of Radiance 14,8 → 14,6 (deux), Sunshine 34,1 → 33,7, Twilight Princess 64,4 → 64,1, Wind Waker inchangé à 56,9 (un). Mac chargé par un autre travail : temps, cycles et énergie non concluants.
- Au tout premier passage du nouveau moteur, Radiant Dawn et Brawl ont pris 17 et 45 % de plus ; pas revu ensuite. Cause non cherchée, peut-être des shaders préparés en fond.
- **Sans intérêt** : ne relire qu'une fois entre deux signaux de la carte graphique. Presque rien n'est relu deux fois, sauf les textures à palette de Radiant Dawn (3,8 Mo dont 2,0 utiles).

### Mario Power Tennis : de 38,5 à 34,6 M d'instructions par image (2026-12-28)
Match, moteur sans profil comme celui qui est livré, deux passages. Double Dash, Sunshine, Path of Radiance, Mario Kart Wii (un passage) et Twilight Princess (un passage non perturbé) : inchangés, à 0,4 % près.
- **Une liste d'affichage, plusieurs formats** (`Gx::display_list`) : le même objet est dessiné avec deux formats de sommets en alternance, et nous n'en gardions qu'un : 26 % des listes étaient préparées
  à nouveau sans avoir changé. Tous sont gardés. Double Dash et Radiant Dawn n'en ont aucune.
- **Entiers des `psq`** (`ppc/memory.cpp`) : les deux moitiés converties ensemble, sans branchement. Tous les types et toutes les échelles sont comparés à la conversion d'une seule (`tests/test_sem.cpp`).
- **Le profil du moteur** : avec lui (ce Mac seulement, pas la version livrée), ce changement coûte 1 à 2 % à Double Dash et à Sunshine ; sans lui, rien. Un profil réenregistré n'y change rien de net
  (de −1,5 à +1 % selon le jeu et le passage, six jeux) : un profil périmé n'explique donc sans doute pas la perte, dont la cause reste inconnue. Avant de juger un changement, comparer aussi deux moteurs construits avec `-DPPC_PROFILE=`.
- **Profil du moteur seul, en 3 minutes** au lieu d'environ 5 par jeu : un moteur construit avec `-DPPC_PROFILE=RECORD` joue les jeux déjà traduits, trois à la fois (`LLVM_PROFILE_FILE=<jeu>%c.profraw`), puis
  `llvm-profdata merge`. Il pèse 1,3 Mo au lieu de 47 et ne contient rien des jeux. Avec ou sans profil (moteurs mesurés à quelques heures d'écart) : Twilight Princess 65,1 / 67,5 M d'instructions par image, Tennis 33,8 / 34,6 ; Double Dash et Sunshine, 1 % ou moins.

### L'installation d'un jeu, et la mémoire (2026-12-30)
Compilation (`mako-cc`), avant / après, un passage chacun (Double Dash sur Mac et les « après » sur le Ryzen : deux), Mac chargé par ailleurs :

| | Durée | Mémoire au plus haut |
|---|---|---|
| Brawl, M4 | 182 → 126 s | 4,4 → 1,7 Go |
| Double Dash, M4 | 30 → 27 s | 0,74 → 0,59 Go |
| Brawl, Ryzen 5 5600 | 320 → 204 et 229 s | 4,7 → 3,4 Go |
| Double Dash, Ryzen 5 5600 | 48 → 41 s | 0,96 → 1,2 Go |

- **Prototypes** : chaque fichier ne déclare que les fonctions qu'il appelle. Avant, chacun des 900 fichiers de Brawl relisait un en-tête de 4 Mo. C'est l'essentiel du gain.
- **Instructions les plus fréquentes en C simple** (`addi`, `addis`, `or`, `mtspr`, `mfspr`), au lieu d'une fonction à intégrer. Pas les accès mémoire : leur code grossit de 4 à 10 %.
- **rpmalloc sous Windows** : l'allocateur du système fait attendre les threads les uns après les autres. Il garde un peu plus de mémoire, d'où Double Dash.
- **Trois tampons d'envoi au lieu de cinq** dans Aurora (63 Mo chacun) : en jeu sous Windows, Brawl 1 116 → 974 Mo, Double Dash 1 023 → 856 et 947 Mo, toujours 60 images/s. Brawl, trois passages
  chacun en alternance : 60 images/s, 17 à 19 pauses de plus de 40 ms sur tout le trajet, contre 18 à 20 avec cinq.
- Essayés sans suite : moins de passes de LLVM (2 à 4 %), en-têtes lus une seule fois (1,2 % au mieux), comparaisons et sauts en C simple (3 %, trop de code changé).
- **Piste** : construire `mako-cc` avec un profil (PGO), Brawl 132 → 109 s sur M4. Il faut construire LLVM deux fois de plus dans GitHub Actions, à 40 min chacune.

**Avec moins de ressources** (tour bridée, version 0.15.4, un passage) : à 4 Go, deux cœurs ralentis et carte graphique au minimum (210 MHz), Double Dash et Brawl tiennent 60 images/s à la
résolution d'origine ; en 1440p, 58,5 et 59,3. À 4 Go seuls, Brawl a une pause de 0,2 s. Installer à 4 Go sur quatre threads : 1 min 47 et 9 min 13. Pas essayés : un vrai PC de 4 Go, un circuit graphique intégré.

## Mesurer un changement du moteur
Garder une copie de l'ancien moteur (`cp build/engine/runtime/ppcrun_native <ailleurs>`), reconstruire, puis `python3 tools/bench_dolphin.py <ID> --card CARTE --before <copie>` : un passage
de chaque (2 min 30 par passage), et deux de plus seulement si les instructions par image s'écartent de plus de 1 %. Un combat peut se dérouler autrement d'un passage à l'autre
(Brawl : 30,4 ou 31,9 M pour le même moteur) : un écart ne compte que s'il se répète.
Un trajet « from a new card » veut une carte que le moteur crée lui-même (`--memcard` vers un fichier absent) : un fichier rempli de `FF` laisse le jeu sur ses questions de carte mémoire. Regarder la capture.

### Brawl, où passe le temps (2026-12-27)
Combat du banc : 29,3 M d'instructions par image, dont 22 sur le fil principal (60 % code du jeu, 40 % moteur) et 5 sur le fil de rendu. Regardé, sans gain facile :
- **Listes d'affichage** : bien réutilisées (0,2 % refaites) ; vérifier qu'elles n'ont pas changé prend du temps, mais c'est la lecture de la mémoire, pas le calcul (XXH3 : aucun effet, retiré).
- **Petites fonctions intégrées chez l'appelant** : 38 à 43 % des appels de Brawl et de Mario Kart Wii vont à des feuilles de moins de 32 lignes, mais quelques dizaines de milliers
  par image seulement ; 1 à 2 % espérés au mieux (estimation), pour un gros changement de l'émetteur. Non essayé.
- **Fil de rendu** : presque tout est dans le pilote d'Apple.

## Pistes, par gain attendu

| # | Piste | Gain attendu | Coût | Quand |
|---|---|---|---|---|
| 1 | Profil `sample` du thread principal sur une scène de jeu, pour savoir où va le temps | décide de tout le reste | faible | dès qu'on atteint le jeu lui-même |
| 2 (fait) | **Moins d'interpréteur** (fait pour les gestionnaires et `OSLoadContext`) : restent les vecteurs d'exception 0x500 / 0x900 (code connu, recopié en RAM au démarrage), ~2 % des échantillons | faible | moyen | plus tard |
| 2b | **Matériel émulé moins bavard** : `Exi::interrupt_pending` parcourt les périphériques à chaque lecture de la cause d'interruption ; `host_spr_written` à chaque écriture de SPR. `gettimeofday` vient d'Aurora : son fil de rendu attend sa file avec un délai de 1 ms (`IdlePumpInterval`, `render_worker.cpp`) et se réveille 1 000 fois par seconde pour rien (~6 % des échantillons actifs) ; à proposer en amont (attente sans délai). Fait : plus de `printf` par exception en jeu (~5 % des échantillons actifs, 33,5 % → ~32 % d'un cœur, dans le bruit de mesure) | faible à moyen | faible | prochaine petite piste |
| 2c (fait) | **Chemin rapide pour le FIFO GX** : les écritures à `0xCC008000` (des dizaines de milliers par image chez Mario Kart) passent par `ppc_write_slow` → `Hardware::write` → `Gx`. Les reconnaître dans le code généré (adresse constante après `lis r?,0xCC01`) ou en tête du chemin lent, et ajouter directement au tampon | moyen sur les jeux bavards en GX | faible à moyen | prochaine piste Mario Kart |
| 2d (fait) | **Un seul décodage du flux GX** : notre décodeur (`Gx::command`) et l'adaptateur (`vertex_layout` par tracé) lisent chaque commande, puis Aurora la relit. Mémoriser la taille de sommet par format (invalidée sur écriture CP) plutôt que la recalculer à chaque tracé | moyen | faible | avec 2c |
| 3 (fait) | **Registres en variables locales** dans le C généré (CTR, XER, CR, réservation, puis GPR non volatils) au lieu des champs de `PPCState` : clang peut alors les garder en registres. XenonRecomp le propose (`cr_as_local`, `xer_as_local`, `non_volatile_as_local`…), sûr tant que le jeu respecte l'ABI | fort sur le code du jeu | moyen (analyse de vivacité, sorties de fonction) | quand le code du jeu domine le profil |
| 4 (fait pour CR) | **Indicateurs paresseux** : ne calculer CR0 / XER[CA] / XER[SO] que s'ils sont lus ensuite (analyse dans l'émetteur) | moyen | moyen | avec la piste 3 |
| 5 (fait) | **Accès mémoire rapides** : aujourd'hui, chaque accès teste la plage et inverse les octets. Une réservation de mémoire virtuelle (`mmap` de 4 Gio, miroirs) supprime les tests ; contraire à la porte WebAssembly (décision de portabilité), donc à garder optionnel | moyen | moyen | à mesurer d'abord |
| 6 (fait) | **Textures** : sans identifiant, Aurora hache le contenu de chaque texture à chaque liaison. Essayé avec un hachage une fois par image : sans gain sur la carte (voir plus haut). À reprendre seulement si une scène lie la même texture souvent, ou avec un suivi des écritures (sans hachage) | faible ici | moyen | si un profil le montre |
| 7 | **Rendu sur un autre cœur** : Aurora en `GX_PROCESSING_THREAD` au lieu de `DRAIN`. Libère le thread du jeu ; le CPU total ne baisse pas forcément, mais la latence et la régularité s'améliorent | latence | faible | avec la piste 1 |
| 8 | **Double copie du FIFO** : nos commandes décodées sont recopiées dans le tampon d'Aurora. Transmettre directement les rafales de 32 octets, ou décoder une seule fois | faible à moyen | moyen | si le profil le montre |
| 9 (fait) | **PGO / LTO** du code généré (clang `-fprofile-instr-generate` sur une partie jouée, puis `-fprofile-instr-use`) | 10 à 20 % habituels sur le code du jeu | faible, mais il faut un parcours de jeu reproductible | plus tard, après les gros gains |
| 10 | **Mixage audio (AX) en HLE efficace** : décoder ADPCM et mixer en vectoriel (NEON) plutôt qu'échantillon par échantillon | faible à moyen | inclus dans le travail sur l'audio | avec le mixage AX |
| 11 | **Présentation** : se caler sur l'écran (ProMotion 120 Hz, VRR) plutôt que dormir puis attendre la vsync ; éviter de présenter deux fois la même image | faible (batterie) | faible | après le jeu jouable |
| 12 | **Compilation au premier lancement** : aujourd'hui 35 s CPU avec clang. Pour le grand public : compiler en parallèle, mettre en cache, ou un backend intégré (piste Cranelift écartée pour l'instant) | confort | fort | avant la distribution |

## Améliorations hors performance (pour mémoire)
- Glyphes PlayStation à la place des icônes GameCube, selon la manette détectée.
- Résolution interne et widescreen (Aurora sait le faire).
- 60 images/s si la logique du jeu le permet.

## Sources consultées
- XenonRecomp, options de génération de registres locaux : <https://github.com/bitedits/XenonRecomp>,
  <https://cdn.jsdelivr.net/gh/hedge-dev/XenonRecomp@main/README.md>
- ReXGlue (dérivé de XenonRecomp) : <https://www.mintlify.com/rexglue/rexglue-sdk/concepts/recompilation>
- N64Recomp (traduction littérale, registres dans une structure de contexte) : <https://github.com/N64Recomp/N64Recomp>
- Dynarec de mupen64plus (allocation de registres par vivacité) :
  <https://sources.debian.org/src/mupen64plus-core/2.6.0-2/doc/new_dynarec.mediawiki>

## Saccades : la compilation des shaders (2026-12-27)
Le jeu attend quand un effet graphique apparaît pour la première fois. Session de l'utilisateur sur Mario Kart Wii : 42 blocages de 0,05 à 1,6 s, 15 s perdues en
deux minutes ; Brawl, 23 blocages. Mesuré en rejouant cette session à vitesse normale sans aucun shader connu (`PPC_SHADER_CACHE=<dossier vide>`) :
- **Version du langage Metal** : Dawn n'en demande pas, macOS la choisit d'après le SDK du programme. L'installation de Xcode 27.3 (2026-12-26) nous a fait passer de
  4.0 à 4.1 sans prévenir : 69 → 164 ms par shader sur le même échantillon, d'où des saccades bien plus visibles ; 25 ms avec la 2.4 (dans le jeu : 190 → 32 ms). `lib/dawn/MetalBinding.mm` demande la 2.4. Temps perdu : 25,4 → 8,3 s ; un effet isolé : ~340 → ~75 ms.
- **Seuils du test de transparence** : inscrits dans le shader, un fondu en faisait compiler un par valeur (4 images/s). Ils voyagent avec le tracé (`alphaRefs`). La même session : 500 → 413 effets.
- **Piège de mesure** : macOS garde aussi les shaders compilés. Pour une vraie première fois, changer une macro (`preprocessorMacros`) à chaque compilation.
- Vraie première fois, tout compris, sur ces sessions : Mario Kart Wii 5,6 s perdues (pire 0,7 s), Brawl 8,0 s (pire 0,75 s).
- **Effets en double** (2026-12-29) : deux réglages qui ne diffèrent que par ce qu'ils n'utilisent pas donnent le même programme ; ils ne font plus qu'un (`normalize_pipeline_config`, `patches/aurora.patch`).
  Programmes identiques vérifiés sur 12 800 effets de 21 jeux. Pokémon XD : 973 → 443, Radiant Dawn 971 → 368, Mario Party 6 1 568 → 752, Sunshine 490 → 199.
- **Lecture des sommets sans branches** (2026-12-30) : chaque effet contient des dizaines de copies des petites fonctions qui lisent les sommets ; leurs branches, et la boucle sur les 8 lumières que le pilote
  déroulait, prenaient les deux tiers du temps. Même résultat (toutes les lectures comparées, 4 935 effets de dix jeux compilés). Carte NVIDIA, effets inconnus du pilote : Melee 40 → 30 ms par effet, le pire
  120 → 67 ms ; Brawl, attentes de plus de 30 ms : 45 → 20. Les fonctions inutilisées ne sont plus écrites : la moitié du temps de traduction en moins.
- Sans effet sur ces pauses (Vulkan, un ou deux passages) : réserve de code commune à tous les effets (`vulkan_monolithic_pipeline_cache`), rendu dynamique, deux fois plus de fils.
- Une liste d'effets livrée avec Mako : écartée par l'utilisateur (2026-12-29), ce serait distribuer ce qui vient d'un jeu.
- Reste : ne plus arrêter le jeu du tout pour un effet neuf.
