# Feuille de route : les améliorations pour plus tard

Une section par idée étudiée mais pas commencée : ce qu'on veut, ce qu'on sait déjà, la première étape. Une idée commencée part dans la page de son sujet.

## Jouer en ligne entre amis (Mario Kart Wii d'abord)

Étudié les 2026-12-29 et 30, en lisant le code de WiiLink ; **rien n'a été essayé**.

**Ce que voit le joueur** : l'hôte choisit « Jouer en ligne », Mako lance le serveur en arrière-plan et affiche un code ; l'ami le tape ; ils se retrouvent dans un
salon entre amis du jeu, chacun en plein écran. Sans compte. Quand l'hôte quitte, la partie s'arrête pour tous.

**Voie préférée par l'utilisateur** : le vrai mode en ligne du jeu, avec le serveur libre de WiiLink lancé chez l'hôte
([wfc-server](https://github.com/WiiLink24/wfc-server), [wfc-patcher-wii](https://github.com/WiiLink24/wfc-patcher-wii)).

Ce qui aide, lu dans leur code :
- le correctif du jeu gère notre version (`RMCPD00` dans `gamedefs.csv`) ;
- « Open Host » laisse entrer un ami que l'hôte n'a pas ajouté ; l'invité doit encore avoir le code ami de l'hôte, à inscrire par Mako ;
- `allowDefaultDolphinKeys` accepte l'identité par défaut de Dolphin : pas besoin d'une vraie Wii ;
- licences : correctif de type BSD (ou GPLv2) ; serveur en AGPL, donc un programme séparé, nos modifications publiées.

À construire :
1. **Réseau de la Wii** (`/dev/net/ip/top` et ce que le correctif demande à `/dev/es` : certificat et signature), absent de `runtime/ios.cpp`. Le plus gros morceau.
2. **Correctif du jeu** : du PowerPC téléchargé à la connexion ; à compiler pour notre serveur (devkitPPC), et à interpréter ou recompiler.
3. **Serveur allégé** : remplacer PostgreSQL par une base intégrée (paquet `database`, environ 1 200 lignes de Go).
4. **Tunnel entre les Mako**, comme un réseau local : une connexion à établir au lieu de cinq ports TCP (80, 28910, 29900, 29901, 29920) et deux UDP (27900, 27901).
5. **Identité fixe par joueur** : chaque hôte a sa base, deux joueurs pourraient recevoir le même numéro de profil. À attribuer par Mako.
6. **Mise en relation** : un mini-serveur à nous (code de 4 à 6 caractères), avec un relais quand les box bloquent. Sans lui, le code contient l'adresse de l'hôte et
   sa box doit accepter d'ouvrir un port. Conseillé, **pas encore décidé**.
7. Ensuite : liste d'amis remplie d'elle-même après une partie, avec « en ligne » et « Rejoindre ».

**Première étape** : sur un seul Mac, sans tunnel ni code, le serveur presque tel quel (PostgreSQL et devkitPPC installés pour le développement) et deux Mako qui
finissent une course dans un salon. Elle valide les points 1 et 2.

**Autres voies** :

| Voie | Verdict |
|---|---|
| **Partager les appuis** (chaque Mako joue la même partie) | tous les jeux à plusieurs, GameCube comprise ; `runtime/tape.cpp` rejoue déjà les quatre manettes. Mais écran partagé chez chacun (30 images/s à 3 ou 4 dans Mario Kart Wii), délai sur les manettes, même version et même sauvegarde. À garder pour les jeux sans mode en ligne ; égalité ARM / x86 à vérifier |
| La même, en rejouant les dernières images pour cacher le délai | écarté : jusqu'à 88 Mo à sauvegarder par image, et une image de course prend déjà 7,6 ms de processeur sur 16,7 |
| **Diffuser l'écran de l'hôte** | l'ami n'a pas besoin du disque ; délai le plus élevé |
| **Retro WFC** | exige le mod Retro Rewind et contrôle la version du client |
| **Wiimmfi** | exige les données d'une vraie Wii (sources anciennes) |
