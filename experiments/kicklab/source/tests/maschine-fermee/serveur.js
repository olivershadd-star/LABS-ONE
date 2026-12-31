// SPDX-License-Identifier: AGPL-3.0-or-later
// Runs the real program behind a closed Maschine+: its two framebuffers, its
// USB reports and its lights. Nothing else reaches the program.
// node serveur.js PROGRAMME DOSSIER [port] ; ECRANS=dual|memes-noms|simple
const {spawn, execSync} = require('child_process');
const fs = require('fs'), http = require('http'), path = require('path');
const [program, work, port = '8765'] = process.argv.slice(2);
const layout = process.env.ECRANS || 'dual', here = __dirname;
fs.mkdirSync(work + '/sys', {recursive: true});
const wide = layout === 'simple';
const count = wide ? 1 : 2;
for (let i = 0; i < count; i++) {
  // What an undrawn display keeps: the last picture of the software of NI.
  const w = wide ? 960 : 480, old = Buffer.alloc(w * 272 * 4);
  for (let y = 0; y < 272; y++) for (let x = 0; x < w; x++) old.writeUInt32LE(y < 24 ? 0x20222c : y < 40 ? 0x707888 : 0x4a5068, (y * w + x) * 4);
  fs.writeFileSync(`${work}/fb${i}`, old);
  fs.mkdirSync(`${work}/sys/graphics/fb${i}`, {recursive: true});
  const name = wide || layout === 'memes-noms' ? 'ni_mh1071_displ' : i ? 'ni_mh1071_dsp_r' : 'ni_mh1071_dsp_l';
  fs.writeFileSync(`${work}/sys/graphics/fb${i}/name`, name + '\n');
}
execSync(`gcc -shared -fPIC -o ${work}/ecrans.so ${here}/ecrans.c -ldl`);
const panel = work + '/surface';
fs.rmSync(panel, {force: true}); fs.rmSync(panel + '.out', {force: true});
execSync('mkfifo ' + panel);
const inside = `mount --bind ${work}/sys /sys/class && ` +
  [...Array(count).keys()].map(i => `touch /dev/fb${i} && mount --bind ${work}/fb${i} /dev/fb${i}`).join(' && ') +
  ` && LD_PRELOAD=${work}/ecrans.so exec ${program} --maschine-plus --panel-file ${panel}`;
const child = spawn('unshare', ['-m', 'sh', '-c', inside], {stdio: ['ignore', fs.openSync(work + '/journal', 'w'), fs.openSync(work + '/journal', 'a')],
  env: {...process.env, LABS_HOME: work + '/home', LABS_AUDIO: process.env.LABS_AUDIO || 'raw:' + work + '/son.raw'}});
child.on('exit', code => { console.log('programme fini', code); process.exit(code ? 1 : 0); });
const fifo = fs.openSync(panel, 'w');
const down = new Set(), knobs = Array(8).fill(500); let encoder = 0, strip = 0;
const line = bytes => fs.writeSync(fifo, bytes.map(b => b.toString(16).padStart(2, '0')).join(' ') + '\n');
const report = () => {
  const d = Array(41).fill(0);
  for (const b of down) d[b >> 3] |= 1 << (b & 7);
  d[10] = encoder & 15;
  knobs.forEach((k, i) => { d[11 + 2 * i] = k & 255; d[12 + 2 * i] = k >> 8; });
  d[29] = strip & 255; d[30] = strip >> 8;
  line([1, ...d]);
};
report();
const leds = Array(103).fill(0);
function lights() {
  let text = ''; try { text = fs.readFileSync(panel + '.out', 'utf8'); } catch {}
  for (const row of text.split('\n').slice(-60)) {
    const b = row.trim().split(' ').map(v => parseInt(v, 16));
    if (b[0] === 0x80) b.slice(1, 63).forEach((v, i) => leds[i] = v);
    if (b[0] === 0x81) b.slice(1).forEach((v, i) => leds[62 + i] = v);
  }
  return leds;
}
http.createServer((q, r) => {
  const u = new URL(q.url, 'http://x'), a = u.searchParams, n = k => +a.get(k);
  if (u.pathname === '/') return r.end(fs.readFileSync(here + '/maschine.html'));
  if (u.pathname.startsWith('/screen')) {
    const i = +u.pathname.slice(7);
    if (!wide) return r.end(fs.readFileSync(`${work}/fb${i}`));
    const all = fs.readFileSync(`${work}/fb0`), rows = [];
    for (let y = 0; y < 272; y++) rows.push(all.subarray((y * 960 + i * 480) * 4, (y * 960 + i * 480 + 480) * 4));
    return r.end(Buffer.concat(rows));
  }
  if (u.pathname === '/leds') return r.end(JSON.stringify(lights()));
  if (u.pathname === '/do') {
    if (a.has('button')) { n('down') ? down.add(n('button')) : down.delete(n('button')); report(); }
    else if (a.has('touch')) { n('down') ? down.add(79 - n('touch')) : down.delete(79 - n('touch')); report(); }
    else if (a.has('knob')) { const i = n('knob'); knobs[i] = (knobs[i] + n('by') + 1000) % 1000; report(); }
    else if (a.has('turn')) { encoder = (encoder + n('turn') + 16) % 16; report(); }
    else if (a.has('strip')) { strip = n('strip'); report(); }
    else if (a.has('pad')) { const i = n('pad'); if (n('down')) { if (i) line([2, i, 0, 0, 0, 0, 0]); line([2, i, 0x1b, 0xb8, 0, 0, 0]); } else line([2, i, 0x20, 0, 0, 0, 0]); }
    return r.end('ok');
  }
  r.statusCode = 404; r.end();
}).listen(+port, '127.0.0.1', () => console.log('prête'));
process.on('SIGTERM', () => { child.kill(); process.exit(0); });
