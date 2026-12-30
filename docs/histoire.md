# Histoire du projet

Trame pour une vidéo explicative : les étapes, les chiffres, et ce que les commits ne disent pas (impasses, erreurs, surprises). **À compléter à
chaque étape marquante**, en quelques lignes. Le détail reste dans les commits, `docs/benchmarks/` et les pages de chaque jeu.

## L'idée en trois phrases
Un émulateur traduit le jeu pendant qu'on joue. Mako le traduit une fois pour toutes, en C, puis le compile pour le Mac comme n'importe quel programme.
Le reste de la console (image, son, disque, manettes) est refait autour, pour tous les jeux à la fois.

## Les étapes

| Date (2026) | Étape | Commit |
|---|---|---|
| 9 déc., 17 h 40 | premier commit : lire le programme du disque, y trouver 9 422 fonctions | `24b7257` |
| 9 déc., 18 h 05 | le programme du jeu traduit en C et exécuté en natif | `49eab4b` |
| 9 déc., 20 h 17 | première image : l'écran d'avertissement | `d261bd3` |
| 9 déc., 21 h 06 | musique et bruitages | `5b4edc0` |
| 9 déc., 22 h 42 | boutons ✕ ○ □ △ à l'écran avec la manette PS5 | `86d7500` |
| 10 déc., 10 h 09 | Path of Radiance : la carte du prologue, puis le premier combat gagné | `4bb5f68` |
| 10 déc., 16 h 28 | Mario Kart: Double Dash : une course complète à la DualSense | `fad2601` |
| 24 déc. | nouveau cap : un recompilateur général, plus performant que Dolphin ; bancs versionnés | `19b5e59` |
| 25 déc., 2 h 24 | 139 instructions du processeur vérifiées face à Dolphin | `0636f1e` |
| 25 déc., 5 h 29 | la Wii : une course de Mario Kart Wii | `ef85fdc` |
| 25 déc., 14 h 36 | Super Smash Bros. Brawl : un combat | `11db150` |
| 25 déc., 15 h 50 | le menu Mako, à la manette | `2ab3cee` |
| 25 déc., 17 h 19 | Radiant Dawn : première carte et combats | `9157a01` |
| 25 déc., 21 h 23 | Mako sur Windows, chez un ami, manette Xbox reconnue | `launcher/shell_win.cpp` |
| 25 déc., 22 h 22 | menu HOME : pause, reprise, retour au menu Mako | `0641044` |
| 26 déc., 5 h 41 | les jeux s'ouvrent et se ferment derrière leur image (0.4.0) | `ad11fba` |
| 26 déc., 6 h 30 | Dolphin dans la fenêtre de Mako, sans la sienne ; une seule sauvegarde pour les deux moteurs (branche d'essai) | `04381f4` |
| 26 déc., 14 h 05 | retour au Dolphin officiel, jamais modifié : Mako l'installe en un clic, depuis son site | `mako-next` |
| 26 déc., 16 h 04 | le moteur sur un PC Linux ; Path of Radiance en x86, identique au bit près à la version ARM, sans image | `runtime/fiber.cpp` |
| 26 déc., 18 h 20 | les jeux recompilés tournent dans Mako lui-même, une seule fenêtre ; si l'un plante, un autre Mako prend la suite | `runtime/embed.cpp` |

## Les performances en une courbe
Instructions par image (en millions), même scène des deux côtés ; Dolphin entre parenthèses. Toutes les mesures : `docs/benchmarks/`.

| Jeu, scène | Évolution |
|---|---|
| Path of Radiance, carte | 19,4 → 16,1 → 15,5 (42,9) |
| Double Dash, course | 52,7 → 42,3 → 38,8 → 37,8 (43,2) |
| Mario Kart Wii, menu | 65 → 37,4 (41,1) |
| Brawl, combat | 66,9 → 38,3 → 37,3 → 30,7 → 30,9 dans un combat plus chargé (32,2) |
| Radiant Dawn, carte | 40,8 → 25,2 (29,4) |
| Radiant Dawn, combat | 40,1 → 25,2 (30,8) |
| Twilight Princess, scène | 93 → 72,9 → 63,9 (65,2) |
| Melee, combat | 32 → 27,5 → 23,7 (26,7) |

## Le code que le jeu charge en jouant (26 déc.)
Mario Tennis décompresse du code pendant la partie : il restait interprété, et Mako était 2,6 fois plus lourd que Dolphin. Mako retient désormais ce code en jouant,
et le traduit à la construction suivante : 119 → 38,0 M d'instructions par image, contre 45,3 pour Dolphin. Le mécanisme vaut pour tous les jeux.

## Ce qui s'est mal passé, et ce qu'on en a appris
- **Le premier essai réutilisait des outils existants** (DolRecomp, ModernGekko) : le jeu démarrait, mais coûtait plus de CPU que Dolphin (62 s
  contre 44 s sur 90 s). D'où notre propre recompilateur. `docs/essai-dolrecomp.md`
- **Un banc mesurait Dolphin resté dans un menu** : depuis, on regarde toujours les images des deux côtés avant de croire un chiffre.
- **Le pourcentage de CPU trompe** : macOS change de cœurs et de fréquence. On compte les instructions par image, stables à 1 %.
- **Le faux défaut magenta** du curseur de Fire Emblem : une vidéo de la vraie console a montré que c'est l'effet d'origine.
- **Écrans noirs à la première visite d'une scène** : les objets dont le shader n'était pas prêt étaient sautés.
- **Plus de cycles, deux fois moins d'énergie** : macOS nous plaçait sur les cœurs économes. Un chiffre seul ne dit pas qui gagne.
- **Le gain trop beau** (Radiant Dawn, 25 déc.) : une règle d'horloge divisait le travail, mais mettait les combats à 30 images/s au lieu de 60. Corrigée
  le jour même : l'essentiel du gain était réel, une partie du code était prise à tort pour de l'attente. `docs/optimisations.md`

- **Une manette allumée dans la pièce a faussé un banc** (Brawl, 25 déc.) : elle entrait dans la partie, le jeu restait au choix des personnages, et nous
  semblions passer devant Dolphin. Les scripts ignorent maintenant les manettes, et chaque profil enregistre une image de la scène mesurée.
- **Un dossier de mesures réutilisé** mélangeait d'anciens passages aux nouveaux : un dossier neuf par banc.

- **Des jeux qui ne démarraient plus** : on les recompilait sans les retraduire, avec un moteur dont les règles d'attente avaient changé. Les tests des jeux
  de référence ne le voyaient pas. Chaque traduction porte désormais la version du recompilateur, et une traduction périmée est refusée
  (idée de l'utilisateur).
- **Des notes d'image trop basses** : quelques pixels de décalage entre les deux cadres suffisaient. Une fois calés, la plupart des jeux passent à 99 %, et les vrais
  défauts ressortent : des lignes absentes du court de Mario Tennis.
- **Deux discussions, une machine** : mes essais du lanceur ont faussé une mesure, puis une trace de l'autre a rempli le disque (134 Mo libres). Depuis, chaque essai
  attend que l'autre ait fini.

- **La mauvaise piste du court de tennis** (26 déc.) : les lignes manquantes semblaient venir d'un décalage de profondeur perdu en route. Le multiplier par
  64 ne changeait rien à l'image : la piste était fausse. Masquer le sol, tracé par tracé, a fait réapparaître toutes les lignes et montré la vraie cause, une fonction de
  la console oubliée (les tracés coplanaires).
- **Une trace de débogage a presque rempli le disque** (26 déc.) : une ligne par tracé, 760 Mo en trois minutes. Une trace ne vise plus qu'une image.
- **Le blocage d'Astérix, une partie sur trois** (26 déc.) : la note accusait l'attente du GPU, à tort. Décaler les appuis de quelques images, au hasard mais avec
  une graine fixe, a donné deux parties qui se figent à chaque fois ; le profil de la partie figée a montré la vraie boucle : « lecture finie ? », demandé à
  travers un pointeur de fonction, que le recompilateur ne prenait pas pour une attente.
- **Un profil qui ne s'enregistrait pas** (26 déc.) : pour cinq jeux, l'outil jouait la version normale au lieu de la version instrumentée.

- **Ce que les tests ne voyaient pas** (26 déc.) : 80 % des instructions testées, mais 0 % du recompilateur hors des vrais jeux. Le petit programme écrit pour interroger Dolphin, traduit
  à son tour, a comblé le trou. Le détecteur de comportements indéfinis a trouvé trois défauts dans l'arithmétique, sans effet visible, et un dans un test écrit une heure plus tôt.
- **Un contrôle qui se fiait aux dates** (26 déc.) : demander à ninja quels jeux sont périmés semblait plus simple, mais un `git pull` change les dates et tout paraissait
  à refaire. On compare le contenu des sources.

- **Un triangle pour prouver le portage** (26 déc.) : aucun jeu ne peut aller sur les serveurs de GitHub, qui ont Windows et Linux mais pas de carte graphique. Un disque à nous, 79 instructions
  et un triangle, y est traduit, joué et photographié. Sous Windows, le recompilateur plantait sans un mot : le débogueur du système a montré un entier de 128 bits mal aligné par les en-têtes de Microsoft.
- **Un compilateur dans la boîte** (26 déc.) : pour qu'un joueur traduise son disque sans rien installer, il faut livrer un compilateur, et on craignait 80 Mo de plus. Réduit à notre seul usage, il en fait 20,
  et Double Dash est prêt en une demi-minute. Le jeu et le moteur ne se connaissent plus par leur nom : une seule fonction visible, une table de seize adresses.
- **Seize bruitages, puis le silence** (26 déc.) : l'utilisateur joue à Radiant Dawn et n'entend que la musique. Nos mesures disaient « son non muet » : vrai, et inutile. Sa partie
  enregistrée, rejouée à l'identique, montre les bruitages s'arrêter net au bout de 71 secondes. Le jeu n'a que seize places et attendait, pour en libérer une, que la puce audio
  revienne à une adresse précise en fin de son. Une ligne déplacée : de 28 à 186 bruitages sur la même partie.
- **Une carte « abîmée », et la stéréo au passage** (26 déc.) : Mario Power Tennis refusait au redémarrage la sauvegarde qu'il venait d'écrire, parce que notre carte neuve portait un numéro
  de série nul. Pour vérifier la correction, on change un réglage au hasard, le son : il revient sur « Mono ». La console disait mono à tous les jeux GameCube depuis le début, et
  deux jeux avaient été « validés à l'écoute » ainsi. Un seul bit à changer.
- **La musique qui n'avait jamais joué** (26 déc.) : une heure après avoir écrit « le son se valide à l'oreille », l'utilisateur ouvre Mario Power Tennis et n'entend pas de musique. Nos mesures
  avaient compté les bips et le public. La partition avançait, les notes étaient demandées, mais démarraient au milieu d'une tranche de 5 ms, là où nous ne regardions pas.
- **Le défaut que nos essais fabriquaient** (30 déc.) : juste après le passage à Vulkan, un jeu reste à 2 images par seconde. Trois parades, dont une fige le jeu suivant. Le coupable : nos scripts tuaient
  le jeu Direct3D 12 d'avant au lieu de le fermer, et le pilote gardait l'affichage. Fermé comme le ferait un joueur : plus rien. Refaire le geste du joueur avant de corriger.

## Notre propre disque de test (2026-12-27)
Une seule image, une case par défaut d'image que de vrais jeux nous ont appris : sa couleur quand le moteur est juste, magenta sinon. En remettant les huit défauts un par un, sept
cases ont viré ; la huitième, celle de la vidéo de Gauntlet, restait juste avec le défaut : elle ne testait rien, car le jeu change son image entre deux trames et pas au milieu d'une.
Un test ne vaut que si on l'a vu échouer. (Image à filmer : les neuf captures côte à côte.)

- **Deux jeux, un écran noir, une même cause** (27 déc.) : l'utilisateur ajoute Super Mario Sunshine et The Wind Waker. Traduits en trois minutes, ils n'affichent rien : ils
  parlent à la puce son dans deux dialectes plus anciens que celui de Mario Kart et attendent une réponse. Lus dans le code des jeux, les deux dialectes tiennent en vingt lignes,
  et Mario nage à Delfino. Le volume, lui, était faux : deux corrections plausibles laissaient le même jingle deux fois trop fort. C'est qu'il fallait les deux à la fois.
- **Le bouton B invisible** (27 déc.) : dans The Wind Waker, le mot « ITEMS » et le bouton rouge manquaient, seulement après avoir rechargé une partie. Le code traduit était hors de
  cause : l'interpréteur montrait la même image. Le jeu laisse un bit parasite dans l'adresse de la palette ; la GameCube l'ignore, nous allions lire la mémoire de la Wii, vide.
- **Du 4:3 au 16:9** (27 déc.) : « ça fait assez daté », dit l'utilisateur devant Wind Waker. Premier essai : tout est étiré, Aurora ignorait nos deux registres sur sept. Deuxième : un
  vrai 16:9, mais les cœurs flottent au milieu. Troisième : chaque élément rejoint son bord. Et la caméra, inversée depuis 2003, tourne enfin dans le sens du stick.
  Quatrième, après sa partie : le cochon et les arbustes surgissent sur les côtés, le jeu ne dessinait pas ce qu'il croyait hors de l'écran ; une seule constante à changer.
  Il rejoue, tout tient : Wind Waker ouvre la liste des jeux vérifiés, ceux qui démarrent en 16:9 d'office.
- **Voir ce qui manque** (27 déc.) : pour vérifier les autres jeux, un moteur d'essai dézoome à l'excès. Les Toads de Sunshine disparaissent du tapis, Peach se dédouble dans la chaleur, le menu de
  Double Dash se coupe en deux. Double Dash entre dans la liste, à quatre joueurs sur dix circuits ; Melee et Path of Radiance attendront.
- **Les morceaux que personne n'avait traduits** (27 déc.) : Wind Waker range ses personnages et ses arbustes dans 415 petits programmes, placés en mémoire au fil du jeu. Les nôtres étaient
  traduits parce que nous avions joué ; chez un nouveau joueur, ils restaient interprétés pour toujours, et rien ne le montrait. Ils sont maintenant traduits dès l'installation, sans savoir
  où le jeu les mettra. Leçon : mesurer aussi avec l'installation toute neuve d'un joueur, pas seulement avec la nôtre.
- **L'arrêt qui n'en était pas un** (28 déc.) : Wind Waker se figeait 1 à 3 s chez l'utilisateur. Suspects : morceaux interprétés, effets graphiques neufs. Sa partie rejouée à l'identique ne
  montre rien. Le journal de macOS, si : à chaque fois, un menu de la barre était ouvert. Le jeu attendait qu'il choisisse.
- **Melee et Strikers « Playable »** (28 déc.) : combat jusqu'aux résultats, K.-O. relus sur la carte après redémarrage, 60 images/s. Le terrain noir de Strikers a disparu entre-temps,
  sans doute grâce à une correction faite pour un autre jeu.
- **Quatre ordinateurs jouent à Mario Party 6** (28 déc.) : une partie de vingt tours sans personne, pour voir. Au bout de quelques mini-jeux, tout s'arrête : un personnage du jeu, une fois son rôle fini, doit le
  reprendre depuis le début, et nous ne le laissions recommencer qu'une fois. Puis l'image vire au magenta : là, ce n'était pas nous. Un autre programme faisait redémarrer la carte graphique du Mac.
- **La saccade qui n'existait pas** (28 déc.) : à Mario Party 6, notre chronomètre voit une image sur cinq en retard. Filtrage, moteur, horloge : trois coupables, trois innocents. On demande enfin à l'écran
  l'heure à laquelle il montre chaque image : toutes les 16,7 ms, presque sans faute. C'est le chronomètre qui regardait au mauvais endroit. Le jeu passe « Playable ».
- **Dix chèvres** (28 déc.) : pour finir la première soirée de Twilight Princess sans personne à la manette, il faut un berger. Un script lit en mémoire où sont Link, la caméra et les chèvres,
  et galope derrière elles. Quelques minutes perdues à garder dix objets du décor, qui ne bougeaient pas ; les vraies chèvres, elles, sont toutes rentrées.
- **La bande orange de Twilight Princess** (28 déc.) : un liseré au bord droit, que l'on prendrait pour un effet de lumière. La comparaison avec Dolphin le désigne aussitôt : une colonne de trop dans une copie.
- **La moitié d'une jauge** (28 déc.) : Wind Waker semblait prêt, il ne restait qu'à mesurer sa vitesse. Sur la capture finale, Link nage, et sa jauge de souffle est coupée en deux. En 4:3 elle est entière :
  en écran large, nous déplacions l'élément, pas la fenêtre qui le découpe. La case ajoutée à notre disque a d'abord réussi sans la correction : son violet existait déjà dans un dégradé voisin. Leçon :
  toujours voir un test échouer.
- **Mille fois la même poignée de main** (28 déc.) : à chaque objet dessiné, nous refaisions les présentations avec la carte graphique, et lui donnions trente matrices pour une seule utile. Une seule
  présentation sert maintenant pour des dizaines d'objets : 5 millions d'instructions de moins par image dans Twilight Princess. La batterie, elle, ne voit pas encore la différence.
- **Une lettre jamais ouverte** (28 déc.) : Harry Potter restait au menu, une image toutes les 0,7 seconde. Le jeu écrit ses dessins dans un cahier pendant que la carte graphique lit l'autre, puis
  il échange les deux. Nous ne lisions que le cahier en cours d'écriture : le jeu attendait, perdait patience, et passait à l'image suivante. Trente lignes plus tard, Harry, Ron et Hermione
  traversent la forêt en feu, trouvent le Portoloin et rentrent à Poudlard. Un script tenait la baguette.
- **Un jeu lent sur un Mac qui ne fait rien** (28 déc.) : le niveau fini, on allait écrire « Playable ». La mesure de vitesse dit 7 images par seconde, processeur à 6 %. Le jeu relit une liste,
  commande après commande ; nous croyions qu'il patientait, et avancions poliment l'horloge à chaque fois. Tout le premier niveau avait été joué au ralenti sans que personne ne le remarque.
  Leçon : une belle capture ne dit rien de la vitesse.
- **Pokémon XD, l'écran noir** (29 déc.) : un ami voudrait y jouer, rien ne s'affiche. Le jeu jongle avec plusieurs piles sans le dire au système ; nous le suivions sur la mauvaise. Le premier
  combat démarre enfin, et se fige à la première attaque : le jeu attendait la carte graphique, qui l'attendait. Reste un trait fin sous les attaques, vu par l'utilisateur en 4K : deux morceaux
  de cadre se rejoignaient exactement au milieu d'un pixel. En 16:9, ses barres de vie flottaient : le jeu dessine ses menus en 3D, à travers une caméra en miroir.
- **« C'est peut-être juste normal »** (29 déc.) : l'utilisateur joue huit minutes et sent de petits ralentissements, puis des écrans noirs un peu longs. Dolphin a des arrêts lui aussi, nous avions donc
  conclu trop vite que c'était le jeu. Sa partie rejouée douze fois plus vite dit le contraire : le Mac ne calcule pas, il attend. Nous prenions le parcours d'une liste pour une attente, et avancions
  l'horloge à chaque passage. Une fonction de quinze lignes, et 4,8 s de blocages disparaissent. Leçon : le même symptôme ailleurs n'est pas une preuve.
- **La carte mémoire et l'antivirus** (29 déc.) : sur Windows, sauvegarder dans Pokémon XD figeait le jeu 4,6 s ; sur le Mac, rien. Nous rouvrions le fichier de la carte tous les 128 octets, et
  l'antivirus de Windows le relisait à chaque fermeture. Le fichier reste maintenant ouvert.
- **Quatre images par seconde, la nuit** (29 déc.) : des mesures catastrophiques sur le PC, avec un jeu qui semblait bon sur les captures. Ni le moteur ni la fenêtre : personne ne touchait la souris,
  l'écran s'était mis en veille au bout de cinq minutes, et Windows ne montre alors plus que quatre images par seconde. Leçon : mesurer aussi ce qui entoure la mesure.

## Des sujets faciles à montrer
- Le même combat ou la même course côte à côte avec Dolphin, compteurs affichés.
- Une instruction du jeu, sa ligne de C, puis le code du Mac.
- L'attente : un jeu passe beaucoup de temps à attendre, Mako saute ce temps.
- Un trajet enregistré qui se rejoue seul, au même instant, au même hasard (`tools/play_session.py`).
- Sur 16 jeux essayés, 12 tournent sans rien d'écrit pour eux (`docs/compatibilite.md`).

## Les images
Les captures montrent les jeux : jamais dans le dépôt. Elles sont dans `~/Library/Application Support/ppcrecomp/historique/<date>-<étape>/` ; y copier
celles de chaque étape marquante. Pour refilmer une étape passée : `git worktree add <dossier> <commit>`, puis reconstruire (instructions du
`CLAUDE.md` de ce commit ; Aurora a aussi changé, voir `patches/`).
