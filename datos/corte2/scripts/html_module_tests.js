#!/usr/bin/env node
/*
 * SOFIA - executes the HTML's OWN modules (SOFIA_K kinematics, SOFIA_F filters,
 * SOFIA_P gesture/heart helpers) in Node.js, with no browser, camera or MediaPipe.
 *
 * Evidence class: SOFTWARE-TESTED.  Nothing here measures a servo, a camera or a person.
 * Usage: node scripts/html_module_tests.js [path/to/SOFIA_Camara_TRACK.html]
 * Writes results/html_module_tests.json and results/filter_responses.json
 */
const fs = require('fs'), path = require('path');
const ROOT = path.resolve(__dirname, '..');
const htmlPath = process.argv[2] || path.join(ROOT, 'source/SOFIA_Camara_Tracking/SOFIA_Camara_TRACK.html');
const html = fs.readFileSync(htmlPath, 'utf8');
const a = html.indexOf('const SOFIA_K = (() => {');
const b = html.indexOf('const SOFIA_I = (() => {');
if (a < 0 || b < 0) throw new Error('module markers not found in HTML');
const code = html.slice(a, b) + '\n;return {SOFIA_K,SOFIA_F,SOFIA_P};';
const {SOFIA_K: K, SOFIA_F: F, SOFIA_P: P} = new Function(code)();
const rad = Math.PI / 180, deg = 180 / Math.PI;
const out = {source_file: path.relative(ROOT, htmlPath), extracted_chars: b - a};

// ------------------------------------------------------------ 1. lattice (default pitch 135, slider minimum 120)
function latticeInfo(pitch) {
  const m = K.layout(pitch); const ys = [...new Set(m.map(x => +x.base[1].toFixed(3)))].sort((p, q) => q - p);
  return {pitch, row_y_mm: ys, mean_y_mm: m.reduce((s, x) => s + x.base[1], 0) / m.length, n: m.length};
}
out.lattice = {pitch135: latticeInfo(135), pitch120: latticeInfo(120)};

// ------------------------------------------------------------ 2. default trajectory 'eight' - all 16 units, 120 Hz, one period
(function () {
  const cfg = {z12: 60, z23: 100, spacing: 135, limits: [[-Math.PI / 2, Math.PI / 2], [-Math.PI / 2, Math.PI / 2]], policy: 'clamp'};
  const mods = K.layout(135); const q = mods.map(() => [0, 0]);
  let maxErr = 0, unreachable = 0, n = 0, maxAbsQ = 0;
  const DT = 1 / 120;
  for (let t = 0; t < 12; t += DT) {
    const p = K.trajectory(t, 'eight', 1, 400);
    mods.forEach((m, i) => {
      const ik = K.inverse(m, cfg, p, q[i]); q[i] = ik.q; unreachable += ik.unreachable ? 1 : 0; n++;
      const pose = K.forward(m, cfg, ik.q); const e = K.angularError(pose, p); if (e !== null) maxErr = Math.max(maxErr, e);
      maxAbsQ = Math.max(maxAbsQ, Math.abs(ik.q[0]) * deg, Math.abs(ik.q[1]) * deg);
    });
  }
  out.html_default_trajectory = {path: 'eight', depth_mm: 400, period_s: 12, dt_s: DT, unit_samples: n, max_direction_error_deg_arccos: maxErr, unreachable_count: unreachable, max_abs_joint_deg: maxAbsQ,
    note: 'x=180cos(a), y=130 sin(2a), z=depth+50 sin(a), a=2*pi*t/12 -- differs from MATLAB pseudocode p(t) (T=20/12 s, 0.7/0.5 frequency ratios, z0=220 mm)'};
})();

