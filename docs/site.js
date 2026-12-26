const root = document.documentElement;
const system = matchMedia('(prefers-color-scheme: dark)');
const isDark = () => (root.dataset.theme ? root.dataset.theme === 'dark' : system.matches);
function choose(theme) {
  root.dataset.theme = theme;
  for (const picture of document.querySelectorAll('picture source')) picture.media = isDark() ? 'all' : 'not all';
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
