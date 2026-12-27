// Takes the pictures of the menus for the site and the README, light and dark, with the made-up games of the page: docs/images/mako-*.
// node launcher/pictures.mjs   (needs Google Chrome; to run again when the menus change)
import { execFileSync } from 'node:child_process';
import { writeFileSync } from 'node:fs';
import { controllers, images, openBrowser, page, wait } from './browser.mjs';

// Each menu, from the page just opened
const click = (inside, text) => `[...document.querySelectorAll('${inside} button')].find(b => b.textContent.startsWith('${text}')).click()`;
const pictures = {
  'mako-menu.png': '',
  'mako-install.webp': `${click('#menu', 'Cloud Racers')}; receive({ installs: { CloudRacers: 64 } })`,
  // In the app, the paused game is behind.
  'mako-home.webp': `receive({ playing: 'AzureKingdom', stage: 'paused' }); document.body.style.background = document.querySelector('.picture').style.background`,
  'mako-controllers.webp': `document.querySelector('#controllers-button').click()`,
  'mako-settings.webp': `document.querySelector('#settings-button').click()`,
};
const version = execFileSync('git', ['describe', '--tags', '--abbrev=0', '--match', 'v[0-9]*'], { encoding: 'utf8' }).trim().slice(1);

const { send, run, close } = await openBrowser(2);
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
await close();
