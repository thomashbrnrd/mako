# New Super Mario Bros. Wii (`SMNE01`, USA, Rev 2)

Le jeu n'accepte que la Wiimote : il est le premier à se jouer avec la nôtre, simulée (`docs/wii.md`).

## État (2026-12-31)

Joué par script, sans fenêtre : titre, choix du fichier, vidéo d'ouverture, carte du monde 1, niveau 1-1 (marcher, courir, sauter, tourner sur
soi-même, pièces, vie perdue, pause), sauvegarde relue ; Free-for-All à deux joueurs. **Pas encore vérifié** : finir un niveau, l'inclinaison (aucune
plateforme qui penche au niveau 1-1), les vibrations, le son, une vraie manette, 3 et 4 joueurs, l'image et la vitesse face à Dolphin.

## Commandes

| Jeu | Wiimote | Manette GameCube | PlayStation |
|---|---|---|---|
| Sauter, valider | 2 | A | ✕ |
| Courir, porter, objets sur la carte, retour | 1 | B ou X | ○ ou □ |
| Tourner, s'envoler | secouer | Z | R1 |
| Pencher | incliner | L, R (progressif) | L2, R2 |
| Bulle à plusieurs, voir la carte | A | Y | △ |
| Pause, menu | + | Start | Options |
| Changer de monde | − | stick droit vers le bas | stick droit vers le bas |

Une manette aux lettres Nintendo (8BitDo) suit ses lettres : A saute, B ou X court (`launcher/players.cpp`).

## Pièges

- Le jeu affiche les boutons de la Wiimote (1, 2, A, +, −). À décider : les remplacer dans l'image, ou montrer une vue des correspondances.
- Les appuis d'un trajet peuvent se décaler d'un écran au démarrage : prévoir des appuis en trop (sans effet sur la case de départ de la carte).
- Trajet : `tests/routes/SMNE01/level.txt`. Sauvegarde de test : `test-cards/world1` (vidéo d'ouverture passée).
