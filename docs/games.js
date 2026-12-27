// What games.html and game.html share. The figures are those of games.json, which the measuring tools write.
const loadGames = fetch('games.json').then(r => r.json());

function cover(id) {  // linked, not copied; a plain tile when it cannot be loaded
  const region = id[3] === 'E' ? 'US' : 'EN';
  const img = el('img', {src: `https://art.gametdb.com/wii/cover/${region}/${id}.png`, alt: '', loading: 'lazy', width: 160, height: 224});
  img.onerror = () => img.remove();
  return el('span', {className: 'cover'}, img);
}

const mean = values => values.reduce((sum, v) => sum + v, 0) / values.length;
const meanMatch = image => mean(Object.values(image.values).map(x => x.match));

// From Dolphin to Mako, coloured where Mako does better
function difference(ratio, moreIsBetter = false) {
  const change = Math.round(100 * (ratio - 1));  // as in tools/readme.py
  const ahead = moreIsBetter ? change > 0 : change < 0;
  return el('b', {className: ahead ? 'ahead' : '', textContent: `${change > 0 ? '+' : change < 0 ? '−' : ''}${Math.abs(change)}%`});
}
