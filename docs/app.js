/* 画面の中の「時間分割処理」。main.c と同じ決まりで動く */
{
const $ = id => document.getElementById(id);
let clock = 0, down = false, led = 0, spk = 0, hist = 0, left = 100, slow = 1, ac;
const jobs = [
  { due: 0, awake: true,  work() { led ^= 1; return 500; } },
  { due: 0, awake: true,  work() { hist = hist << 1 & 255 | down; if ((hist & 31) === 15) { start(2); sound(); } return 5; } },
  { due: 0, awake: false, work() { spk ^= 1; if (--left) return 1; left = 100; return 0; } }
];
const start = i => { jobs[i].due = clock; jobs[i].awake = true; };
const step = () => { for (const j of jobs) if (j.awake && clock >= j.due) { const r = j.work(); if (r) j.due += r; else j.awake = false; } };
function sound() {
  if (!ac || slow > 1) return;
  const o = ac.createOscillator(), g = ac.createGain();
  o.type = 'square'; o.frequency.value = 500; g.gain.value = .05;
  o.connect(g).connect(ac.destination); o.start(); o.stop(ac.currentTime + .1);
}
step();
const push = v => { down = v; $('cap').setAttribute('transform', v ? 'translate(0 7)' : ''); if (v) { ac ??= window.AudioContext ? new AudioContext() : null; ac?.resume(); } };
let hold = 0;
const on = e => { e.preventDefault(); clearTimeout(hold); push(true); };
/* すぐ離しても、マイコンの中で 40 ミリ秒は押したことにする */
const off = () => { clearTimeout(hold); hold = setTimeout(() => push(false), 40 * slow); };
for (const b of [$('press'), $('sw')]) {
  b.addEventListener('pointerdown', on);
  b.addEventListener('keydown', e => { if ((e.key === ' ' || e.key === 'Enter') && !e.repeat) on(e); });
  b.addEventListener('keyup', off);
}
addEventListener('pointerup', off); addEventListener('pointercancel', off);
$('slow').addEventListener('click', e => { slow = slow > 1 ? 1 : 50; e.currentTarget.setAttribute('aria-pressed', slow > 1); });
let last = performance.now(), acc = 0;
function draw(now) {
  acc += Math.min(now - last, 100) / slow; last = now;
  while (acc >= 1) { clock++; step(); acc--; }
  $('glow').style.opacity = led; $('dome').setAttribute('fill', led ? '#ff3b2e' : '#8f2a22');
  $('wave').style.opacity = +jobs[2].awake; $('disc').setAttribute('fill', spk ? '#fff3b8' : '#e9dfae');
  jobs.forEach((j, i) => { const b = $('t' + i).children[1]; b.textContent = j.awake ? `あと ${j.due - clock} ミリ秒` : '寝ている'; b.className = j.awake ? '' : 'neru'; });
  requestAnimationFrame(draw);
}
requestAnimationFrame(draw);
}