// ------------------------------------------------------------ 3. filter responses at DT = 1/120 with the HTML default parameters
const DT = 1 / 120;
const params = {tau: .35, window: 15, cutoff: .6, velocity: 90 * rad, acceleration: 6, duration: 1, omega: 6, zeta: 1};
const limits = [-Math.PI / 2, Math.PI / 2];
const names = Object.keys(F.filterInfo);
function stepResp(type, stepDeg = 10, T = 4) {
  const f = new F.JointFilter(0), r = stepDeg * rad, ys = [], N = Math.round(T / DT);
  for (let k = 0; k < N; k++) ys.push(f.step(r, DT, type, params, limits) * deg);
  const fin = ys[ys.length - 1]; let t95 = null, peak = -1e9, maxInc = 0, prev = 0;
  ys.forEach((y, k) => { if (t95 === null && y >= .95 * stepDeg) t95 = (k + 1) * DT; peak = Math.max(peak, y); maxInc = Math.max(maxInc, Math.abs(y - prev)); prev = y; });
  return {type, final_deg: fin, time_to_95pct_s: t95, overshoot_pct: Math.max(0, (peak - stepDeg) / stepDeg * 100), max_increment_per_120Hz_sample_deg: maxInc, max_rate_deg_s: maxInc / DT, series: ys.filter((_, k) => k % 2 === 0)};
}
function sineResp(type, f0 = 0.5, ampDeg = 10, T = 12) {
  const f = new F.JointFilter(0), N = Math.round(T / DT), u = [], y = [];
  for (let k = 0; k < N; k++) { const r = ampDeg * Math.sin(2 * Math.PI * f0 * k * DT); u.push(r); y.push(f.step(r * rad, DT, type, params, limits) * deg); }
  const s0 = Math.floor(N * 0.5); // use last half (steady-state)
  const amp = arr => (Math.max(...arr.slice(s0)) - Math.min(...arr.slice(s0))) / 2;
  let best = 0, bestLag = 0; // lag (samples) maximizing correlation of output with delayed input
  for (let lag = 0; lag < Math.round(1.0 / f0 / DT / 2); lag++) {
    let c = 0; for (let k = s0; k < N; k++) c += y[k] * u[k - lag]; if (c > best) { best = c; bestLag = lag; }
  }
  return {type, amplitude_ratio: amp(y) / ampDeg, delay_ms: bestLag * DT * 1000};
}
out.filter_parameters = {dt_s: DT, params: {tau_s: params.tau, window_samples: params.window, cutoff_hz: params.cutoff, velocity_deg_s: 90, acceleration_rad_s2: params.acceleration, scurve_duration_s: params.duration, omega_rad_s: params.omega, zeta: params.zeta}};
const steps = names.map(n => stepResp(n)); const sines = names.map(n => sineResp(n));
out.filter_step_10deg = steps.map(({series, ...r}) => r);
out.filter_sine_0p5Hz_10deg = sines;
fs.writeFileSync(path.join(ROOT, 'results/filter_responses.json'), JSON.stringify({dt_s: DT, step_deg: 10, names, series: Object.fromEntries(steps.map(s => [s.type, s.series]))}));

// ------------------------------------------------------------ 4. HTML heart reaction vs Corte 1 Eq.(3) clearance screen
function heartClearance(spacing, limitsDeg = 90) {
  const cfg = {z12: 60, z23: 100, spacing, limits: [[-limitsDeg * rad, limitsDeg * rad], [-limitsDeg * rad, limitsDeg * rad]], policy: 'clamp'};
  const mods = K.layout(spacing); const a = 98.62 / 2, g = 2; let minGap = 1e9, viol = 0, N = 0, maxQ = 0; const q = mods.map(() => [0, 0]);
  const gapSeries = [];
  for (let k = 0; k <= 240; k++) { // 0..8 s at 30 Hz = 241 configurations
    const t = k / 30, o3 = mods.map((m, i) => {
      const tgt = P.heartTarget(m, i, cfg, t), ik = K.inverse(m, cfg, tgt, q[i]); q[i] = ik.q; maxQ = Math.max(maxQ, Math.abs(ik.q[0]) * deg, Math.abs(ik.q[1]) * deg);
      return K.forward(m, cfg, ik.q).center; });
    let mg = 1e9;
    for (let i = 0; i < 16; i++) for (let j = i + 1; j < 16; j++) { const d = Math.hypot(o3[i][0] - o3[j][0], o3[i][1] - o3[j][1], o3[i][2] - o3[j][2]); mg = Math.min(mg, d - 2 * a); }
    gapSeries.push([t, mg]); minGap = Math.min(minGap, mg); N++; if (mg < g) viol++;
  }
  return {spacing_mm: spacing, configurations: N, pairs: 120, min_sphere_gap_mm: minGap, configs_below_2mm: viol, configs_with_overlap: gapSeries.filter(s => s[1] < 0).length, max_abs_joint_deg: maxQ, series: gapSeries};
}
const hc135 = heartClearance(135), hc120 = heartClearance(120);
out.html_heart_clearance = {criterion_gap_mm: 2, html_amplitude_deg: 32, note: 'P.heartTarget uses 32 deg amplitude, period 3.6 s, ring delay 0.45 cells; Corte 1 M3 used A=5 deg (f=0.5 Hz, Lambda=240 mm).',
  spacing135: (({series, ...r}) => r)(hc135), spacing120: (({series, ...r}) => r)(hc120)};
