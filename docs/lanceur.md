# Lanceur Mako

Commencé le 2026-12-25. App dans `launcher/`, séparée du recompilateur : une discussion Claude s'occupe du lanceur, une autre du
recompilateur. Interface en anglais.

```sh
launcher/build.sh             # build/launcher/Mako.app
ditto build/launcher/Mako.app /Applications/Mako.app   # à refaire après chaque construction
launcher/register_native.py   # quels jeux partent en natif
launcher/installer.sh MAKO_CC BUILD DOSSIER   # ce qui installe les jeux (essai) ; DOSSIER = ~/Library/Application Support/Mako/Installer
open build/launcher/Mako.app  # « --args --windowed » : en fenêtre
launcher/release.sh           # le fichier à donner aux joueurs : build/launcher/Mako-<version>.dmg (.zip sur Windows)
launcher/check.sh             # Biome (page) et clang-format (C++) ; --fix corrige
```

- **Architecture** (décidée avec l'utilisateur le 2026-12-25, à la place de SwiftUI) : tout ce qui se voit et s'entend est une page HTML/CSS/JS sans
  bibliothèque (`launcher/web/`), pour Windows, Linux et une mise en ligne plus tard. `main.cpp` (portable, SDL3 et libcurl) lit les disques, télécharge,
  lance les jeux ; `shell.hpp` liste ce qui dépend du système, `shell_mac.mm` le fait pour macOS (WebKit), `shell_win.cpp` pour Windows. Un autre système = un autre `shell_*`.
  La page envoie « mot argument », l'app répond par `receive({…})`. Ouverte seule dans un navigateur, la page montre des jeux inventés (`demo`).
- **But** (utilisateur, 2026-12-25) : le Mac branché à la télé, en soirée ou en voyage, et des amis qui ne sont pas techniciens retrouvent leurs jeux
  d'enfance en quelques clics. Pas de réglage à faire, pas de mot technique. Mako reste dans ce dépôt ; thème ES-DE et dépôt séparé écartés pour l'instant.
- **Manettes** : `main.cpp` (SDL3) les lit, dit à la page ce qui est tenu (`held:`) et guette le retour au menu. Seule dans un navigateur, la page
  les lit elle-même (Gamepad API).
- **Lettres Nintendo** (2026-12-25) : une manette dont le bouton du bas est marqué B d'après SDL (Switch Pro, 8BitDo sur « S ») suit ses lettres,
  A à droite, dans le menu, les jeux natifs (section `controllers` d'`input.json`) et Dolphin (sauf touches réglées par le joueur). Dans son autre
  mode, la 8BitDo Pro 2 se présente comme une manette PS4 de Sony (`054c:05c4`) : ses lettres paraissent alors inversées, et Mako n'y peut rien.
- **Joueurs J1 à J4** (`players.cpp`) : l'ordre des branchements, ou celui de « Choose Players » (chacun appuie sur un bouton à son tour ; J1 réappuie pour
  finir avant). Pas de joueur au clavier : essayé puis retiré à la demande de l'utilisateur, chacun a sa manette.
  - Natif : Mako écrit la section `ports` de `ppcrecomp/input.json` (fichier d'Aurora) avant le jeu, et remet « auto » partout après.
    Le fichier créé par Aurora n'active que le port 1 : sans ce passage, une deuxième manette est ignorée.
  - Dolphin : dossier utilisateur `Mako/Dolphin` (`-u`), fait de liens vers celui du joueur (sauvegardes, cache), sauf `Config`, recopié à chaque
    lancement et où seules les manettes changent. Les touches réglées par le joueur pour ce modèle sont gardées, sinon une disposition par défaut.
- **Sauvegardes communes** (`saves.cpp`, 2026-12-26, demande de l'utilisateur) : une seule partie par jeu, que Dolphin ou le jeu recompilé tourne. Avant et après
  chaque jeu natif, `Saves::share` donne la sauvegarde la plus récente à l'autre côté. GameCube : les `.gci` de Dolphin et notre carte mémoire se convertissent dans les
  deux sens ; Wii : le dossier `data` est copié. `Mako/Same Saves/<ID>` garde l'empreinte de la dernière version commune, ce qui dit lequel des deux côtés a changé.
  Une sauvegarde remplacée va dans `Mako/Old Saves/<ID> <date>` ; une carte vide ou abîmée n'en remplace jamais une. Si les deux ont changé (jeu déjà joué des deux
  côtés avant le partage), Mako demande laquelle garder, une seule fois.
- **Écran d'un jeu** (choisi par l'utilisateur le 2026-12-26, parmi trois) : la barre courbe de l'accueil par-dessus l'image du jeu, « Menu » à gauche,
  « Start » à droite. Au lancement, la barre descend et l'image s'approche ; elle remonte quand le jeu se ferme.
- **Son** (`web/sound.js`) : musique et bruitages originaux, calculés sur place ; rien de Nintendo. Se coupe pendant un jeu ; réglage « Sound ».
- **Fluidité** : un effet coûteux (fond rayé, flou, ombres) sur un grand élément qui bouge fait perdre des images dans WebKit : calque à part, ou s'en
  passer.

- **Jeux** : `~/roms` et ses sous-dossiers (`.iso`, `.gcm`, `.rvz`, `.wbfs`), ou les dossiers ajoutés (Réglages). Un jeu présent deux fois
  n'apparaît qu'une fois. `disc.cpp` réutilise `recomp/src/disc.cpp` et `runtime/banner.cpp`.
- **Installer un jeu** (essai du 2026-12-26, branche `install-game`, Mac ; écrans choisis avec l'utilisateur) : pour un jeu vérifié, un seul bouton, « Install », qui devient
  « Start » ; la progression fait le tour du bouton, et un second appui arrête tout. Pas de « Start » avant : ces jeux n'ont jamais besoin de Dolphin. « Native » est un badge, pas un bouton.
  - `Installer/` contient `ppcrecomp`, `mako-cc`, le moteur commun et leur `version`. Fait par `installer.sh` sur GitHub (`mako.yml`, sans rien de Homebrew), joint à chaque version de Mako
    (`Mako-Installer-Mac.tar.xz`), téléchargé au premier « Install » : les 40 premiers % de l'anneau. Jeux proposés : « Playable » et GameCube dans `docs/games.json`, lus à la construction de Mako.
  - Le jeu fini est dans `Installed/<ID>-<version>.dylib` : une autre version du moteur, et il est à réinstaller. Un build de `Native/` passe devant.
  - `tend_installs` : une installation à la fois, les autres attendent ; aucune pendant une partie (elle repart de zéro après). Échec : message, puis « Start » avec Dolphin jusqu'au prochain lancement.
  - Essayé avec le paquet de GitHub (24 Mo, 2026-12-26) : Double Dash (43 s, machine chargée) et Path of Radiance (34 s) s'installent et démarrent, sans Dolphin ; aucune partie jouée. Sur GitHub, LLVM
    prend 40 min la première fois, puis vient du cache : 8 min en tout.
  - Mesuré sur M4 : Double Dash en 30 s environ, menu fluide pendant ce temps (99 % des images en 19 ms ou moins) ; une priorité réduite n'apporte rien et double presque la durée.
  - **Renouvelé après chaque mise à jour de Mako** (`renew_installed`) : `Installer/mako` dit quelle version l'a téléchargé. Le nouveau paquet arrive en silence, les jeux installés restent jouables ;
    ils ne se réinstallent, tout seuls, que si la traduction, le compilateur ou `ppc/*.h` ont changé (`version`) : un correctif de `runtime/` seul arrive sans réinstaller. Sans réseau, l'ancien moteur reste, et Mako réessaie au lancement suivant. Fait par `installer.sh`, sans ce fichier, il est gardé.
  - Reste : les jeux Wii (modules) ; désinstaller ; Windows.
- **Moteur** (un éclair sur la vignette d'un jeu natif ; un badge « Native » sur son écran ; rien pour les autres) : natif si `~/Library/Application Support/Mako/Native/<ID>/` contient `game.dylib` ou `game` (un programme) et un disque qu'il sait lire
  (`disc`, sinon celui de la bibliothèque) ; sinon Dolphin. `register_native.py` y met des liens pour les jeux « Playable » de `docs/games.json` :
  à relancer quand un état change. Le lanceur ne dit pas au joueur quel moteur tourne.
- **Dolphin caché** (utilisateur, 2026-12-26) : il reste le secours, mais le menu ne le nomme plus, sauf quand il faut l'installer (le joueur doit savoir quelle app arrive chez lui). **But : s'en passer**,
  une fois l'installation prête pour les autres jeux et pour Windows, et la Wiimote gérée par notre moteur.
- **Dolphin** : celui de l'utilisateur, avec ses sauvegardes ; quelques réglages passés par `-C`, sans toucher à sa configuration.
- **Installer Dolphin** (`install_dolphin`, `shell::place_dolphin`) : au premier jeu qui en a besoin, un clic. L'adresse que lit le propre outil de mise à jour de Dolphin
  (`dolphin-emu.org/update/latest/beta/`) donne la dernière version. Mac : signature de l'équipe Dolphin vérifiée, copie dans Applications. Windows : `tar.exe` du système
  (il lit le `.7z`), dans `%LOCALAPPDATA%\Programs` ; si les bibliothèques C++ de Microsoft sont plus vieilles que le compilateur de Dolphin (écrit dans `Dolphin.exe`),
  leur installeur officiel est lancé, et Windows demande l'accord du joueur. Rien de Dolphin n'est dans Mako. Ensuite, Dolphin se met à jour lui-même quand on l'ouvre.
- **Écran** : chaque jeu s'ouvre sur l'écran où est Mako. Natif : variable `PPC_SCREEN=x,y` (un point de cet écran), lue par `runtime/render.cpp` ; un jeu
  compilé avant l'ignore et s'ouvre sur l'écran principal. Dolphin : place de sa fenêtre écrite dans notre copie de `Qt.ini` (`window_place`).
- **Image des jeux** (Réglages) : résolution, proportions et icônes de boutons, une seule liste (`choices` dans `main.cpp`) pour le natif (son
  `settings.ini`, réécrit à chaque lancement) et Dolphin (`-C`). Par défaut : la résolution de l'écran. Les icônes ne changent que dans les jeux natifs.
- **Vignettes** (`fetchPictures` dans `app.js`) : logo de libretro-thumbnails (GitHub, trouvé par le nom) sur l'illustration de la jaquette de GameTDB (par
  identifiant de disque). Téléchargées une fois dans `~/Library/Application Support/Mako/Art` ; elles appartiennent aux éditeurs : jamais dans le
  dépôt ni dans l'app. L'illustration (`choose_part`) est la hauteur de la jaquette où Vision voit le moins de texte, pour ne pas doubler le logo. Vision en
  série : ses requêtes parallèles s'attendent sans fin. Sans image : bannière du disque, sinon titre.
- **Style** proche du menu de la Wii (demande de l'utilisateur), dessiné par nous, sans logo ni son de Nintendo. Clair par défaut. Barre du bas :
  Réglages à gauche, heure au centre, Quitter à droite ; on y descend depuis la dernière rangée.
- **Allure** (utilisateur, 2026-12-26) : la Wii remise au goût du jour, sobre. Tous les écrans gardent la barre du menu ; une question ou un
  message la fait monter (`ask` dans `app.js`). Pas de nom de jeu près des vignettes : le logo suffit.
- **Menu HOME** : bouton PS / Xbox, ou les deux petits boutons du milieu (Create + Options), ou L1 + R1 + Start, tenus une seconde. Mako apparaît par-dessus le jeu, puis
  le fige (`shell::freeze` : SIGSTOP, `NtSuspendProcess`). « Continue » attend que le bouton soit relâché, sinon le jeu le prendrait pour lui. « Quit Game » le réveille et
  lui demande de se fermer (SIGTERM, WM_CLOSE) ; ⌘Q au clavier. macOS se sert aussi du bouton PS (« Game Overlay »).
  Son allure suit celle du menu HOME de la Wii (demande de l'utilisateur) : bandeau avec le titre, deux grands boutons, bandeau des quatre joueurs et de leurs batteries.
- **Sans couture** (`shell::stand`) : `Curtain`, l'image du jeu cache sa fenêtre qui s'ouvre (jusqu'à une seconde après qu'elle remplit l'écran) ou se ferme ; `Over`, le menu HOME ;
  `Behind`, fondu vers le jeu. Sur Mac la fenêtre est transparente ; il faut le mode « accessoire » (sans icône dans le Dock), sinon macOS ne la montre pas par-dessus le plein
  écran d'une autre app. Sur Windows, la page reçoit une photo de l'écran. Si le joueur va vers une autre app pendant la pause, Mako ne reste pas au-dessus.
- **Plein écran de Mako sur Mac** : une fenêtre sans cadre qui couvre l'écran, pas le plein écran de macOS (un bureau à part). Sinon Dolphin s'ouvre en fenêtre :
  macOS quitte ce bureau au moment où Dolphin veut passer en plein écran, et l'oublie. La 0.2.0 a ce défaut.
- **Jeu recompilé, dans Mako** (Mac, demande de l'utilisateur, 2026-12-26) : un jeu est une bibliothèque, `game.dylib` (moteur et code du jeu, mêmes réglages que le programme
  seul), qui ne montre que les fonctions `mako_…` (`runtime/embed.cpp`). Mako en charge une copie neuve à chaque partie (variables vierges), lui donne un `CAMetalLayer`
  sous la page, et le jeu tourne sur son propre fil. Aucune API privée d'Apple. Le programme `ppcrun_native` reste, pour les essais et la ligne de commande.
  - **Pause** : le jeu attend après une image. **Quitter** : `longjmp` jusqu'au début de son fil, puis Aurora et la mémoire sont rendus ; 11 à 17 Mo restent par partie.
  - **Plantage** (`shell::on_crash`) : Mako tombe avec le jeu, mais lance d'abord un autre Mako (`--after <ID> crashed`), qui range la sauvegarde et le dit au joueur ;
    trace dans `crash.txt`. **Jeu bloqué** : 10 s après « Quit Game », même relais, sans message.
  - **Énergie** (Double Dash, 3×) : comme dans sa propre fenêtre, à l'écart entre passages près (4,3 à 4,5 mJ par image contre 4,0 à 4,3 ; mêmes instructions).
  - `MAKO_GAME_OPTIONS` : options de plus pour le jeu, pour les essais. Sur Windows, le jeu reste un programme à part (`game`).
  - Les bibliothèques de Homebrew ne sont pas jointes : le jeu est construit sur le Mac où il tourne. À faire avec « Install Game ».
- **Dolphin reste indépendant (décision de l'utilisateur, 2026-12-26)** : Mako se branche toujours au Dolphin officiel, jamais modifié, le plus intégré possible sans
  l'exiger (il garde sa fenêtre, comme dans la 0.4.0). Le 100 % intégré est exigé des seuls jeux recompilés. Les deux moteurs restent à peu près interchangeables :
  même lancement, même menu HOME, mêmes sauvegardes. Et l'App Store ne doit pas être exclu : pas d'API privée d'Apple.
- **Pistes écartées** : un Dolphin à nous qui dessine dans Mako (essai concluant sur Mac : 11,1 M d'instructions par image contre 11,7 M, un passage ; rustine dans
  `~/dev/_ext/mako-engine/`), pour l'entretien et la licence GPL ; le core libretro (`libretro/dolphin`, suivi de près, compilé pour Mac et Windows, Vulkan sur Mac),
  non essayé, à reprendre si Dolphin devait un jour dessiner dans Mako.
- **Priorité (utilisateur, 2026-12-26)** : proposer surtout des jeux recompilés. Dolphin reste un secours, et Mako un frontal pour le Dolphin officiel, rien de plus.

## Les autres frontaux (relevé du 2026-12-26)
- **Généralistes** : ES-DE (macOS, Windows, Linux, Android), Playnite (Windows, MIT), LaunchBox (Windows, payant), Pegasus, RetroBat (Windows), Steam ROM Manager. Tous
  lancent Dolphin par une ligne de commande : `Dolphin -b -e <disque>`.
- **Pour Dolphin** : Nostlan (payant, jaquettes, installe les émulateurs en un clic) ; Dolphin Consolizer (esprit console, mais demande un Dolphin modifié).
- **S'y brancher** : pas de greffon à écrire, Mako peut être un « émulateur » de plus. Il lui manque une commande qui joue un disque et rend la main à la fin
  (`Mako <disque>` : recompilé s'il l'est, Dolphin sinon). Puis une règle dans `es_find_rules.xml` et `es_systems.xml` pour ES-DE (d'abord chez soi, dans
  `~/ES-DE/custom_systems`), un `emulator.yaml` pour Playnite. Proposer ces fichiers à leurs projets engage l'utilisateur : à faire avec son accord.

## Versions (macOS et Windows, 2026-12-25)

- **Fabrication** : `.github/workflows/mako.yml`, à chaque push qui touche le lanceur : `launcher/release.sh` sur un Mac et un Windows de GitHub (bibliothèques
  par vcpkg, faites pour macOS 15), puis `launcher/windows/try.mjs` essaie Mako sur Windows avec un vrai Dolphin et un mini-disque à nous.
- **Commits conventionnels et semver** : `feat(mako): …` donne 0.X.0, `fix(mako): …` donne 0.0.X (`launcher/cliff.toml`) ; le texte du commit, en anglais, devient
  la note de version. Seuls comptent les commits qui touchent `launcher/`.
- **Publier** (seulement quand l'utilisateur le demande) : `gh workflow run mako.yml -f publish=true`. Rien n'est publié si l'essai Windows échoue. Les noms
  `Mako-Mac.dmg` et `Mako-Windows.zip` ne changent pas : `docs/install.md` y pointe.
- **Mises à jour** (demande de l'utilisateur, 2026-12-26 : en un clic, jamais sans l'accord du joueur) : à l'ouverture, Mako lit `releases.atom` sur GitHub (pas l'API,
  limitée en nombre d'appels) ; une version plus récente fait apparaître un bouton rond près de « Quitter ». « Update » télécharge le fichier du site, remplace Mako là où il
  est et le rouvre (`start_update`, `shell::place_update`), en 5 s environ sur Mac. Sans réseau, rien ne s'affiche ; en cas d'échec, l'ancien reste et le site est proposé.
  Windows : un programme ouvert se renomme mais ne se remplace pas, l'ancien attend dans `Mako.old` jusqu'à l'ouverture suivante. Les versions jusqu'à la 0.6.0 ne savent
  pas se mettre à jour. Pour essayer : `MAKO_PRETEND=0.0.1` fait croire à une vieille version ; Mako devient alors vraiment celui qui est publié.
- **Changelog** (demande de l'utilisateur, 2026-12-26 : tenu automatiquement) : `docs/changelog.html` affiche les notes des versions publiées sur GitHub, seule source ;
  publier reconstruit le site. Corriger une ancienne note : `gh release edit`, puis `gh api -X POST repos/thomashbrnrd/mako/pages/builds`. Écrire chaque `feat` et `fix`
  pour un joueur : ce qu'il voit, sans mot technique ; le reste en `refactor`, `test` ou `docs`. Relire les notes avant de publier (fichier `notes` de l'essai GitHub).
- **Guide d'installation** : `docs/install.md`, page du site et « Read Me First » des deux fichiers.
- **Aucun jeu en natif** dans ces versions : la traduction demande encore des outils de développement, tout passe par Dolphin.
- L’essai joue avec une manette PlayStation virtuelle (ViGEm) : le Windows serveur de GitHub n’a pas le pilote des manettes Xbox.
- Ni signature Apple ni signature Windows : les deux systèmes avertissent à la première ouverture.
- **Windows** (`shell_win.cpp`) : page dans WebView2 ; Dolphin cherché dans les dossiers habituels, sinon montré par le joueur ; jonctions à la place des
  liens ; fermeture du jeu par sa fenêtre. Une vraie manette Xbox est reconnue (chez un ami, 2026-12-25) ; pas encore de vrai jeu essayé ; illustrations moins bien cadrées (pas de Vision).

## Limites connues

- **Mac saturé** : derrière un jeu, macOS met Mako en priorité basse (54 → 4) malgré `beginActivity` ; pendant une compilation, le menu HOME a mis plus de
  25 s à répondre, ou n'est pas venu (2026-12-26). Sans effet sur un Mac calme. Piste : `NSActivityLatencyCritical`.
- **Wii Remote** : les jeux qui l'exigent sont mis de côté (décidé par l'utilisateur, 2026-12-26) ; ceux qui acceptent la manette classique sont à brancher sur la
  manette du joueur, sans jamais lui faire ouvrir Dolphin.
- **Manette en mode Switch et en filaire, vue mais muette** (2026-12-25) : un navigateur dont une page a lu les manettes (Chrome, ou l'aperçu de l'app
  Claude) lui renvoie sans fin sa prise de contact (`80 02`, ~14 fois par seconde), et elle n'envoie jamais ses boutons, à aucun programme. Trouvé en
  comptant ses messages (que des `81 02`, aucun `30`) et avec `sample` (`IOHIDDeviceSetReport` dans « Gamepad polling thread »).
- Pas encore vérifié avec une vraie manette : navigation, retour au menu, carte qui s'allume dans l'écran des manettes. Le choix des joueurs
  est vérifié avec des manettes virtuelles SDL, jusque dans un jeu natif ; côté Dolphin, seulement les fichiers écrits.
- Deux manettes du même modèle dans Dolphin : il ne les distingue que par un numéro d'ordre, qui peut être inversé. Le natif utilise le numéro de série.
- Jeux Wii à la télécommande dans Dolphin : les touches sont celles que le joueur a réglées ; pas de disposition par défaut.
- Le partage des sauvegardes lit le dossier de fichiers `.gci` (réglage normal de Dolphin), pas une image de carte `.raw`.
- Sauvegardes communes : ne pas jouer au même jeu dans Mako et dans Dolphin en même temps (Dolphin réécrit la sienne en se fermant).
- La batterie des manettes n'est pas donnée par SDL sur macOS : rien ne s'affiche.

## Ensuite

1. Mesurer la fluidité de Dolphin en 4K, machine au calme (pas encore fait). Disposition par défaut pour les jeux Wii à la télécommande.
2. Vignettes animées et jingles des disques Wii (`opening.bnr` ; ceux de GameCube n'ont qu'une image fixe de 96×32, sans son).
3. Jeu en ligne : voir `docs/wii.md`.
