// The menu's words: written in English in the code, and here in French. {0} is a value.

const french = {
  // The menu
  'Add games': 'Ajouter des jeux',
  'Choose the folder with your games': 'Choisis le dossier de tes jeux',
  'Looking for games…': 'Recherche des jeux…',
  'Previous page': 'Page précédente',
  'Next page': 'Page suivante',
  Settings: 'Réglages',
  Controllers: 'Manettes',
  'Update Mako': 'Mettre Mako à jour',
  Quit: 'Quitter',
  'Hide Mako': 'Masquer Mako',
  'Quit Mako': 'Quitter Mako',
  '{0}, native': '{0}, installé',

  // A game
  Menu: 'Menu',
  Start: 'Jouer',
  Install: 'Installer',
  'Installing…': 'Installation…',
  Continue: 'Continuer',
  'Quit Game': 'Quitter le jeu',
  'To pause, hold both small middle buttons of the controller for a second.':
    'Pour faire une pause, garde les deux petits boutons du milieu de la manette enfoncés une seconde.',
  'Which save do you want to play?': 'Quelle sauvegarde veux-tu utiliser ?',
  'The other one is kept aside.': 'L’autre est gardée de côté.',
  'Most recent': 'La plus récente',
  Older: 'Plus ancienne',

  // Settings
  'Add a Games Folder': 'Ajouter un dossier',
  'Look for New Games': 'Actualiser les jeux',
  '{0} game': '{0} jeu',
  '{0} games': '{0} jeux',
  'Looking…': 'Recherche…',
  Pictures: 'Images',
  'Download again': 'Télécharger à nouveau',
  Resolution: 'Résolution',
  'Same as Screen': 'Celle de l’écran',
  'Aspect Ratio': 'Format de l’image',
  Widescreen: 'Écran large',
  'Fill the Screen': 'Remplir l’écran',
  Original: 'D’origine',
  'Button Icons': 'Icônes des boutons',
  'Match Controller': 'Selon la manette',
  Camera: 'Caméra',
  Modern: 'Moderne',
  Sound: 'Son',
  'Music and effects': 'Musique et effets',
  'Effects only': 'Effets seulement',
  Off: 'Désactivé',
  On: 'Activé',
  Appearance: 'Apparence',
  Light: 'Claire',
  Dark: 'Sombre',
  Automatic: 'Automatique',
  'Full Screen': 'Plein écran',
  Language: 'Langue',

  // Controllers
  'P{0}': 'J{0}',
  'Press any button': 'Appuie sur un bouton',
  'No controller': 'Aucune manette',
  'Player {0}, press any button on your controller.': 'Joueur {0}, appuie sur un bouton de ta manette.',
  'Everyone is here? Player 1, press again.': 'Tout le monde est là ? Joueur 1, appuie à nouveau.',
  'Press L or R to see which controller is which.': 'Appuie sur L ou R pour reconnaître chaque manette.',
  Keyboard: 'Clavier',
  'Keyboard: arrows to move, Space is A, S D F are B X Y, E and R are L and R, T is Z, I J K L are the C stick, Enter is Start.':
    'Clavier : flèches pour bouger, Espace pour A, S D F pour B X Y, E et R pour L et R, T pour Z, I J K L pour le stick C, Entrée pour Start.',
  'To pause, press Escape.': 'Pour mettre en pause, appuie sur Échap.',
  'Pair a Controller': 'Associer une manette',
  'No controller is connected': 'Aucune manette n’est connectée',
  'Turn yours on. The first time, pair it in the Bluetooth settings.':
    'Allume la tienne. La première fois, associe-la dans les réglages Bluetooth.',
  'Use the Keyboard': 'Jouer au clavier',
  Done: 'Terminé',
  'Choose Players': 'Choisir les joueurs',

  // Updates
  'Mako {0} is available': 'Mako {0} est disponible',
  'It takes a few seconds. Your games and saves stay as they are.':
    'Cela prend quelques secondes. Tes jeux et tes sauvegardes ne changent pas.',
  'Not Now': 'Plus tard',
  Update: 'Mettre à jour',
  'Updating Mako…': 'Mise à jour de Mako…',
  'Almost ready…': 'Bientôt prêt…',
  '{0}%': '{0} %',
  Cancel: 'Annuler',
  'Mako could not be updated': 'La mise à jour de Mako a échoué',
  'Check your internet connection, or get the new version from its site.':
    'Vérifie ta connexion à Internet, ou télécharge la nouvelle version sur son site.',
  'Open Its Site': 'Ouvrir son site',

  // Problems
  OK: 'OK',
  'The game': 'Le jeu',
  '{0} stopped unexpectedly.': '{0} s’est arrêté de façon inattendue.',
  '{0} could not be installed.': '{0} n’a pas pu être installé.',
  'Check your internet connection.': 'Vérifie ta connexion à Internet.',
  'The game could not start: {0}': 'Le jeu n’a pas pu démarrer : {0}',
  'No games found there. Mako reads .iso, .gcm and .rvz files. A Wii disc may need to be converted first: see how to install Mako, on its site.':
    'Aucun jeu trouvé dans ce dossier. Mako lit les fichiers .iso, .gcm et .rvz. Un disque Wii doit parfois être converti d’abord : le guide d’installation, sur le site de Mako, explique comment.',

  // Without the app
  demonstration: 'démonstration',
  Demonstration: 'Démonstration',
  'Mako for Mac finds the games on your computer. This page only shows its menu.':
    'Mako trouve les jeux de ton ordinateur. Cette page montre seulement son menu.',
};

export const languages = ['Automatic', 'English', 'Français']; // Automatic: the system's, or English
let words = {};

export function speak(language) {
  const inFrench = language === 'Français' || (language !== 'English' && navigator.language.startsWith('fr'));
  words = inFrench ? french : {};
  document.documentElement.lang = inFrench ? 'fr' : 'en';
}

export const t = (text, ...values) => (words[text] ?? text).replace(/\{(\d)\}/g, (_, i) => values[i]);
