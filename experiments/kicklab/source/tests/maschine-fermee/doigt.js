// SPDX-License-Identifier: AGPL-3.0-or-later
// A finger on the closed Maschine+: clicks with the mouse, by the printed name.
const {spawn} = require('child_process');
const {chromium} = require('playwright');
exports.open = async (program, work, port = 8765, env = {}) => {
  const server = spawn('node', [__dirname + '/serveur.js', program, work, String(port)], {env: {...process.env, ...env}, stdio: ['ignore', 'pipe', 'inherit']});
  await new Promise((ok, no) => { server.stdout.on('data', d => String(d).includes('prête') && ok()); server.on('exit', () => no(new Error('le programme ne démarre pas'))); });
  const browser = await chromium.launch(), page = await browser.newPage({viewport: {width: 1300, height: 1130}});
  await page.goto(`http://127.0.0.1:${port}/`);
  const at = name => page.locator(name[0] === 'K' && name.length === 2 ? `[data-knob="${name[1] - 1}"]` : `[data-n="${name}"]`);
  const wait = ms => page.waitForTimeout(ms);
  const hold = async name => { await at(name).hover(); await page.mouse.down(); await wait(60); };
  const free = async () => { await page.mouse.up(); await wait(60); };
  const api = {
    page, wait,
    tap: async (name, after = 160) => { await hold(name); await free(); await wait(after); },
    // Two fingers: the first one stays down.
    with: async (first, name) => { const n = await at(first).evaluate(e => { e.dispatchEvent(new MouseEvent('mousedown')); }); await wait(80); await api.tap(name); await at(first).evaluate(e => e.dispatchEvent(new MouseEvent('mouseup'))); await wait(120); },
    press: async name => { await at(name).evaluate(e => e.dispatchEvent(new MouseEvent('mousedown'))); await wait(150); },
    release: async name => { await at(name).evaluate(e => e.dispatchEvent(new MouseEvent('mouseup'))); await wait(150); },
    turn: async (name, steps) => { await at(name).hover(); for (let i = 0; i < Math.abs(steps); i++) { await page.mouse.wheel(0, steps > 0 ? -100 : 100); await wait(25); } await wait(160); },
    photo: async file => { await wait(200); await page.screenshot({path: file}); },
    screens: async () => page.evaluate(() => [...document.querySelectorAll('canvas')].map(c => c.toDataURL())),
    close: async () => { await browser.close(); server.kill(); },
  };
  await wait(1200);
  return api;
};
