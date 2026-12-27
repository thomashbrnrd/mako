// Tries Mako on a fresh Windows, as a new player would: installs a game and plays it, with a PS4 controller (virtual, by ViGEm;
// Windows Server has no driver for an Xbox one) and a tiny disc of ours that only shows a triangle (tests/demo_disc.py).
// node try.mjs <folder with Mako.exe> <folder for the pictures> <disc>
import { execFileSync, spawn } from 'node:child_process';
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { cp } from 'node:fs/promises';
import { join } from 'node:path';

const [mako, pictures, disc] = process.argv.slice(2);
const { APPDATA, USERPROFILE } = process.env;
const wait = ms => new Promise(done => setTimeout(done, ms));
const powershell = code => execFileSync('powershell', ['-NoProfile', '-Command', code], { encoding: 'utf8' }).trim();
let failed = false;
function check(what, ok, details = '') {
  console.log(ok ? 'ok  ' : 'FAIL', what, details);
  failed ||= !ok;
}
async function until(what, seconds, test) {
  for (let i = 0; i < seconds * 4; i++) {
    const value = await test();
    if (value) {
      check(what, true, `(${i / 4} s)`);
      return value;
    }
    await wait(250);
  }
  check(what, false);
}
const running = name => powershell(`(Get-Process ${name} -ErrorAction SilentlyContinue | Select -First 1).Id`);
const front = () =>
  powershell(`Add-Type -Name W -Namespace N -MemberDefinition '[DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr w, out uint p);'
    $p = 0; [void][N.W]::GetWindowThreadProcessId([N.W]::GetForegroundWindow(), [ref]$p); (Get-Process -Id $p).ProcessName`);
const picture = (
  name,
  bright = 0.5, // returns how many points are
) =>
  powershell(`Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    $r = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $b = New-Object System.Drawing.Bitmap $r.Width, $r.Height
    [System.Drawing.Graphics]::FromImage($b).CopyFromScreen($r.Location, [System.Drawing.Point]::Empty, $r.Size); $b.Save('${join(pictures, name)}.png')
    $lit = 0; for ($x = 0; $x -lt $r.Width; $x += 8) { for ($y = 0; $y -lt $r.Height; $y += 8) { if ($b.GetPixel($x, $y).GetBrightness() -gt ${bright}) { $lit++ } } }; $lit`);

mkdirSync(pictures, { recursive: true });
const games = join(USERPROFILE, 'Mes jeux d’été');
mkdirSync(games, { recursive: true });
await cp(disc, join(games, 'Disque d’essai é.iso'));
mkdirSync(join(APPDATA, 'Mako'), { recursive: true });
writeFileSync(join(APPDATA, 'Mako', 'settings.txt'), `folder ${games}\n`);

// The page is driven through its debugging port. An administrator's app takes this setting only from here.
powershell(`$key = 'HKLM:\\Software\\Policies\\Microsoft\\Edge\\WebView2\\AdditionalBrowserArguments'
  [void](New-Item $key -Force); Set-ItemProperty $key 'Mako.exe' '--remote-debugging-port=9222 --remote-allow-origins=*'`);
const app = spawn(join(mako, 'Mako.exe'));
app.on('exit', code => console.log('Mako left with', code));
// The way to run code in the page
async function connect(what) {
  const target = await until(what, 40, async () => {
    const list = await fetch('http://127.0.0.1:9222/json').then(
      r => r.json(),
      () => [],
    );
    return list.find(t => t.url.startsWith('https://mako.localhost'));
  });
  if (!target) {
    picture('0-no-page');
    console.log(powershell(`Get-CimInstance Win32_Process -Filter "Name='msedgewebview2.exe'" | % CommandLine`).slice(0, 3000));
    process.exit(1);
  }
  const socket = new WebSocket(target.webSocketDebuggerUrl);
  await new Promise(done => socket.addEventListener('open', done));
  let last = 0;
  return code =>
    new Promise(done => {
      const id = ++last;
      socket.addEventListener('message', function heard(event) {
        const answer = JSON.parse(event.data);
        if (answer.id !== id) return;
        socket.removeEventListener('message', heard);
        done(answer.result?.result?.value ?? answer.result?.exceptionDetails?.text);
      });
      socket.send(JSON.stringify({ id, method: 'Runtime.evaluate', params: { expression: code, returnByValue: true } }));
    });
}
let page = await connect('the page opens');
const press = key => page(`dispatchEvent(new KeyboardEvent('keydown', { key: '${key}' }))`);

