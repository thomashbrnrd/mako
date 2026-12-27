// Takes the site's pictures of the menus, light and dark, with the made-up games of the page: docs/images/mako-*.
// node launcher/pictures.mjs   (needs Google Chrome; to run again when the menus change)
import { execFileSync, spawn } from 'node:child_process';
import { mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const chrome = process.env.CHROME ?? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const page = new URL('web/index.html', import.meta.url).href;
const images = new URL('../docs/images/', import.meta.url);
const wait = ms => new Promise(done => setTimeout(done, ms));

// Each menu, from the page just opened
const click = (inside, text) => `[...document.querySelectorAll('${inside} button')].find(b => b.textContent.startsWith('${text}')).click()`;
const pictures = {
  'mako-menu.png': '',
  'mako-install.webp': `${click('#menu', 'Cloud Racers')}; receive({ installs: { CloudRacers: 64 } })`,
  // In the app, the paused game is behind.
  'mako-home.webp': `receive({ playing: 'AzureKingdom', stage: 'paused' }); document.body.style.background = 'linear-gradient(#d9809c, #7a3049)'`,
  'mako-controllers.webp': `document.querySelector('#controllers-button').click()`,
  'mako-settings.webp': `document.querySelector('#settings-button').click()`,
};
const evening = `{ const Real = Date; Date = class extends Real { constructor(...a) { super(...(a.length ? a : [2026, 11, 26, 19])); } }; }`;
const version = execFileSync('git', ['describe', '--tags', '--abbrev=0', '--match', 'v[0-9]*'], { encoding: 'utf8' }).trim().slice(1);
const player = (name, battery) => ({ name, battery });
const controllers = [player('PS5 Controller', 90), player('Xbox Wireless Controller', 60), player('Nintendo Switch Pro Controller', 40)];

const profile = mkdtempSync(join(tmpdir(), 'mako-pictures-'));
const browser = spawn(chrome, [
  '--headless',
  '--remote-debugging-port=0',
  '--allow-file-access-from-files',
  '--mute-audio',
  `--user-data-dir=${profile}`,
]);
const port = await new Promise(done => {
  browser.stderr.on('data', text => {
    const found = /127\.0\.0\.1:(\d+)/.exec(text);
    if (found) done(found[1]);
  });
});
const tab = await (await fetch(`http://127.0.0.1:${port}/json/new`, { method: 'PUT' })).json();
const socket = new WebSocket(tab.webSocketDebuggerUrl);
await new Promise(done => socket.addEventListener('open', done));
const answers = new Map();
socket.addEventListener('message', ({ data }) => {
  const { id, result, error } = JSON.parse(data);
  answers.get(id)?.(result ?? Promise.reject(new Error(error.message)));
});
let last = 0;
const send = (method, params) =>
  new Promise(done => {
    answers.set(++last, done);
    socket.send(JSON.stringify({ id: last, method, params }));
  });
async function run(expression) {
  const { exceptionDetails } = await send('Runtime.evaluate', { expression });
  if (exceptionDetails) throw new Error(exceptionDetails.exception.description);
}

await send('Page.enable');
await send('Emulation.setDeviceMetricsOverride', { width: 1024, height: 640, deviceScaleFactor: 2, mobile: false });
await send('Emulation.setFocusEmulationEnabled', { enabled: true });
await send('Page.addScriptToEvaluateOnNewDocument', { source: evening });
for (const appearance of ['Light', 'Dark']) {
  for (const [name, menu] of Object.entries(pictures)) {
    await send('Page.navigate', { url: page });
    await wait(1000);
    const settings = { version, folders: 'Games', appearance };
    await run(`receive(${JSON.stringify({ settings, controllers })}); ${menu}`);
    await wait(1200);
    const format = name.split('.')[1];
    const { data } = await send('Page.captureScreenshot', { format, ...(format === 'webp' && { quality: 85 }) });
    writeFileSync(new URL(appearance === 'Dark' ? name.replace('.', '-dark.') : name, images), Buffer.from(data, 'base64'));
  }
}
browser.kill();
await new Promise(done => browser.on('exit', done));
rmSync(profile, { recursive: true, maxRetries: 5 });
