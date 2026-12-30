/* 画面の中のラーメンタイマー。ramen/main.c と同じ仕事・同じ場面で動く */
{
const $ = id => document.getElementById(id);
const BUTTON = 0, DECIDE = 1, COUNT = 2, SHOW = 3, PLAY = 4;
const DO = 3165, RE = 3521, MI = 4032;
const PIPS = [[MI, 80], [0, 170], [MI, 80], [0, 170], [MI, 80], [0, 170], [MI, 80], [0, 170], [MI, 80]];
const LONG = [[MI, 600]];
const CHARU = [[DO, 250], [RE, 250], [MI, 500], [RE, 250], [DO, 250], [0, 1000], [DO, 250], [RE, 250], [MI, 250], [RE, 250], [DO, 250], [RE, 1000], [0, 1000]];
let clock = 0, down = false, hist = 0, held = 0, state = 'IDLE', min = 0, left = 0, flashes = 0, led = false, tone = 0, tune, note, times, fast = false, ac, osc, gain;
const start = (i, after) => { jobs[i].due = clock + after; jobs[i].on = true; }, stop = i => { jobs[i].on = false; };
const quiet = () => { tone = 0; led = false; };
const sing = (t, n) => { tune = t; note = 0; times = n; start(PLAY, 0); };
const press = () => {
  if (state === 'IDLE') { state = 'CHOOSE'; min = 2; }
  if (state === 'CHOOSE') { min = Math.min(min + 1, 5); sing(PIPS.slice(8), 1); start(DECIDE, 600); }
  else if (state === 'ALARM') { stop(PLAY); quiet(); state = 'IDLE'; }
};
const jobs = [
  { due: 0, on: true, work() {
    hist = hist << 1 & 255 | down;
    if ((hist & 31) === 15) { held = 0; press(); }
    else if ((hist & 15) === 15 && held < 1000 && (held += 5) === 1000 && state === 'RUN') { stop(COUNT); stop(SHOW); state = 'IDLE'; sing(LONG, 1); }
    return 5; } },
  { work() { state = 'RUN'; left = min * 60; start(COUNT, 400); sing(PIPS.slice((5 - min) * 2), 1); return 0; } },
  { work() { if (--left) return 1000; state = 'ALARM'; stop(SHOW); sing(CHARU, 3); return 0; } },
  { work() { if (led) { led = false; return --flashes ? 250 : 2000; } flashes ||= Math.ceil(left / 60); led = true; return 50; } },
  { work() {
    quiet();
    if (note === tune.length) {
      if (--times) { note = 0; return 1; }
      if (state === 'RUN') { flashes = 0; start(SHOW, 1000); }
      if (state === 'ALARM') state = 'IDLE';
      return 0;
    }
    const [t, ms] = tune[note++]; if (t) { tone = t; led = true; } return ms; } }
];
const step = () => { for (const j of jobs) if (j.on && clock >= j.due) { const d = j.due, r = j.work(); if (r) j.due = d + r; else j.on = false; } };
const push = v => {
  down = v; $('cap').setAttribute('transform', v ? 'translate(0 7)' : '');
  if (v && !ac && window.AudioContext) {
    ac = new AudioContext(); osc = ac.createOscillator(); gain = ac.createGain();
    osc.type = 'square'; gain.gain.value = 0; osc.connect(gain).connect(ac.destination); osc.start();
  }
  if (v) ac?.resume();
};
let t0 = 0, wait = 0;
const on = e => { e.preventDefault(); clearTimeout(wait); t0 = performance.now(); push(true); };
/* 画面の指は速いので、少なくとも 40 ミリ秒は押したことにする */
const off = () => { if (down) wait = setTimeout(() => push(false), Math.max(0, 40 - (performance.now() - t0))); };
for (const b of [$('press'), $('sw')]) {
  b.addEventListener('pointerdown', on);
  b.addEventListener('contextmenu', e => e.preventDefault());
  b.addEventListener('keydown', e => { if (e.key === ' ' || e.key === 'Enter') { if (e.repeat) e.preventDefault(); else on(e); } });
  b.addEventListener('keyup', off);
}
addEventListener('pointerup', off); addEventListener('pointercancel', off); addEventListener('blur', off);
$('fast').addEventListener('click', e => { fast = !fast; e.currentTarget.setAttribute('aria-pressed', fast); });
const say = { IDLE: ['休み', 'ボタンを押すと始まります'], CHOOSE: ['選んでいる', ''], RUN: ['動いている', ''], ALARM: ['できあがり！', '押すと音が止まります'] };
let last = performance.now(), acc = 0, shown = '';
function draw(now) {
  /* 早送りは、動いていて、音もボタンもないときだけ */
  acc += Math.min(now - last, 1000) * (fast && state === 'RUN' && !down && !jobs[PLAY].on && left > 3 ? 60 : 1); last = now;
  while (acc >= 1) { clock++; step(); acc--; }
  if (gain) { gain.gain.value = tone ? .035 : 0; if (tone) osc.frequency.value = tone / 2; }
  $('glow').style.opacity = +led; $('dome').setAttribute('fill', led ? '#ff3b2e' : '#8f2a22');
  $('wave').style.opacity = +!!tone; $('disc').setAttribute('fill', tone ? '#fff3b8' : '#e9dfae');
  const note = state === 'CHOOSE' ? `${min} 分` : state === 'RUN' ? `あと ${Math.floor(left / 60)}:${String(left % 60).padStart(2, 0)}` : say[state][1];
  if (shown !== state + note) { shown = state + note; $('st').textContent = say[state][0]; $('nt').textContent = note; $('lid').style.display = state === 'ALARM' ? 'none' : ''; $('men').style.display = state === 'ALARM' ? '' : 'none'; }
  requestAnimationFrame(draw);
}
requestAnimationFrame(draw);
}
