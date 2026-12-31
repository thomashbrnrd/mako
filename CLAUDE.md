# Mako : recompilateur statique GameCube et Wii → natif (macOS, Windows ; Linux ensuite)

Échanges en français, code / identifiants / commentaires en anglais.

**Ce fichier est relu à chaque action : le garder court** (moins de 10 000 caractères). Règles, commandes et liens seulement ; un constat, une mesure ou un état va dans
la page de son sujet.

## Objectif
- Un recompilateur **général** : un disque GameCube ou Wii devient un jeu natif, **plus performant que Dolphin**. Tant que Dolphin est devant, l'optimisation continue.
- **Mako** : gratuit, pour jouer avec des amis sur la télé, en quelques clics, à la manette, sans mot technique. Aucun outil de développement chez le joueur.
- Mako ne lance jamais Dolphin (2026-12-27) : il n'est que la référence des comparaisons et des tests.
- Buts, dans l'ordre : icônes et contrôles de la manette connectée, résolution / écran large, modding, 60 images/s si la logique du jeu le permet.

## Règles non négociables
- **Aucun contenu du jeu dans le dépôt** : pas d'ISO, de DOL, de textures, d'audio, de vidéos. Le
  `.gitignore` les exclut. L'utilisateur fournit son propre dump.
- Le dump local de l'utilisateur est à : `~/roms/gamecube/Fire Emblem - Path of Radiance (Europe) (En,Fr,De,Es,It).rvz`
  (converti le 2026-12-27, comme les autres disques bruts ; identique à l'ISO une fois décompressé). Ne jamais le copier dans le dépôt.
- **Dolphin est GPLv2** : l'utiliser comme référence externe (comparaison, traces). Ne pas recopier son
  code dans ce dépôt sans décision explicite sur la licence.
- Pas de marques ni de logos Nintendo dans le nom ou l'interface du projet lui-même. Exception (décidée le
  2026-12-10) : le titre et la bannière lus sur le disque de l'utilisateur s'affichent pendant la partie, comme les
  bannières de Dolphin, et nomment l'app construite chez lui à partir de son disque (nom et icône de jeu dans
  `/Applications/GameCube`) ; rien n'est distribué.
