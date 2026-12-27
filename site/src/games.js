// The games and their figures, all from docs/games.json, which the measuring tools write.
import data from '../../docs/games.json';

export const STATES = ['Perfect', 'Playable', 'In game', 'Menus', 'Does not start'];
// GameTDB's covers are linked, not copied.
export const coverOf = (id, kind = 'cover') => `https://art.gametdb.com/wii/${kind}/${id[3] === 'E' ? 'US' : 'EN'}/${id}.png`;
export const mean = values => values.reduce((sum, v) => sum + v, 0) / values.length;
const slug = name => name.toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '');

// From Dolphin to Mako: 0.6 is shown as −40%
export const change = ratio => {
  const percent = Math.round(100 * (ratio - 1));
  return `${percent > 0 ? '+' : percent < 0 ? '−' : ''}${Math.abs(percent)}%`;
};

export const games = Object.entries(data)
  .map(([id, game]) => {
    // The last scene is the heaviest; without a speed limit both reach the display's.
    const scene = Object.entries(game.speed?.values ?? {}).filter(([name]) => name !== 'unlimited').at(-1)?.[1];
    const ratio = key => scene && scene.ours[key] / scene.dolphin[key];
    return {
      ...game,
      id,
      slug: slug(game.name),
      energy: ratio('cpu_mj_per_frame'),
      instructions: ratio('instructions_per_frame'),
      match: game.image && mean(Object.values(game.image.values).map(screen => screen.match)),
    };
  })
  .sort((a, b) => STATES.indexOf(a.state) - STATES.indexOf(b.state) || a.name.localeCompare(b.name));

export const playable = games.filter(game => ['Perfect', 'Playable'].includes(game.state));
export const average = key => mean(games.map(game => game[key]).filter(value => value !== undefined));
export const measured = key => games.filter(game => game[key] !== undefined).length;
