// Films the menus for the site, with the made-up games of the page: a game is installed, played, paused and left.
// node launcher/video.mjs   (needs Google Chrome, and Python with Pillow): docs/images/mako-video*.webp, which GitHub's README plays too
import { execFileSync } from 'node:child_process';
import { mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { controllers, images, openBrowser, page, wait } from './browser.mjs';

const frame = 1000 / 30; // milliseconds

// The page's time is ours: each picture is taken one frame after the last, however long it takes.
function ownClock() {
  let now = 0;
  const timers = new Map();
  let last = 0;
  const add = (every, run, ms = 0) => {
    timers.set(++last, { run, at: now + ms, every: every && ms });
    return last;
  };
  window.setTimeout = (...a) => add(false, ...a);
  window.setInterval = (...a) => add(true, ...a);
  window.clearTimeout = window.clearInterval = id => timers.delete(id);
  const seen = new Map();
  window.advance = (ms, faster = 1) => {
    now += ms * faster;
    for (const [id, timer] of timers) {
      while (timers.has(id) && timer.at <= now) {
        if (timer.every) timer.at += timer.every;
        else timers.delete(id);
        timer.run();
      }
    }
    for (const animation of document.getAnimations()) {
      const time = seen.has(animation) ? seen.get(animation) + ms : 0;
      seen.set(animation, time);
      animation.pause();
      if (time >= animation.effect.getComputedTiming().endTime) animation.finish();
      else animation.currentTime = time;
    }
  };
}

// Cloud Racers, the made-up game: paper planes above the clouds
function madeUpGame() {
  const canvas = Object.assign(document.createElement('canvas'), { width: 1280, height: 800, hidden: true });
  canvas.style = 'position: fixed; inset: 0; width: 100%; height: 100%';
  document.body.prepend(canvas);
  const c = canvas.getContext('2d');
  const sky = c.createLinearGradient(0, 0, 0, 800);
  for (const [at, colour] of [
    [0, '#38306e'],
    [0.5, '#8a62a8'],
    [0.8, '#f0a08c'],
    [1, '#ffd9a0'],
  ])
    sky.addColorStop(at, colour);
  const disc = (x, y, r) => {
    c.beginPath();
    c.arc(x, y, r, 0, 7);
    c.fill();
  };
  const plane = (x, y, size, tilt, colour, shade) => {
    c.save();
    c.translate(x, y);
    c.rotate(tilt);
    c.scale(size, size);
    for (const [fill, points] of [
      [
        shade,
        [
          [60, 0],
          [-40, 8],
          [-28, 26],
        ],
      ],
      [
        colour,
        [
          [60, 0],
          [-48, -30],
          [-40, 8],
        ],
      ],
    ]) {
      c.fillStyle = fill;
      c.beginPath();
      for (const point of points) c.lineTo(...point);
      c.fill();
    }
    c.restore();
  };
  window.drawGame = t => {
    canvas.hidden = false;
    c.fillStyle = sky;
    c.fillRect(0, 0, 1280, 800);
    c.fillStyle = '#fff0c8';
    disc(930, 470, 74);
    // three layers of clouds, the nearest the fastest
    for (const [layer, colour] of ['#c98bb0', '#e9b3bd', '#fff1ea'].entries()) {
      c.fillStyle = colour;
      const y = 600 + layer * 75,
        speed = 90 * 2.2 ** layer,
        gap = 210 + layer * 40;
      for (let i = 0; i < 9; i++) {
        const x = ((((i * gap - t * speed) % (9 * gap)) + 9 * gap) % (9 * gap)) - 200;
        for (const [dx, dy, r] of [
          [-70, 22, 52],
          [0, 0, 74 + ((i * 37) % 26)],
          [78, 20, 58],
        ])
          disc(x + dx, y + dy, r);
      }
      c.fillRect(0, y + 30, 1280, 800);
    }
    // the rings of the race
    c.lineWidth = 12;
    for (let i = 0; i < 4; i++) {
      const x = ((((i * 520 - t * 430) % 2080) + 2080) % 2080) - 200;
      c.strokeStyle = '#ffe27a';
      c.beginPath();
      c.ellipse(x, 330 + Math.sin(i * 2.4) * 70, 30, 84, 0, 0, 7);
      c.stroke();
    }
    for (const [x, y, size, phase, colour, shade] of [
      [820, 230, 0.8, 1, '#8fe0c0', '#4fa488'],
      [250, 430, 0.95, 4, '#ffb3a0', '#cc6f62'],
      [540, 330, 1.35, 0, '#ffffff', '#b9c6e6'],
    ]) {
      const wave = t * 1.9 + phase;
      const at = [x + Math.sin(wave * 0.6) * 60, y + Math.sin(wave) * 55];
      for (let k = 1; k < 26; k++) {
        c.fillStyle = `rgb(255 255 255 / ${0.32 * (1 - k / 26)})`;
        disc(at[0] - 45 * size - k * 11, y + Math.sin(wave - k * 0.05) * 55, 5 * size * (1 - k / 30));
      }
      plane(...at, size, Math.cos(wave) * 0.22, colour, shade);
    }
    c.fillStyle = '#fff';
    c.font = '800 64px system-ui';
    c.fillText('2nd', 56, 104);
    c.font = '700 34px system-ui';
    c.fillText('Lap 1 / 3', 1070, 96);
  };
}

const press = key => `dispatchEvent(new KeyboardEvent('keydown', { key: '${key}' }))`;
const fade = (from, to, ms) =>
  `for (const id of ['game', 'running']) document.getElementById(id).animate({ opacity: [${from}, ${to}] }, { duration: ${ms}, fill: 'forwards' });`;
// What happens, and at which second. The page alone only plays a game as a paused one: the app's messages are sent here.
const story = [
  [0.7, press('ArrowDown')],
  [1.1, press('ArrowRight')],
  [1.5, press('ArrowRight')],
  [1.9, press('ArrowUp')],
  [2.7, press('Enter')],
  [4, press('Enter')], // Install
  [7.3, `${press('Enter')}; receive({ stage: 'loading' })`], // Start
  [9, `receive({ stage: 'playing' }); ${fade(1, 0, 500)}`],
  [12.6, `receive({ stage: 'paused' }); ${fade(0, 1, 250)}`],
  [13.8, press('ArrowRight')],
  [14.7, `receive({ stage: 'closing' }); ${fade(0, 1, 350)}`],
  [15.8, `receive({ playing: null }); document.querySelector('canvas').hidden = true`],
  [16.7, press('Escape')],
  [17.5, press('ArrowLeft')],
  [17.9, press('ArrowLeft')],
];
const end = 18.8;
const paused = [12.6, 14.7];

const joinFrames = `
import sys
from pathlib import Path
from PIL import Image
first, *others = [Image.open(p).convert("RGB") for p in sorted(Path(sys.argv[1]).glob("*.png"))]
durations = [round((i + 1) * 100 / 3) - round(i * 100 / 3) for i in range(len(others) + 1)]
first.save(sys.argv[2], save_all=True, append_images=others, duration=durations, loop=0, quality=60, method=4)`;

async function film(appearance, name) {
  const folder = mkdtempSync(join(tmpdir(), 'mako-video-'));
  const ahead = [...story];
  const { send, run, close } = await openBrowser(1, `(${ownClock})();`);
  await send('Page.navigate', { url: page });
  await wait(1000);
  await run(`(${madeUpGame})(); receive(${JSON.stringify({ settings: { version: '', folders: '', appearance }, controllers })})`);
  for (let i = 0; i < 30; i++) await run(`advance(${frame})`); // settled
  let playedFor = 0;
  for (let i = 0; i * frame < end * 1000; i++) {
    const now = (i * frame) / 1000;
    while (ahead[0]?.[0] <= now) await run(ahead.shift()[1]);
    if (now >= 8.8 && now < 15.8) {
      if (now < paused[0] || now > paused[1]) playedFor += frame / 1000;
      await run(`drawGame(${playedFor})`);
    }
    const installing = now > 4 && now < 7;
    await run(`advance(${frame}, ${installing ? 2 : 1})`);
    await wait(5);
    const { data } = await send('Page.captureScreenshot', { format: 'png' });
    writeFileSync(join(folder, `${String(i).padStart(4, '0')}.png`), Buffer.from(data, 'base64'));
  }
  await close();
  execFileSync('python3', ['-c', joinFrames, folder, fileURLToPath(new URL(name, images))]);
  rmSync(folder, { recursive: true });
}
await film('Light', 'mako-video.webp');
await film('Dark', 'mako-video-dark.webp');