- **Aucun code recompilé ni asset distribué** : la traduction se fait chez le joueur, à partir de son disque.
- **Versions** : construites et publiées par GitHub Actions, jamais depuis un Mac (`.github/workflows/mako.yml`) : **un push sur `main` qui contient un `feat`, un `fix` ou un `perf` publie une version** (demande de l'utilisateur, 2026-12-27). Ne pousser que ce qui est
  vérifié ; un essai se pousse sur une autre branche.
- **Commits** : conventionnels, avec leur [gitmoji](https://gitmoji.dev), en anglais : `feat(mako): ✨ …`, `fix(mako): 🐛 …`, `docs: 📝 …` (demande de l'utilisateur, 2026-12-27). Vérifié par
  `tools/hooks/commit-msg` ; après un nouveau clone : `git config core.hooksPath tools/hooks`.
- Dépôt distant **public** : <https://github.com/thomashbrnrd/mako>. Commits et push réguliers, à chaque étape validée.
- `launcher/` a sa propre discussion (`docs/lanceur.md`) : ne pas y toucher ailleurs.

## Façon de travailler
- **Remettre régulièrement nos méthodes en question** (demande de l'utilisateur, 2026-12-27) : à la fin de chaque sujet, regarder où sont passés le temps, l'énergie et les
  tokens, et proposer de soi-même au plus trois améliorations chiffrées de notre façon de travailler. Toujours chercher plus efficace ; dire aussi quand rien ne vaut le coup.
- **Une conversation par sujet** : chaque action relit toute la conversation (250 000 à 340 000 tokens en moyenne dans les deux grandes, mesuré le 2026-12-27). Sujet fini : écrire
  l'état dans `docs/`, puis proposer à l'utilisateur d'en ouvrir une neuve.
- **Sorties courtes** : n'afficher que ce qui sert (`tail`, `grep`, une image réduite au lieu de trois) ; un journal long va dans un fichier.
- **Vérifier un changement du moteur** : `python3 tools/check.py [ID …]` (construction, tests, notre disque, un vrai jeu ; n'affiche que ce qui échoue). Un seul petit jeu, Mario
  Power Tennis, par défaut : **ne jamais recompiler tous les jeux** sans que le compilateur ait changé.
- **Un défaut d'image trouvé dans un jeu ajoute sa case** à notre disque (`tests/demo_disc.py`) ; vérifier qu'elle devient fausse quand on remet le défaut.
- **Mesurer la vitesse** : un passage avant, un après, puis d'autres seulement si l'écart dépasse 1 % d'instructions par image, notre indicateur principal.
- Avant un travail long sans l'utilisateur : `caffeinate -i` (dix heures perdues la nuit du 2026-12-27, Mac endormi).
- Avant un commit : `tools/format.sh`. Styles par défaut, sans réglage (`ruff`, `clang-format` Google). Ne rien ajouter qui s'oppose à Windows et Linux.
- L'utilisateur essaie chaque jeu une dizaine de minutes (`tools/play_session.py`), puis on itère.
- Tenir `docs/` à jour à chaque étape. `docs/architecture.md` change dans le même commit que ce qu'il montre ; `docs/histoire.md` garde chaque étape marquante, impasse ou erreur
  instructive, pour une future vidéo.

## Commandes
- Construire : `python3 tools/rebuild.py [ID …]`, le moteur (`build/engine`), puis ces jeux s'il le faut ; sans ID, **tous** ceux qui ne vont plus ; `--check` les liste ; `--linked ID` lie jeu
  et moteur (profil, app). Aurora et LLVM sont dans `~/dev/_ext` ; Aurora est modifié par `patches/aurora.patch`.
- Jouer, sans l'interface de Mako : `build/engine/runtime/ppcrun_native "<disque>" --disc "<disque>" --code <traduction>/game.lib --render [--mute] [--memcard copie.raw]`. Disques et
  traductions : `tools/games.py`.
- Jouer un trajet et capturer : `python3 tools/drive.py tests/routes/<ID>/<trajet>.txt [--out DIR]`. En écrire un pour chaque parcours qu'on refait.
- Piloter à la main : `--speed 4 --control TUBE`, puis `press a`, `stick X Y N`, `wait N`, `mark TEXTE`, préfixe `p2`…`p4`. Capture : `tools/capture_window.sh sortie.png [pid]`.
- Vitesse face à Dolphin : `python3 tools/bench_dolphin.py <ID> --card CARTE` ; toujours comparer les captures des deux côtés. Profil : `tools/profile_scene.py`.
- Images face à Dolphin : `python3 tools/compare_images.py <ID> --save` ; un nouveau jeu : `tools/try_game.py`.
- Cartes de test (les copier avant usage) : `~/Library/Application Support/ppcrecomp/<ID>/test-cards/`.
- Traces de débogage : viser une seule image, jamais toute la partie (760 Mo en trois minutes).
- Remplacer un programme signé (le moteur) : l'effacer avant de copier, sinon macOS le tue au lancement.

## Où lire quoi
| Sujet | Page |
|---|---|
| Architecture actuelle | `docs/architecture.md` |
| Moteur et recompilateur : constats, décisions, pièges, débogage, sessions enregistrées | `docs/moteur.md` |
| Performances : pistes, gains, ce que le code généré exige | `docs/optimisations.md`, `docs/benchmarks/`, `docs/comparaison.md` |
| Rendu, son | `docs/rendu-natif.md`, `docs/audio.md` |
| Jeux essayés, échelle d'état ; page `games.html` (chiffres : `docs/games.json`, puis `tools/readme.py`) | `docs/compatibilite.md` |
| Un jeu : adresses, pièges, sauvegardes de test | `docs/GH4P69.md`, `GM4P01.md`, `GOME01.md`, `GXXP01.md`, `GZ2P01.md`, `GZLP01.md`, `RMCP01.md`, `RSBE01.md`, `RFEP01.md`, `SMNE01.md` |
| Wii | `docs/wii.md` |
| Windows, Linux, compilateur embarqué, contrôles GitHub | `docs/portage-pc.md` |
| Lanceur, versions, site | `docs/lanceur.md` ; page d'accueil : `docs/README.md` (`tools/preview_site.sh`) |
| Améliorations pour plus tard | `docs/roadmap.md` |
| Construire depuis les sources | `docs/construire.md` |
| Améliorations pour plus tard | `docs/roadmap.md` |
| Projets dont s'inspirer, licences | `docs/references.md` |

Jeux de référence, avec leur banc : Path of Radiance (`GFEP01`), Double Dash (`GM4P01`). Sur manette PlayStation, rond = B et carré = X dans **tous** les jeux.