await until(
  'the disc is found, accents included',
  15,
  async () => (await page(`document.querySelector('.tile[data-id]')?.dataset.id`)) === 'DEME01',
);
check('the page has the focus', await page('document.hasFocus()'));
picture('1-menu');
await page('window.kept = true');
powershell(`Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.SendKeys]::SendWait('{F5}')`);
await wait(1500);
check('F5 does not reload it', (await page('window.kept')) === true);
const second = spawn(join(mako, 'Mako.exe'));
await until('opened twice, the second one leaves', 10, () => second.exitCode !== null);
check('and the first one is in front', front() === 'Mako' && app.exitCode === null, front());
const pad = spawn('python', [join(import.meta.dirname, 'pad.py')], { stdio: ['pipe', 'inherit', 'inherit'] });
const hold = async (time, ...buttons) => {
  pad.stdin.write(buttons.map(b => `down ${b}\n`).join(''));
  await wait(time);
  pad.stdin.write(buttons.map(b => `up ${b}\n`).join(''));
  await wait(300);
};
await until('the controller is seen', 20, async () => (await page(`document.querySelector('#controllers-button b').textContent`)) === '1');
await wait(1000);
await hold(150, 'CROSS');
await wait(800);
picture('2-game');
check('its bottom button opens a game', await page(`!document.querySelector('#game').hidden`));
const label = () => page(`document.querySelector('#game .choice[autofocus]')?.textContent`);
check('to install first', (await label()) === 'Install', await label());
await hold(150, 'CROSS');
let said;
const installed = await until('it is installed', 120, async () => {
  const text = `${await label()} ${await page("document.querySelector('progress')?.value")}`;
  if (text !== said) console.log('    ', text);
  said = text;
  return text.startsWith('Start');
});
picture('3-installed');
if (!installed) {
  console.log(await page(`document.querySelector('#problem').innerText`));
  console.log(readdirSync(join(APPDATA, 'Mako'), { recursive: true }).slice(0, 60).join('\n'));
  process.exit(1);
}
check('nothing is left behind', !existsSync(join(APPDATA, 'Mako', 'Installing')));
const made = readdirSync(join(APPDATA, 'Mako', 'Installed')).join(' ');
check('under the version of the engine', /^DEME01-[0-9a-f]{16}\.dll$/.test(made), made);
await hold(150, 'CROSS');
await until('the game starts', 20, () => running('game'));
const stage = () => page('document.body.dataset.stage');
check('behind its picture', (await stage()) === 'loading', await stage());
picture('4-curtain');
await until('then the picture leaves', 20, async () => (await stage()) === 'playing');
await wait(9000);
const colour = Number(picture('5-playing', 0.25));
check('the game is on the screen', colour > 6000, `${colour} points`);
check('it is in front', front() === 'game', front());
console.log(powershell(`(Get-CimInstance Win32_Process -Filter "Name='game.exe'").CommandLine`));

// The HOME menu
const work = () => Number(powershell(`(Get-Process game).TotalProcessorTime.TotalMilliseconds`));
const works = async () => {
  const before = work();
  await wait(1500);
  return work() - before;
};
await hold(1300, 'SHARE', 'OPTIONS');
await until('held, the two middle buttons bring the menu to the front', 5, () => front() === 'Mako');
await wait(1000);
const lit = Number(picture('6-home')),
  dim = Number(picture('6-home', 0.08));
check('and it can be seen', lit > 20 && lit < 3000, `${lit} bright points`);
check('with the game behind it', dim > 6000, `${dim} dim ones`);
let done = await works();
check('the game is frozen', done === 0, `${done} ms of work`);
await hold(150, 'CIRCLE');
await until('back to the game', 5, () => front() === 'game');
done = await works();
check('it goes on', done > 0, `${done} ms of work`);
picture('7-resumed');
await hold(1300, 'PS');
await until('so does the PS button', 5, () => front() === 'Mako');
await wait(1000);
await hold(150, 'DPAD_SOUTH');
check('Quit Game is chosen', (await page('document.activeElement.textContent')) === 'Quit Game');
await hold(150, 'CROSS');
const asked = Date.now();
check('behind its picture again', ['closing', undefined].includes(await stage()));
await until('the game leaves when asked', 20, () => !running('game'));
check('by itself, before Mako loses patience', Date.now() - asked < 9500, `${Date.now() - asked} ms`);
await until('the menu is back in front', 5, () => front() === 'Mako');
check('no error is shown', await page(`document.querySelector('#problem').hidden && document.querySelector('#running').hidden`));
picture('8-back');
await press('Escape');
await wait(600);
await page(`document.querySelector('#settings-button').click()`);
await wait(500);
await page(`[...document.querySelectorAll('.setting')].find((tile) => tile.textContent.includes('Full Screen')).click()`);
await wait(1500);
picture('9-window');
check('full screen is off', readFileSync(join(APPDATA, 'Mako', 'settings.txt'), 'utf8').includes('fullscreen Off'));
await page(`window.chrome.webview.postMessage('add-folder')`);
await wait(4000);
picture('10-add-folder');
await page(`window.chrome.webview.postMessage('quit')`);
await until('Mako quits', 10, () => app.exitCode !== null);
check('without an error', app.exitCode === 0, app.exitCode);

// An older Mako, in a folder of its own, becomes the one that players download today.
const older = join(USERPROFILE, 'Mako d’été', 'Mako');
await cp(mako, older, { recursive: true });
const program = join(older, 'Mako.exe');
const before = readFileSync(program);
spawn(program, { env: { ...process.env, MAKO_PRETEND: '0.0.1' } });
page = await connect('the older one opens');
await until('it sees the new version', 15, () => page(`!document.querySelector('#update-button').hidden`));
const first = running('Mako');
await page(`document.querySelector('#update-button').click()`);
await wait(800);
picture('11-update');
await page(`document.activeElement.click()`);
await until('Mako starts again', 40, () => ![first, ''].includes(running('Mako')));
check('it is the new one', !readFileSync(program).equals(before));
check('and all of it is there', existsSync(join(older, 'web', 'app.js')) && !existsSync(join(older, 'Mako.part')));
page = await connect('its page opens');
await wait(1500);
picture('12-updated');
pad.kill();
process.exit(failed ? 1 : 0);
