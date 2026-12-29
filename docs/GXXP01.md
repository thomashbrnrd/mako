# Pokémon XD: Gale of Darkness (GameCube, Europe, `GXXP01`)

## Ce qu'il a fallu corriger (2026-12-29), dans le moteur, rien de propre au jeu
| Symptôme | Cause | Correction |
|---|---|---|
| Rien ne s'affiche | le jeu a ses propres piles et passe de l'une à l'autre sans l'OS ; notre fibre restait sur l'ancienne | `find_stack_switches` (`recomp/src/analysis.cpp`), `switch_stack` (`runtime/native.cpp`) |
| Figé à la première attaque (Earthquake) | il attend un jeton de la puce graphique dans une interruption, arrêté sur un point d'arrêt du FIFO | `runtime/gx.cpp` : un signal par arrêt, oublié si le point d'arrêt est retiré |
| Arrêts de 0,15 s aux changements de caméra, 1,5 à 7 s d'écran noir aux changements de salle (vus par l'utilisateur) | le parcours d'une liste (`80260B24`) pris pour une boucle d'attente : chaque appel sautait au prochain événement | `comes_back` (`recomp/src/analysis.cpp`) |
| Trait fin sous les attaques en 4K | à une échelle comme ×4,5, le bord commun de deux morceaux tombe au centre d'un pixel | décalage de 1/64 de pixel (`off_centers`, `patches/aurora.patch`) ; case « edges on the centers of pixels » de notre disque |

## À savoir
- **16:9** d'office. Le jeu n'en a pas (le wiki de Dolphin ne propose que des codes), c'est notre élargissement : `docs/rendu-natif.md`.
- **Personnages au bord** : `801A3ABC` projette la boîte de chaque modèle et saute ceux hors de 0 à 640. Trois lectures de constantes changées (`kPatches`, `recomp/src/dol.cpp`) :
  le jeu compare à −130 et 754, deux constantes qu'il a déjà ; le 16:9 montre de −107 à 747.
- Sept petits morceaux de code (6 Ko) sont chargés en cours de partie ; ils sont enregistrés à la première partie, puis traduits.
- Une touche envoyée trop tôt au menu du titre est perdue : avancer pas à pas dans un trajet.

## Vitesse (2026-12-29, un passage, premier combat, jeu à 30 images/s)
| | Instructions par image | Image p50 | p99 | Pire |
|---|---|---|---|---|
| Mako, avant l'attaque | 32,4 M | 33,3 ms | 34,4 ms | 158 ms |
| Dolphin | 102,8 M | 33,4 ms | 35,5 ms | 150 ms |
| Mako, première attaque | 32,1 M | 33,3 ms | 105 ms | 177 ms |
| Dolphin | 102,6 M | 33,4 ms | 170 ms | 478 ms |

Ce tableau date d'avant la correction des boucles d'attente. Avant et après elle, un passage chacun :

| | Avant | Après |
|---|---|---|
| Combat rapide, 1 100 images : pire image à l'écran | 425 ms | 58 ms |
| Même combat, images de plus de 60 ms | 13 | 0 |
| Charger une partie au laboratoire puis sortir : temps bloqué (images de plus de 60 ms) | 4,8 s | 0 |

Sur Windows (Ryzen 5 5600, RTX 4060) : 30,0 images/s, p50 33,3 ms, p99 34,8 ms en combat ; 34,9 ms et une image de 76 ms pendant Earthquake. La sauvegarde y figeait le jeu 4,6 s,
le fichier de la carte étant rouvert tous les 128 octets : il reste ouvert (`runtime/exi.cpp`).

Son comparé à Dolphin (×1,00). Les deux jeux se décalent à chaque chargement, de 7 s en trois minutes : caler les enregistrements avant de lire `tools/compare_sound.py`.

## Cartes de test et trajet
`test-cards/file.raw` : fichier créé, histoire pas commencée. `lab.raw` : histoire sauvegardée au laboratoire (0:07, Évoli niv. 10).
`tests/routes/GXXP01/bench.txt`, depuis `file.raw` : nouvelle partie, nom, premier combat jusqu'à la première attaque.
