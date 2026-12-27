const root = document.documentElement;
const system = matchMedia('(prefers-color-scheme: dark)');
const isDark = () => (root.dataset.theme ? root.dataset.theme === 'dark' : system.matches);
function choose(theme) {
  root.dataset.theme = theme;
  for (const source of document.querySelectorAll('source[srcset*=dark]')) {
    source.dataset.media ??= source.media;
    source.media = source.dataset.media.replace('(prefers-color-scheme: dark)', isDark() ? '(min-width: 0)' : '(max-width: 0)');
  }
}
const saved = localStorage.getItem('theme');
if (saved) choose(saved);
document.getElementById('theme').onclick = () => {
  choose(isDark() ? 'light' : 'dark');
  localStorage.setItem('theme', root.dataset.theme);
};

function el(tag, props = {}, ...children) {
  const e = Object.assign(document.createElement(tag), props);
  e.append(...children);
  return e;
}
const num = (v, digits = 1) => v.toFixed(digits);

// The last scene is the heaviest; without a speed limit both reach the display's.
function heaviest(game) {
  return Object.entries(game.speed?.values ?? {}).filter(([scene]) => scene !== 'unlimited').at(-1);
}

// A tooltip that a finger or the keyboard opens too
function tip(e, text) {
  e.dataset.tip = text;
  e.tabIndex = 0;
  return e;
}
