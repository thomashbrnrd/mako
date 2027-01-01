# Passage à la Wii

Demandé le 2026-12-25 : une fois la GameCube bien maîtrisée, passer à la Wii, **en commençant par Mario Kart Wii**, avec
Dolphin comme référence.

## Disques de test (`~/roms/wii`)

| ID | Jeu | Format |
|---|---|---|
| `RMCP01` | Mario Kart Wii (Europe) | WBFS (secteurs de 2 Mio, une seule partition, celle du jeu, à `0xF800000`) |
| `RFEP01` | Fire Emblem: Radiant Dawn (Europe) | ISO brut (partition de mise à jour, puis celle du jeu) |
| — | Monster Hunter Tri (Europe) | ISO brut |
| `RSBE01` | Super Smash Bros. Brawl (USA, Rev 2) | NKit, lu directement |
| — | New Super Mario Bros. Wii (USA) | NKit |

## Ce qui sert déjà

- Le processeur (Broadway) exécute le même code que le Gekko : décodeur, sémantique, émetteur, registres locaux.
- Le processeur graphique est le même ; le rendu, l'horloge, les interruptions, les fibres et les outils de comparaison
  avec Dolphin se réutilisent.

## État (2026-12-25)

**Mario Kart Wii joue une course** : `docs/RMCP01.md`. **Brawl joue un combat** à la manette GameCube : `docs/RSBE01.md`.

| Besoin | Réponse |
|---|---|
| Disque | RVZ (`ppc::Disc`), que Dolphin produit déjà déchiffré, et NKit, déjà déchiffré lui aussi. WBFS et ISO chiffrés : pas lus, la clé de la console n'est pas à nous |
| Modules `.rel` | liés et recompilés quand le jeu les charge à une adresse fixe (`--module CHEMIN@BASE,BSS`) ; sinon interpréteur |
| Mémoire | MEM2 (64 Mio, physique `0x10000000`), dont la part laissée au jeu dépend de l'IOS (`boot_globals_wii`) ; registres `0xCD000000`, horloge de 60,75 MHz |
| IOS | remplacé au niveau des requêtes : `runtime/ios.cpp`, stockage dans un dossier (`runtime/nand.cpp`, `--nand DIR`) |
| Manettes | manette GameCube ; sinon Wiimote simulée, voir plus bas |
| Son | microcode AX de la Wii (`docs/audio.md`) ; haut-parleurs des Wiimotes et compresseur ignorés |

Reste : le pointeur, le Nunchuk et la manette classique de la Wiimote, la lecture des disques chiffrés sans passer par Dolphin
(d'où viendrait la clé est à décider), les modules chargés à une adresse variable, le code téléchargé.

## Wiimote simulée (2026-12-31)

Le jeu croit parler à de vraies télécommandes ; rien n'est modifié dans le jeu, et tous les jeux Wii en profitent.

- `runtime/bluetooth.cpp` : l'adaptateur de la console et la liaison (HCI, L2CAP). `runtime/wii_remote.cpp` : la télécommande (rapports, calibration,
  accéléromètre), tenue à l'horizontale, sans extension. Commandes : `docs/SMNE01.md`.
- **Qui en reçoit une** : chaque joueur dont la manette est là, si le jeu écoute les télécommandes et n'interroge aucun port GameCube pendant une seconde.
  Vérifié : Mario Kart Wii, Brawl et Radiant Dawn gardent la manette GameCube.
- Les quatre télécommandes sont inscrites d'avance dans les réglages de la console (`BT.DINF` de `SYSCONF`) ; des réglages plus anciens, sans elles, sont réécrits. Une liste vide (trouvée dans le stockage de l'utilisateur le 2027-01-01, origine inconnue) est remplie à chaque lancement : sinon le jeu refuse la télécommande (réponse L2CAP 3) et se fige au premier bouton. Essayer aussi depuis un vrai stockage, pas seulement un vierge.
- `PPC_TRACE_BLUETOOTH=1` trace le dialogue. Test : `tests/test_remote.cpp`.
- Le haut-parleur est accepté et ignoré ; la caméra ne voit aucune lumière.

## Jeu en ligne

Pour plus tard : `docs/roadmap.md`.
