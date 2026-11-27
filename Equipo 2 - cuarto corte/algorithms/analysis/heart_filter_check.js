// Heart envelope check after filtering, using the page's own kinematics/filter/pattern modules.
// usage: node heart_check.js <page.html> [label]
const fs = require('fs');
const src = fs.readFileSync(process.argv[2], 'utf8');
const a = src.indexOf('const SOFIA_K = (() => {');
const b = src.indexOf('const SOFIA_I = (() => {');
const {SOFIA_K, SOFIA_F, SOFIA_P} = new Function(src.slice(a, b) + '\nreturn {SOFIA_K,SOFIA_F,SOFIA_P};')();
const {layout, inverse, forward, norm, sub} = SOFIA_K;
const {JointFilter} = SOFIA_F;
const {heartTarget, heartLimits, heartWave} = SOFIA_P;
const rad = Math.PI / 180, DT = 1 / 120, R = 58.113;
const config = {z12: 60, z23: 100, spacing: 135, limits: [[-Math.PI/2, Math.PI/2], [-Math.PI/2, Math.PI/2]], policy: 'clamp'};
const base = {tau: .35, window: 15, cutoff: .6, velocity: 90*rad, acceleration: 6, duration: 1, omega: 6, zeta: 1};
const modules = layout(135);
const pairs = [];
modules.forEach((m, i) => modules.forEach((n, j) => { if (j > i && norm(sub(m.base, n.base)) < 1.1*135) pairs.push([i, j]); }));
const cases = [
  ...['none','ema','mean','median','butter','rate','trapezoid','scurve','spring','pd'].map(f => [f, {}]),
  ['spring', {zeta: .2}], ['pd', {zeta: .5}], ['butter', {cutoff: 5}], ['rate', {velocity: 360*rad}],
];
let wmax = 0; for (let u = 0; u < 1; u += 1e-5) wmax = Math.max(wmax, Math.abs(Math.sin(2*Math.PI*u)*Math.sin(Math.PI*u)**2));
const out = {page: process.argv[3] || process.argv[2], guard: !!heartLimits, heartWaveMax: +wmax.toFixed(4), pairs: pairs.length, cases: []};
for (const [filter, over] of cases) {
  const params = {...base, ...over};
  let worst = {qnorm: 0, qsum: 0, clearance: Infinity, enterMax: 0, notEntered: 0};
  for (const switchAt of [2, 3.5, 5, 7.25]) {
    // Follow the default figure-eight path, then switch to Heart (as when the gesture latches).
    const units = modules.map(m => { const ik = inverse(m, config, [180, 0, 400]); return {q: [...ik.q], f: ik.q.map(x => new JointFilter(x)), heartIn: false, enter: null}; });
    const T = switchAt + 15;
    for (let k = 0, t = 0, ht = 0; t < T; k++, t += DT) {
      const heart = t >= switchAt; if (heart) ht += DT;
      const path = SOFIA_K.trajectory(t, 'eight', 1, 400);
      units.forEach((u, i) => {
        const target = heart ? heartTarget(modules[i], i, config, ht) : path;
        const ik = inverse(modules[i], config, target, u.q);
        const box = heart && heartLimits ? heartLimits(config.limits) : null;
        const lim = box && u.heartIn ? box : config.limits;
        u.q = ik.q.map((q, j) => u.f[j].step(q, DT, filter, params, lim[j]));
        u.heartIn = !!box && u.q.every((q, j) => q >= box[j][0] && q <= box[j][1]);
        if (heart && u.enter === null && (heartLimits ? u.heartIn : ht >= 3)) u.enter = ht;
        if (heart && u.enter !== null) {
          worst.qnorm = Math.max(worst.qnorm, Math.hypot(...u.q)/rad);
          worst.qsum = Math.max(worst.qsum, (Math.abs(u.q[0]) + Math.abs(u.q[1]))/rad);
        }
      });
      if (heart && ht >= 3 && units.every(u => u.enter !== null)) {
        const c = units.map((u, i) => forward(modules[i], config, u.q).center);
        for (const [i, j] of pairs) worst.clearance = Math.min(worst.clearance, norm(sub(c[i], c[j])) - 2*R);
      }
    }
    units.forEach(u => { if (u.enter === null) worst.notEntered++; else worst.enterMax = Math.max(worst.enterMax, u.enter); });
  }
  out.cases.push({filter, params: over, maxNormDeg: +worst.qnorm.toFixed(4), maxAbsSumDeg: +worst.qsum.toFixed(4),
    minClearanceMm: +worst.clearance.toFixed(3), entryTimeMaxS: +worst.enterMax.toFixed(2), unitsNeverEntered: worst.notEntered});
}
console.log(JSON.stringify(out, null, 1));
