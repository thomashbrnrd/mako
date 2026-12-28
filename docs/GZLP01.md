# The Wind Waker (GameCube, Europe, `GZLP01`)

## État (2026-12-28) : jouable
- **Objectif** : début de l'histoire sur Outset : la tunique chez la grand-mère, la longue-vue auprès d'Arielle, l'oiseau géant, le bateau des pirates et la chute de Tetra dans la forêt ; puis quatre
  leçons d'épée d'Orca (horizontale, verticale, estoc, tourbillon).
- **Sauvegarde** : faite deux fois par le jeu, relue après redémarrage.
- **Image** : comparée à Dolphin en 4:3 : rivage 98,0 %, longue-vue 100 %, nage 97,7 %.
- **Vitesse à l'écran** (sur secteur, écran à 120 Hz, fenêtre devant ; le jeu vise 30 images/s), marche et nage au ponton, 1 138 images : 28 restent 50 ms ou plus (2,5 %), la pire 63 ms. Le jeu, lui, est à
  l'heure (p99 34,7 ms) : beaucoup d'images arrivent un rafraîchissement (8 ms) trop tôt ou trop tard. Cause non cherchée.
- **Pas essayé** : la leçon de parade (le script n'a pas su appuyer au bon moment), donc l'épée, la forêt, les ennemis, la voile, un donjon. La scène de l'oiseau n'a été vue qu'en 4:3.
- Trois parties de l'utilisateur au début du jeu ; la suite par script seulement.

## Adresses
| Quoi | Où |
|---|---|
| Link | `[803D21F4]` ; position x, y, z à `+1F8` |
| Caméra : œil, puis point visé | `[803D2040]+D8`, `+E4` |
| Un personnage ou un objet | numéro (16 bits) à `+8`, position à `+1F8` ; 307 : une porte, 323 : Arielle |

## Trajets
`tools/walk.py GZLP01 TUBE JOURNAL X,Z …` y conduit Link. Carte de test : `outset.raw` (après la scène de l'oiseau, sans épée). On reprend sur le ponton (−194845, 314243).
- Tour de guet : pied de l'échelle (−194975, 313920), pousser vers −z ; Arielle est en haut.
- Maison d'Orca : `-200100,318420 -201000,318400 -201900,317300 -202500,317200 -202650,317600`, porte (−202637, 317825).
- Maison de Link : `-203200,317100 -204000,317000 -204700,316850 -204967,316821`, porte (−205170, 316801) ; la grand-mère est en haut de l'échelle.
- Si Link se noie, il reprend au ponton.

## Pièges
- La longue-vue attend le grossissement maximal : stick C vers le haut, 400 trames. Ce n'est pas un blocage.
- La bande fine en bas de l'image de la longue-vue existe aussi dans Dolphin.
