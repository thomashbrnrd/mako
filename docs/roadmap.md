# Feuille de route

Les améliorations décidées ou envisagées, mais pas commencées. Une idée terminée quitte cette page : son état va dans la page de son sujet.

## Sauvegardes en ligne

Demande de l'utilisateur (2026-12-29), remise à plus tard le 2026-12-30. **But** : finir un jeu et retrouver sa partie, même sur un autre ordinateur, sans rien avoir à régler.

**Piste retenue : Google Drive, dans le dossier caché réservé à l'app** (`drive.appdata`).
- Le joueur scanne un QR code et accepte sur son téléphone, une seule fois ([connexion par téléphone](https://developers.google.com/identity/protocols/oauth2/limited-input-device)).
- Il ne peut ni voir, ni déplacer, ni partager ce dossier, seulement [le supprimer](https://developers.google.com/workspace/drive/api/guides/appdata).
- Mako ne voit pas ses autres fichiers, et nous n'avons pas de serveur.

**Fonctionnement**
- La sauvegarde de l'ordinateur reste la vraie ; celle en ligne est une copie. Un dossier en ligne vide ne l'efface jamais.
- Récupérer avant la partie, envoyer après, y compris après un plantage. Sans réseau, on joue, et l'envoi attend.
- Deux ordinateurs ont avancé chacun de leur côté : demander laquelle garder, et mettre l'autre de côté. `launcher/saves.cpp` le fait déjà avec Dolphin ; à généraliser.
- Garder les dernières versions en ligne, pour revenir en arrière.
- Le dossier étant invisible, afficher l'état dans Mako (« Saved online 5 min ago »).

**Avec Koï** ([dépôt](https://github.com/thomashbrnrd/koi)), qui aura le même besoin : un module `cloud.cpp` identique dans les deux dépôts, qui ne connaît qu'un dossier et un nom de jeu. Mako d'abord.
Prévoir dès le départ un identifiant de profil dans le rangement en ligne : Koï annonce un choix du joueur, chacun avec ses sauvegardes.

**Tailles compressées** (2026-12-29) : 1 à 17 Ko pour trois cartes GameCube, 160 Ko pour Brawl (16 Mo sur le disque), 6 Mo pour la seule sauvegarde Switch mesurée.

**À faire par l'utilisateur** : déclarer une application par app chez Google, et la publier ; en mode test, la connexion [expire après 7 jours](https://developers.google.com/identity/protocols/oauth2).

**Écarté**
- Dossier iCloud Drive : le joueur peut le déplacer ou le supprimer, et Koï tourne aussi sur Linux. L'espace iCloud réservé à une app demande une signature Apple.
- Serveur à nous : coût, abus et données des joueurs à gérer.