fs.writeFileSync(path.join(ROOT, 'results/html_heart_gap_series.json'), JSON.stringify({s135: hc135.series, s120: hc120.series}));

// ------------------------------------------------------------ 5. GestureLatch timing with synthetic timestamps (ms)
(function () {
  const L = new P.GestureLatch(); const fired = []; let t = 0;
  for (; t <= 1000; t += 33) { const r = L.update('Open_Palm', 0.9, t); if (r) fired.push({t_ms: t, name: r}); }
  const afterHold = {fired, active: L.active};
  // drop-out then re-detect same gesture: expect no second announcement (active stays), candidate resets
  L.update('Open_Palm', 0.5, t); t += 33; const reAnnounce = []; for (let k = 0; k < 40; k++, t += 33) { const r = L.update('Open_Palm', 0.9, t); if (r) reAnnounce.push(t); }
  // different gesture needs its own 450 ms hold
  const L2 = new P.GestureLatch(); L2.update('Open_Palm', .9, 0); L2.update('Open_Palm', .9, 500); const sw = []; let tt = 600;
  for (; tt < 1400; tt += 33) { const r = L2.update('Victory', 0.9, tt); if (r) sw.push({t_ms: tt, name: r}); }
  out.gesture_latch = {hold_threshold_ms: 450, score_threshold: 0.65, single_hold_fires: afterHold, same_gesture_reannounced_after_dropout: reAnnounce.length > 0, switch_to_victory_fires: sw,
    note: 'Synthetic timestamps; latch logic only. No MediaPipe, no camera, no people.'};
})();

// ------------------------------------------------------------ 6. isHeart satisfiability (non-vacuous) on one hand-built geometry
(function () {
  const mk = (sx, w0) => { const h = Array.from({length: 21}, () => ({x: .5, y: .5}));
    h[0] = {x: .5 + sx * .08, y: .60}; h[4] = {x: .5 + sx * .005, y: .44}; h[5] = {x: .5 + sx * .06, y: .43}; h[6] = {x: .5 + sx * .04, y: .39}; h[8] = {x: .5 + sx * .005, y: .40}; h[17] = {x: .5 + sx * .06, y: .47}; return h; };
  const good = [mk(-1), mk(1)]; const far = [mk(-1).map(p => ({x: p.x - .25, y: p.y})), mk(1)];
  const missing = [mk(-1)];
  out.isHeart_satisfiability = {hand_built_valid_configuration: P.isHeart(good, 4 / 3), hands_moved_apart: P.isHeart(far, 4 / 3), single_hand: P.isHeart(missing, 4 / 3),
    note: 'Shows the rule is satisfiable and rejects obvious negatives. It says nothing about accuracy on real hands.'};
})();

// ------------------------------------------------------------ 7. constants for the paper
out.constants = {gestures: Object.fromEntries(Object.entries(P.gestures).map(([k, v]) => [k, v.motion])), camera_smoothing_tau_s: 0.12, simulation_dt_s: DT,
  body_poses_requested: 3, hands_requested: 2, hold_ms: 450, gesture_score_min: 0.65, body_lost_ms: 800, owner_reference_window_ms: 1200, owner_jump_gate_norm: 0.3,
  inference_min_interval_ms: 100, hardware_clamp_deg: 15, hardware_poll_interval_ms: 50, serial_baud: 115200, status_timeout_ms: 1800};
fs.writeFileSync(path.join(ROOT, 'results/html_module_tests.json'), JSON.stringify(out, null, 2));
console.log(JSON.stringify(out, (k, v) => (typeof v === 'number' ? +v.toPrecision(5) : v), 1));
