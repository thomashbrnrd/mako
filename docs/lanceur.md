# Lanceur Mako

Commencé le 2026-12-25. App dans `launcher/`, séparée du recompilateur : une discussion Claude s'occupe du lanceur, une autre du
recompilateur. Interface en anglais et en français (demande de l'utilisateur, 2026-12-28).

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
  A à droite, dans le menu, et dans les jeux (section `controllers` d'`input.json`). Dans son autre
  mode, la 8BitDo Pro 2 se présente comme une manette PS4 de Sony (`054c:05c4`) : ses lettres paraissent alors inversées, et Mako n'y peut rien.
- **Joueurs J1 à J4** (`players.cpp`) : l'ordre des branchements, ou celui de « Choose Players » (chacun appuie sur un bouton à son tour ; J1 réappuie pour
  finir avant). **Sans aucune manette, le clavier est J1** (demande de l'utilisateur, 2026-12-30 ; retiré le 2026-12-25, remis pour ceux qui n'en ont pas) :
  section `keyboard` d'`input.json` ; sur Mac, la fenêtre de Mako reçoit les touches et les donne au jeu (`mako_key`). Échap met en pause.
  - Natif : Mako écrit la section `ports` de `ppcrecomp/input.json` (fichier d'Aurora) avant le jeu, et remet « auto » partout après.
    Le fichier créé par Aurora n'active que le port 1 : sans ce passage, une deuxième manette est ignorée.
- **Sauvegardes communes** (`saves.cpp`, 2026-12-26, demande de l'utilisateur) : une seule partie par jeu, que Dolphin ou le jeu recompilé tourne. Avant et après
  chaque jeu natif, `Saves::share` donne la sauvegarde la plus récente à l'autre côté. GameCube : les `.gci` de Dolphin et notre carte mémoire se convertissent dans les
  deux sens ; Wii : le dossier `data` est copié. `Mako/Same Saves/<ID>` garde l'empreinte de la dernière version commune, ce qui dit lequel des deux côtés a changé.
  Une sauvegarde remplacée va dans `Mako/Old Saves/<ID> <date>` ; une carte vide ou abîmée n'en remplace jamais une. Si les deux ont changé (jeu déjà joué des deux
  côtés avant le partage), Mako demande laquelle garder, une seule fois.
- **Langues** (`web/words.js`) : textes en anglais dans le code (`t('…')`), leur français dans ce fichier. Réglage « Language » : Automatic (la langue du système, sinon l'anglais), English ou
  Français. Les réglages gardés et les messages de `main.cpp` restent en anglais ; la page les traduit. Les jeux, eux, ne suivent pas ce réglage.
- **Écran d'un jeu** (choisi par l'utilisateur le 2026-12-26, parmi trois) : la barre courbe de l'accueil par-dessus l'image du jeu, « Menu » à gauche,
  « Start » à droite. Au lancement, la barre descend et l'image s'approche ; elle remonte quand le jeu se ferme.
- **Son** (`web/sound.js`) : musique et bruitages originaux, calculés sur place ; rien de Nintendo. Se coupe pendant un jeu ; réglage « Sound ».
- **Fluidité** : un effet coûteux (fond rayé, flou, ombres) sur un grand élément qui bouge fait perdre des images dans WebKit : calque à part, ou s'en
  passer.

- **Jeux** : `~/roms` et ses sous-dossiers (`.iso`, `.gcm`, `.rvz`, `.wbfs`), ou les dossiers ajoutés (Réglages). Un jeu présent deux fois
  n'apparaît qu'une fois. `disc.cpp` réutilise `recomp/src/disc.cpp` et `runtime/banner.cpp`.
- **Installer un jeu** (2026-12-26, écrans choisis avec l'utilisateur ; tous les jeux et Windows depuis la 0.8.0) : un seul bouton, « Install », qui devient
  « Start » ; la progression fait le tour du bouton, et un second appui arrête tout. Sur la vignette : une flèche tant que le jeu n'est pas installé (choisie parmi quatre, 2026-12-27), rien ensuite ; image assombrie et barre pendant l'installation.
  - `Installer/` contient `ppcrecomp`, `mako-cc`, le moteur commun et leur `version`. Fait par `installer.sh` sur GitHub (`mako.yml`, sans rien de Homebrew), joint à chaque version de Mako
    (`Mako-Installer-Mac.tar.xz`, `Mako-Installer-Windows.zip`), téléchargé au premier « Install » : les 40 premiers % de l'anneau. Tous les jeux sont proposés ; une image que nos jeux ne lisent pas (Wii chiffré, `.wbfs`) n'apparaît pas (utilisateur, 2026-12-27) : `docs/install.md` dit comment la convertir.
  - **Windows** : le moteur est un programme, `game.exe`, avec ses bibliothèques et celles de Microsoft ; `installer.sh` donne aux trois programmes le manifeste de Mako (accents dans les noms) et leur retire la fenêtre noire. `MAKO_INSTALLER=<fichier>` : un autre paquet, pour les essais. GitHub installe et joue notre disque d'essai à chaque construction (réussi le 2026-12-27) ; aucun vrai jeu sur un vrai PC.
  - Le jeu fini est dans `Installed/<ID>-<version>.dylib` : une autre version du moteur, et il est à réinstaller. Un build de `Native/` passe devant.
  - `tend_installs` : une installation à la fois, les autres attendent ; aucune pendant une partie (elle repart de zéro après). Échec : message, et « Install » reste.
  - Essayé avec le paquet de GitHub (24 Mo, 2026-12-26) : Double Dash (43 s, machine chargée) et Path of Radiance (34 s) s'installent et démarrent, sans Dolphin ; aucune partie jouée. Sur GitHub, LLVM
    prend 40 min la première fois, puis vient du cache : 8 min en tout.
  - Mesuré sur M4 : Double Dash en 30 s environ, menu fluide pendant ce temps (99 % des images en 19 ms ou moins) ; une priorité réduite n'apporte rien et double presque la durée.
  - **Renouvelé après chaque mise à jour de Mako** (`renew_installed`) : `Installer/mako` dit quelle version l'a téléchargé. Le nouveau paquet arrive en silence, les jeux installés restent jouables ;
    ils ne se réinstallent, tout seuls, que si la traduction, le compilateur ou `ppc/*.h` ont changé (`version`) : un correctif de `runtime/` seul arrive sans réinstaller. Sans réseau, l'ancien moteur reste, et Mako réessaie au lancement suivant. Fait par `installer.sh`, sans ce fichier, il est gardé.
  - Reste : désinstaller ; un vrai jeu sur un vrai PC.
- **Builds faits à la main** : `Mako/Native/<ID>/`, avec `game.dylib` ou `game` (un programme) et un disque (`disc`, sinon celui de la bibliothèque), passe devant ce que Mako installe.
  `register_native.py` y met des liens ; ces builds ne se rafraîchissent plus que par `tools/rebuild.py --linked ID`.
- **Plus de Dolphin (utilisateur, 2026-12-27)** : Mako ne le lance, ne l'installe et ne le cherche plus, sur Mac comme sur Windows. Il ne reste que le partage des sauvegardes. L'ancien code est dans la 0.7.0.
- **Écran** : chaque jeu s'ouvre sur l'écran où est Mako. Natif : variable `PPC_SCREEN=x,y` (un point de cet écran), lue par `runtime/render.cpp` ; un jeu
  compilé avant l'ignore et s'ouvre sur l'écran principal.
- **Image des jeux** (Réglages) : résolution, proportions et icônes de boutons, une seule liste (`choices` dans `main.cpp`), écrite dans
  `settings.ini` à chaque lancement. Par défaut : la résolution de l'écran. « Aspect Ratio » réunit deux clés du moteur (2026-12-27) : Widescreen
  (par défaut, `widescreen=auto` : 16:9 pour les jeux GameCube vérifiés), Original (`widescreen=0`, bandes noires), Fill the Screen (`keep_aspect=0`, image étirée).
  « Camera » : Modern (`modern_camera=1`, le stick droit tourne la vue du côté où il pousse ; The Wind Waker pour l'instant) ou Original.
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
- **Plein écran de Mako sur Mac** : celui de macOS (2026-12-31), donc barre des menus, Mission Control et geste à trois doigts. Avant, une fenêtre sans cadre cachait la
  barre des menus, et il fallait quitter Mako pour aller au Bluetooth ; elle ne servait qu'à ouvrir Dolphin par-dessus. macOS ignore une demande pendant qu'il entre ou
  sort : `set_fullscreen` attend la fin. À côté de la caméra, la bande reste noire. L'image d'un jeu garde ses proportions si la fenêtre change de taille.
- **Associer une manette** (2026-12-31) : ouvre les réglages Bluetooth du système, depuis l'écran des manettes, le menu HOME, et une question au lancement si aucune
  manette n'est là ; la question s'en va dès qu'une manette se connecte.
- **Jeu recompilé, dans Mako** (Mac, demande de l'utilisateur, 2026-12-26) : un jeu est une bibliothèque, `game.dylib` (moteur et code du jeu, mêmes réglages que le programme
  seul), qui ne montre que les fonctions `mako_…` (`runtime/embed.cpp`). Mako en charge une copie neuve à chaque partie (variables vierges), lui donne un `CAMetalLayer`
  sous la page, et le jeu tourne sur son propre fil. Aucune API privée d'Apple. Le programme `ppcrun_native` reste, pour les essais et la ligne de commande.
  - **Pause** : le jeu attend après une image. **Quitter** : `longjmp` jusqu'au début de son fil, puis Aurora et la mémoire sont rendus ; 11 à 17 Mo restent par partie.
  - **Plantage** (`shell::on_crash`) : Mako tombe avec le jeu, mais lance d'abord un autre Mako (`--after <ID> crashed`), qui range la sauvegarde et le dit au joueur ;
    trace dans `crash.txt`. **Jeu bloqué** : 10 s après « Quit Game », même relais, sans message.
  - **Énergie** (Double Dash, 3×) : comme dans sa propre fenêtre, à l'écart entre passages près (4,3 à 4,5 mJ par image contre 4,0 à 4,3 ; mêmes instructions).
  - `MAKO_GAME_OPTIONS` : options de plus pour le jeu, pour les essais. Sur Windows, le jeu reste un programme à part (`game`).
  - Les bibliothèques de Homebrew ne sont pas jointes : le jeu est construit sur le Mac où il tourne. À faire avec « Install Game ».
- **App Store** : à ne pas exclure (utilisateur) ; pas d'API privée d'Apple.

## Les autres frontaux (relevé du 2026-12-26)
- **Généralistes** : ES-DE (macOS, Windows, Linux, Android), Playnite (Windows, MIT), LaunchBox (Windows, payant), Pegasus, RetroBat (Windows), Steam ROM Manager. Tous
  lancent Dolphin par une ligne de commande : `Dolphin -b -e <disque>`.
- **Pour Dolphin** : Nostlan (payant, jaquettes, installe les émulateurs en un clic) ; Dolphin Consolizer (esprit console, mais demande un Dolphin modifié).
- **S'y brancher** : pas de greffon à écrire, Mako peut être un « émulateur » de plus. Il lui manque une commande qui joue un disque et rend la main à la fin
  (`Mako <disque>`). Puis une règle dans `es_find_rules.xml` et `es_systems.xml` pour ES-DE (d'abord chez soi, dans
  `~/ES-DE/custom_systems`), un `emulator.yaml` pour Playnite. Proposer ces fichiers à leurs projets engage l'utilisateur : à faire avec son accord.

## Versions (macOS et Windows, 2026-12-25)

- **Fabrication** : `.github/workflows/mako.yml` : `launcher/release.sh` sur un Mac et un Windows de GitHub (bibliothèques par vcpkg, faites pour macOS 15), puis
  `launcher/windows/try.mjs` essaie Mako sur Windows : il installe et joue un mini-disque à nous.
- **Publication** (demande de l'utilisateur, 2026-12-27) : un push sur `main` qui contient un `feat`, un `fix` ou un `perf` publie une version, en 9 min environ ; les autres ne construisent rien. Des push rapprochés
  peuvent n'en faire qu'une, qui contient tout. Rien n'est publié si une étape échoue : `gh workflow run mako.yml` la relance. Sur une autre branche
  (`--ref <branche>`), cette commande essaie sans publier. Les noms `Mako-Mac.dmg` et `Mako-Windows.zip` ne changent pas : `docs/install.md` y pointe.
- **Commits conventionnels, gitmoji et semver** : `feat(mako): ✨ …` donne 0.X.0, `fix(mako): 🐛 …` et `perf(engine): ⚡️ …` donnent 0.0.X, le reste (`docs: 📝 …`) rien (`launcher/cliff.toml`) ; le texte du
  commit, en anglais, devient la note de version. `tools/hooks/commit-msg` refuse les autres.
- **Mises à jour** (demande de l'utilisateur, 2026-12-26 : en un clic, jamais sans l'accord du joueur) : à l'ouverture, Mako lit `releases.atom` sur GitHub (pas l'API,
  limitée en nombre d'appels) ; une version plus récente fait apparaître un bouton rond près de « Quitter ». « Update » télécharge le fichier du site, remplace Mako là où il
  est et le rouvre (`start_update`, `shell::place_update`), en 5 s environ sur Mac. Sans réseau, rien ne s'affiche ; en cas d'échec, l'ancien reste et le site est proposé.
  Windows : un programme ouvert se renomme mais ne se remplace pas, l'ancien attend dans `Mako.old` jusqu'à l'ouverture suivante. Les versions jusqu'à la 0.6.0 ne savent
  pas se mettre à jour. Pour essayer : `MAKO_PRETEND=0.0.1` fait croire à une vieille version ; Mako devient alors vraiment celui qui est publié.
- **Changelog** (demande de l'utilisateur, 2026-12-26 : tenu automatiquement) : `docs/changelog.html` affiche les notes des versions publiées sur GitHub, seule source ;
  publier reconstruit le site. Corriger une ancienne note : `gh release edit`, puis `gh api -X POST repos/thomashbrnrd/mako/pages/builds`. Écrire chaque `feat` et `fix`
  pour un joueur : ce qu'il voit, sans mot technique ; le reste (`refactor`, `test`, `docs`…) n'y paraît pas.
- **Images du site** : `node launcher/pictures.mjs` photographie les menus, en clair et en sombre, avec les jeux inventés de la page ; à relancer quand l'interface change. Jaquettes des jeux inventés : `launcher/covers.mjs`, pour ces images seulement (pas dans l'app).
- **Vrai menu sur l'accueil** (demande de l'utilisateur, 2026-12-27) : `docs/menu.html` affiche `launcher/web` de `main` (par jsDelivr, à jour en 12 h au plus) avec les jeux de `docs/games.json`, jaquettes et logos par
  lien, jamais copiés. Il remplace trois images du README, qui gardent des jeux inventés sur GitHub. Un nouveau jeu y entre seul ; son logo et son cadrage s'ajoutent dans `ART`, depuis le dossier `Art` de Mako.
- **Guide d'installation** : `docs/install.md`, page du site et « Read Me First » des deux fichiers.
- L’essai joue avec une manette PlayStation virtuelle (ViGEm) : le Windows serveur de GitHub n’a pas le pilote des manettes Xbox.
- Ni signature Apple ni signature Windows : les deux systèmes avertissent à la première ouverture.
- **Windows** (`shell_win.cpp`) : page dans WebView2 ; fermeture du jeu par sa fenêtre. Une vraie manette Xbox est reconnue (chez un ami, 2026-12-25) ; pas encore de vrai jeu essayé ; illustrations moins bien cadrées (pas de Vision).

## Limites connues

- **Mac saturé** : derrière un jeu, macOS met Mako en priorité basse (54 → 4) malgré `beginActivity` ; pendant une compilation, le menu HOME a mis plus de
  25 s à répondre, ou n'est pas venu (2026-12-26). Sans effet sur un Mac calme. Piste : `NSActivityLatencyCritical`.
- **Wii Remote** : les jeux qui l'exigent sont mis de côté (décidé par l'utilisateur, 2026-12-26) ; ceux qui acceptent la manette classique sont à brancher sur la
  manette du joueur.
- **Manette en mode Switch et en filaire, vue mais muette** (2026-12-25) : un navigateur dont une page a lu les manettes (Chrome, ou l'aperçu de l'app
  Claude) lui renvoie sans fin sa prise de contact (`80 02`, ~14 fois par seconde), et elle n'envoie jamais ses boutons, à aucun programme. Trouvé en
  comptant ses messages (que des `81 02`, aucun `30`) et avec `sample` (`IOHIDDeviceSetReport` dans « Gamepad polling thread »).
- Pas encore vérifié avec une vraie manette : navigation, retour au menu, carte qui s'allume dans l'écran des manettes. Le choix des joueurs
  est vérifié avec des manettes virtuelles SDL, jusque dans un jeu natif.
- Le partage des sauvegardes lit le dossier de fichiers `.gci` (réglage normal de Dolphin), pas une image de carte `.raw`.
- Sauvegardes communes : ne pas jouer au même jeu dans Mako et dans Dolphin en même temps (Dolphin réécrit la sienne en se fermant).
- La batterie des manettes n'est pas donnée par SDL sur macOS : rien ne s'affiche.

## Ensuite

1. Un vrai jeu sur un vrai PC sous Windows. Images Wii chiffrées (`.iso`, `.wbfs`) : pas de clé dans Mako (utilisateur, 2026-12-27) ; le guide dit de les convertir avec Dolphin.
2. Vignettes animées et jingles des disques Wii (`opening.bnr` ; ceux de GameCube n'ont qu'une image fixe de 96×32, sans son).
3. Jeu en ligne : voir `docs/wii.md`.
