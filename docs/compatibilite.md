# Compatibilité des jeux

Établie avec `python3 tools/try_game.py <ID>` (construit le jeu puis le joue à l'aveugle : Start, puis A toutes les 5 s) et
relue image par image. « Jusqu'où » dit ce qui a été vu, pas ce qui est garanti au-delà.

| Jeu | ID | Jusqu'où (2026-12-25) | Son | Restes connus |
|---|---|---|---|---|
| Fire Emblem: Path of Radiance | `GFEP01` | jouable (prologue, combats, sauvegardes) | validé à l'écoute | — |
| Mario Kart: Double Dash!! | `GM4P01` | jouable (course complète, 2 joueurs) | validé à l'écoute | — |
| Mario Kart Wii (Wii) | `RMCP01` | jouable à la manette GameCube (Grand Prix complet, bataille, 2 et 4 joueurs) | mesuré | traînées sur la carte ; `docs/RMCP01.md` |
| Super Smash Bros. Brawl (Wii) | `RSBE01` | jouable à la manette GameCube : menus et combats ; essayé par l'utilisateur | validé à l'écoute | saccades aux effets neufs ; `docs/RSBE01.md` |
| Mario Power Tennis | `GOME01` | jouable : matchs complets, victoire relue après redémarrage ; essayé par l'utilisateur | validé à l'écoute | coupe non essayée |
| Astérix & Obélix XXL | `GAGP70` | en jeu : premier niveau, personnage à l'écran | mesuré | compresseur audio non fait ; le blocage intermittent au lancement d'une partie est corrigé (2026-12-26, attente par pointeur de fonction : `docs/optimisations.md`) |
| Gauntlet: Dark Legacy | `GUNP5D` | en jeu : la tour, premier dialogue ; menus identiques à Dolphin | non vérifié | — |
| Mario Party 6 | `GP6P01` | jouable (2026-12-28) : partie de 20 tours entre quatre ordinateurs jusqu'aux résultats, sauvegarde relue après redémarrage ; joué par script seulement | comparé à Dolphin (×1,00) | mini-jeux au micro non essayés |
| Super Mario Strikers | `G4QE01` | jouable (2026-12-28) : match complet, réglages relus après redémarrage ; joué par script seulement | comparé à Dolphin | coupes non essayées |
| Super Smash Bros. Melee | `GALP01` | jouable (2026-12-28) : combats à quatre jusqu'aux résultats, records relus après redémarrage ; joué par script seulement | comparé à Dolphin | coins noirs et étiquettes déplacées en 16:9, sur demande seulement |
| Fire Emblem: Radiant Dawn (Wii) | `RFEP01` | jouable à la manette GameCube : prologue fini, combats 3D, sauvegardes relues, début du chapitre 1 ; essayé par l'utilisateur | validé à l'écoute | `docs/RFEP01.md` |
| Super Mario Sunshine | `GMSP01` | en jeu (2026-12-27) : fichier créé, vidéo d'arrivée, Mario court et nage à l'aérodrome de Delfino ; joué par script seulement | comparé à Dolphin (×1,00) | rien au-delà des premières minutes ; sauvegarde relue après redémarrage |
| Zelda: The Wind Waker | `GZLP01` | jouable (2026-12-28) : tunique, longue-vue, oiseau et bateau des pirates, quatre leçons d'épée, sauvegarde relue après redémarrage ; trois parties de l'utilisateur au début, le reste par script | comparé à la console (×1,00) | ni l'épée, ni la forêt, ni la mer ; `docs/GZLP01.md` |
| Zelda: Twilight Princess | `GZ2P01` | jouable (2026-12-28) : premier soir complet (source, village à cheval, dix chèvres rentrées), sauvegarde relue après redémarrage ; forêt identique à Dolphin à 99,5 % ; joué par script seulement | comparé à Dolphin (×1,00) | rien au-delà du premier soir ; `docs/GZ2P01.md` |
| Monster Hunter Tri (Wii) | `RMHP08` | vidéo d'ouverture, écran-titre | non vérifié | — |
| New Super Mario Bros. Wii (Wii) | `SMNE01` | en jeu (2026-12-31) : niveau 1-1, deux joueurs, sauvegarde relue ; joué par script seulement, Wiimote simulée | non vérifié | finir un niveau, inclinaison ; `docs/SMNE01.md` |
| Zelda: Four Swords Adventures | `G4SP01` | création de sauvegarde, histoire d'ouverture | non vérifié | — |
| Harry Potter et la Coupe de Feu | `GH4P69` | jouable (2026-12-28) : premier niveau du campement au Portoloin, sauvegarde relue après redémarrage, première leçon ; joué par script seulement | comparé à Dolphin | rien au-delà ; `docs/GH4P69.md` |
| Pokémon XD: Gale of Darkness | `GXXP01` | jouable (2026-12-29) : premier combat gagné, laboratoire, sauvegarde relue après redémarrage, combat rapide ; essayé par l'utilisateur (8 min) | comparé à Dolphin (×1,00) | rien au-delà du laboratoire ; `docs/GXXP01.md` |

## Quand un jeu est-il « Playable » ? (2026-12-26)
Échelle de la page des jeux (`docs/games.json`, expliquée aux joueurs dans `docs/measures.html` ; `docs/game.html?id=<ID>` montre le détail de n'importe quel jeu, tiré de ce fichier), inspirée de [celle de Dolphin](https://dolphin-emu.org/compat/) :

| Niveau | Ce qu'il faut |
|---|---|
| Perfect | Playable, et : fini ou longuement joué, aucun défaut connu, image comparée à Dolphin |
| Playable | les quatre premières cases ci-dessous |
| In game | on joue, mais il manque au moins une case |
| Menus | bloqué avant de jouer |
| Does not start | rien ne s'affiche |

1. **Objectif** : un match, une course ou un chapitre va jusqu'à sa fin.
2. **Sauvegarde** : faite par le jeu sur une carte neuve, puis relue **après un redémarrage** (Mario Power Tennis l'écrivait bien et la refusait ensuite).
3. **Son** : musique **et** bruitages validés à l'oreille, ou comparés à Dolphin ; un volume mesuré ne suffit pas (Radiant Dawn jouait sans bruitages).
4. **Vitesse** : 60 images/s (50 pour un jeu 50 Hz) dans la scène la plus lourde, d'après la durée des images **à l'écran** (`frame-times.txt.shown`, `docs/moteur.md`).
5. **Joueur** : l'utilisateur y joue une dizaine de minutes sans gêne (`tools/play_session.py`). Souhaité, plus exigé (décision de l'utilisateur, 2026-12-27) : la page du jeu dit alors que seul un
   script y a joué.

| Jeu | Objectif | Sauvegarde | Son | Vitesse | Joueur |
|---|---|---|---|---|---|
| Radiant Dawn | ✓ | ✓ | ✓ | ✓ | ✓ 12 min |
| Mario Kart Wii | ✓ | ✓ | ✓ | saccades aux effets neufs | ✓ 16 min |
| Brawl | ✓ | ✓ | ✓ | saccades aux effets neufs | ✓ 11 min |
| Double Dash | ✓ | ✓ | ✓ | ✓ | une course, durée non notée |
| Path of Radiance | ✓ | ✓ | ✓ | ✓ | à confirmer |
| Mario Power Tennis | ✓ | ✓ | ✓ | ✓ | ✓ 9 min |
| Melee | ✓ | ✓ | comparé à Dolphin | ✓ (99 % des images sous 19 ms à quatre) | script seulement |
| Strikers | ✓ | ✓ | comparé à Dolphin | ✓ (5 000 images, aucune au-dessus de 18,5 ms) | script seulement |
| Mario Party 6 | ✓ | ✓ | comparé à Dolphin | ✓ (à l'écran : 15 images sur 14 983 restent plus de 25 ms) | script seulement |
| Twilight Princess | ✓ | ✓ | comparé à Dolphin | ✓ (30 images/s voulues par le jeu ; village : 11 images sur 880 en retard, Mac en économie d'énergie) | script seulement |
| Harry Potter | ✓ (premier niveau) | ✓ | comparé à Dolphin | ✓ 25 images/s voulues par le jeu (les mêmes sous Dolphin) | script seulement |
| Wind Waker | ✓ (début de l'histoire) | ✓ | comparé à la console | 30 images/s voulues par le jeu ; 28 images sur 1 138 restent 50 ms ou plus à l'écran | utilisateur au début, puis script |
| Pokémon XD | ✓ (premier combat) | ✓ | comparé à Dolphin | ✓ 30 images/s voulues par le jeu (combat : pire image 58 ms sur 1 136) | ✓ 8 min |

« Mesuré » : un niveau sonore normal a été enregistré (`--wav`), sans écoute humaine.

## À quel point c'est générique (2026-12-25)

`python3 tools/genericity.py [--save]` compte les lignes qui nomment un jeu dans le recompilateur et le moteur ; `--save` remplit la
partie « Written for this game » de la page de chaque jeu. **12 jeux sur 16 tournent sans rien d'écrit pour eux**, jamais plus de 0,08 % du code sinon :

| Jeu | Propre au jeu | Sans cela |
|---|---|---|
| Path of Radiance | icônes PlayStation (9 lignes) | icônes GameCube d'origine |
| Mario Kart Wii, Brawl | adresse du second programme (`recomp/src/dol.cpp`) | il passe dans l'interpréteur, plus lent |

- **Profil de vitesse** (PGO, `tools/record_profile.py`) : Path of Radiance, Double Dash, Mario Kart Wii, Brawl, Radiant Dawn, Mario Power Tennis. Facultatif.
- **Modules chargés en cours de partie** (Wind Waker 415, Twilight Princess 757, Mario Party 6 128, Brawl 125) : traduits dès l'installation, comme le reste
  (`docs/optimisations.md`).
- « Rien d'écrit pour lui » ne veut pas dire « marche du premier coup » : voir la liste suivante, ajoutée au fil des jeux.
- La part de code traduit n'est pas retenue comme indicateur : Mario Power Tennis aurait 27 %, à cause de données rangées dans son code.

## Ce que ces jeux ont demandé (corrections générales)

- **Boucles d'attente qui travaillent** (Harry Potter) : `while (variable) travail();`, où seule une interruption change la
  variable. L'analyse les reconnaît (`waits_for_variable`) et y livre les interruptions, sans faire sauter l'horloge.
- **Commandes écrites d'avance** (Harry Potter) : le jeu remplit un tampon de commandes pendant que la puce graphique en lit un autre, puis les échange. Le second n'était jamais lu : une
  image toutes les 733 ms (`docs/moteur.md`). Notre disque en garde une case.
- **Listes prises pour des attentes** (Harry Potter) : une boucle qui parcourt une liste de commandes faisait sauter l'horloge à chaque pas, d'où 7 images/s (`docs/optimisations.md`).
- **Threads de repos** (Radiant Dawn) : `for (;;) travail();`, sans aucune sortie ; les interruptions y sont livrées aussi.
- **Shaders** : chaque objet dont le shader n'était pas prêt était omis, d'où des écrans noirs de plusieurs secondes à la première
  visite d'une scène. L'image attend désormais, plusieurs fils les préparent, et chaque jeu a son propre cache.
- **Adresses de palettes** (Melee) : les bits au-delà de la mémoire sont ignorés, comme sur la console.
- **Son de Twilight Princess** (microcode de la même famille que Double Dash) et zone du disque lue par New Super Mario Bros. Wii.
- **Son de Sunshine et de Wind Waker** : deux versions plus anciennes du même microcode, prises pour AX ; les jeux attendaient sans fin, écran noir
  (`docs/audio.md`).
- **Proportions de l'image** (Melee) : un jeu choisit la largeur et les lignes qu'il remplit, et la télévision n'étire rien. Melee demande 1,22 au lieu
  de 4:3 (1,33), Wind Waker 1,26 ; les autres bougent de 3 % au plus.
- **Textures relues** (Gauntlet) : le jeu réécrit les images de sa vidéo au même endroit et demande seulement à la puce de relire sa mémoire
  (`0x66`) ; elle restait noire pendant la première minute.
- **Palettes** (Gauntlet) : plus de 20 palettes à la fois en mémoire de textures ; chaque texture charge désormais la sienne.
- **Bits parasites dans l'adresse d'une palette** (Wind Waker, Melee) : la GameCube ignore ceux qui dépassent sa mémoire. L'un d'eux désigne la seconde
  mémoire de la Wii : le moteur y lisait une palette vide, donc un dessin invisible (« ITEMS » et bouton B rouge absents). `physical()` de `render.cpp` dépend désormais de la console.
- **528 lignes** (jeux européens en 50 Hz) : l'image était coupée à 480. Et une ligne de 512 pixels (Harry Potter) occupe
  toute la largeur de l'écran, comme sur une télévision.
- **Coordonnées de texture absentes** (Harry Potter) : lues comme zéro au lieu d'arrêter le jeu.
- **Son** : commandes AX de Melee, d'Astérix et du Pro Logic II (`docs/audio.md`).
- **Threads bâtis sur `setjmp`** (Mario Party), **mémoire virtuelle du SDK** (Strikers), disques **RVZ**, cartes mémoire
  neuves déjà formatées.

- **Tracés coplanaires** (Mario Tennis, `GXSetCoPlanar`) : les lignes et les ombres posées sur un sol prennent leur profondeur dans le plan d'un
  triangle de référence, souvent invisible. Calculée par pixel, comme sur la console : elles ne se battent plus avec le sol.

## Chercher les défauts au hasard

`python3 tools/drive.py tests/routes/<ID>/random-fight.txt --seed N` (Melee, Brawl) : quatre combattants de l'ordinateur et un décor tirés par N, le même N redonnant le même
combat. Chaque personnage et chaque décor apporte ses effets et, dans Brawl, son code (`docs/optimisations.md`). Le hasard du jeu ne suffit pas : l'horloge de la console part
toujours de la même heure, il tombe toujours pareil. À ne pas employer pour mesurer la vitesse.

## Comparer le son avec Dolphin

`python3 tools/compare_sound.py <ID>` joue le même trajet des deux côtés, enregistre les deux sons et donne notre niveau face à celui de la console, du centre, des côtés
et par bande de fréquences. Dolphin y exécute le vrai programme son du jeu (`--hle` pour Sunshine, muet sinon). Témoin : Double Dash, entre 0,94 et 1,01.

## Comparer une scène avec Dolphin

`python3 tools/compare_images.py <ID> --card CARTE [--save]` joue `tests/routes/<ID>/images.txt` (sinon `bench.txt`) des deux côtés et note chaque écran :
part des pixels semblables (écart d'au plus 16 sur 255 par couleur, en 640×480, bords noirs retirés de chaque côté, puis les deux cadres calés l'un sur l'autre : une position ou une proportion fausse ne se voit donc pas dans la note). Quatre images par écran et par
côté : les pixels qui changent de l'une à l'autre sont animés et ne sont pas notés ; la part fixe de l'écran est donnée à côté de la note. Il écrit aussi notre image, celle de Dolphin et leur différence dans `build/compare/<ID>/` :
**les regarder avant de croire une note**. `--again` recalcule sans rejouer ; `--save` met à jour la page.

Pièges : les couleurs de Dolphin arrivent brutes à l'écran, les nôtres converties depuis le sRGB : sur l'écran du MacBook (plus riche en couleurs que sRGB), l'outil en tient compte
depuis le 2026-12-26, sinon la note s'effondre (13 % au lieu de 97 %) ; un jeu dont la traduction est plus vieille que le recompilateur peut ne plus démarrer (la construction le refuse maintenant ; `python3 tools/rebuild.py` les refait tous) ; éviter les
scènes tirées au hasard (l'adversaire du mode Classique de Melee) ; les deux chargent à leur rythme, donc capturer des écrans qui attendent le joueur ; une animation lente
(compte à rebours, chronomètre) peut échapper au tri et faire baisser la note sans être un défaut ; une part fixe faible rend la note peu parlante. L'écran « Start » de
Fire Emblem a été retiré : Dolphin était resté sur le menu précédent (9,9 %, sans rapport avec le rendu).
