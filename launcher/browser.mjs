// Opens the page of the menus in a Chrome that nobody sees, for pictures.mjs.
import { spawn } from 'node:child_process';
import { mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { dress } from './covers.mjs';

const chrome = process.env.CHROME ?? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
export const page = new URL('web/index.html', import.meta.url).href;
export const images = new URL('../docs/images/', import.meta.url);
export const wait = ms => new Promise(done => setTimeout(done, ms));
export const controllers = [
  { name: 'PS5 Controller', battery: 90 },
  { name: 'Xbox Wireless Controller', battery: 60 },
  { name: 'Nintendo Switch Pro Controller', battery: 40 },
];
// A controller plugged into this computer would move in the menus.
const alone = `navigator.getGamepads = () => []; addEventListener('gamepadconnected', event => event.stopImmediatePropagation());`;
const evening = `{ const Real = Date; Date = class extends Real { constructor(...a) { super(...(a.length ? a : [2026, 11, 26, 19])); } }; }`;

/// `before` runs in the page before its own code.
export async function openBrowser(deviceScaleFactor, before = '') {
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
  await send('Emulation.setDeviceMetricsOverride', { width: 1024, height: 640, deviceScaleFactor, mobile: false });
  await send('Emulation.setFocusEmulationEnabled', { enabled: true });
  await send('Page.addScriptToEvaluateOnNewDocument', { source: alone + evening + dress + before });
  const close = async () => {
    browser.kill();
    await new Promise(done => browser.on('exit', done));
    rmSync(profile, { recursive: true, maxRetries: 5 });
  };
  return { send, run, close };
}
