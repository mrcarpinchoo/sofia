#!/usr/bin/env python3
"""
SOFIA - Python port of Pseudocodigo_completo_SOFIA_MATLAB.txt and re-execution of
the Corte 1 software microtests M1-M3.

IMPORTANT PROVENANCE NOTE
  * The original MATLAB .m file was NOT supplied; only its pseudocode was.  This script
    is therefore a Python implementation of that pseudocode, not the MATLAB program.
  * Numbers produced here are SOFTWARE-TESTED numerical results.  They are not
    measurements of servo accuracy.

Outputs (relative to the project root):
  results/kinematics_summary.json
  results/kinematics_module1_timeseries.csv
  figures/kinematics/fig_kin_angles.pdf, fig_kin_error.pdf, fig_kin_traj3d.pdf
Run:  python3 scripts/kinematics_matlab_port.py
"""
import json, math, os, csv
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, "results"); FIG = os.path.join(ROOT, "figures", "kinematics")
os.makedirs(RES, exist_ok=True); os.makedirs(FIG, exist_ok=True)

Z12, Z23 = 60.0, 100.0           # mm  (pseudocode section 1)
QMIN, QMAX = -math.pi / 2, math.pi / 2
ROWS = [3, 4, 5, 4]
T = 20.0 / 12.0; FPS = 30

def rx(t): c, s = math.cos(t), math.sin(t); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def ry(t): c, s = math.cos(t), math.sin(t); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])

# ---------------------------------------------------------------- lattices
def lattice_matlab(pitch=120.0):
    """Pseudocode section 5: y = (row - 2.5) * pitch_y  (row = 1..4), no centroid shift."""
    py = math.sqrt(3) / 2 * pitch; out = []
    for fila, n in enumerate(ROWS, start=1):
        y = (fila - 2.5) * py
        x0 = -((n - 1) / 2) * pitch
        for c in range(n): out.append((x0 + c * pitch, y, 0.0))
    return np.array(out)

def lattice_corte1(s=120.0):
    """Corte 1 Eq. (lattice): x = s(j-(n-1)/2), y = (rbar - r) sqrt(3) s/2, rbar = 26/16, r=0..3."""
    rbar = 26 / 16; out = []
    for r, n in enumerate(ROWS):
        for j in range(n):
            out.append((s * (j - (n - 1) / 2), (rbar - r) * math.sqrt(3) * s / 2, 0.0))
    return np.array(out)

# ---------------------------------------------------------------- trajectory (pseudocode section 6)
def p_of_t(t):
    return np.array([180 * math.cos(2 * math.pi * 1.0 * t / T),
                     130 * math.sin(2 * math.pi * 0.7 * t / T),
                     220 + 50 * math.sin(2 * math.pi * 0.5 * t / T)])

# ---------------------------------------------------------------- inverse kinematics variants
def ik_pseudocode(u, last, criterion=0):
    """Pseudocode section 2: first valid branch; dist<1e-8 handled by caller; atan2(-uy,uz) at poles."""
    ux = max(-1.0, min(1.0, u[0])); uy, uz = u[1], u[2]
    q2a = math.asin(ux); q1a = math.atan2(-uy, uz)
    q2b = math.pi - q2a; q1b = q1a + math.pi
    wrap = lambda a: math.atan2(math.sin(a), math.cos(a))
    q1a, q2a, q1b, q2b = map(wrap, (q1a, q2a, q1b, q2b))
    ok = lambda a, b: QMIN - 1e-12 <= a <= QMAX + 1e-12 and QMIN - 1e-12 <= b <= QMAX + 1e-12
    if ok(q1a, q2a): return q1a, q2a, 'A', False
    if ok(q1b, q2b): return q1b, q2b, 'B', False
    if criterion == 1: return min(max(q1a, QMIN), QMAX), min(max(q2a, QMIN), QMAX), 'sat', True
    return last[0], last[1], 'hold', True

def ik_corte1(u, last, qlim=(QMIN, QMAX), eps_pole=1e-6):
    """Corte 1 policy: nearest feasible branch to previous command; hold if none; pole handling."""
    ux = max(-1.0, min(1.0, u[0])); uy, uz = u[1], u[2]
    pole = math.hypot(uy, uz) < eps_pole
    q2a = math.asin(ux); q1a = last[0] if pole else math.atan2(-uy, uz)
    wrap = lambda a: math.atan2(math.sin(a), math.cos(a))
    cands = [(q1a, q2a), (wrap(q1a + math.pi), wrap(math.pi - q2a))]
    ok = [c for c in cands if all(qlim[0] - 1e-12 <= x <= qlim[1] + 1e-12 for x in c)]
    if not ok: return last[0], last[1], 'hold', True
    ok.sort(key=lambda c: (c[0] - last[0]) ** 2 + (c[1] - last[1]) ** 2)
    return ok[0][0], ok[0][1], 'A' if ok[0] is cands[0] else 'B', False

def direction(q1, q2):
    return (rx(q1) @ ry(q2)) @ np.array([0, 0, 1.0])

def err_arccos(n, d): return math.degrees(math.acos(max(-1, min(1, float(n @ d)))))
def err_atan2(n, d):  return math.degrees(math.atan2(float(np.linalg.norm(np.cross(n, d))), float(n @ d)))

def run(base, ik, nsamp=50):
    last = np.zeros((len(base), 2)); e_acos = []; e_atan = []; branch = {'A': 0, 'B': 0, 'sat': 0, 'hold': 0}
    unreach = 0; ts = []; ser = []
    for k in range(nsamp):
        t = k / FPS; p = p_of_t(t); ts.append(t)
        for i, b in enumerate(base):
            o2 = b + np.array([0, 0, Z12]); r = p - o2; dist = np.linalg.norm(r)
            d = r / dist
            q1, q2, br, un = ik(d, last[i])
            last[i] = (q1, q2); branch[br] += 1; unreach += int(un)
            n = direction(q1, q2)
            e_acos.append(err_arccos(n, d)); e_atan.append(err_atan2(n, d))
            if i == 0: ser.append((t, math.degrees(q1), math.degrees(q2), e_acos[-1], e_atan[-1], *p))
    return dict(n_samples=nsamp, n_configs=nsamp * len(base), max_err_arccos_deg=max(e_acos), mean_err_arccos_deg=float(np.mean(e_acos)),
                max_err_atan2_deg=max(e_atan), mean_err_atan2_deg=float(np.mean(e_atan)),
                branch_counts=branch, unreachable=unreach), ser

summary = {}
bm = lattice_matlab(); bc = lattice_corte1()
summary['lattice'] = {'matlab_pseudocode_y_by_row_mm': sorted(set(round(v, 3) for v in bm[:, 1]), reverse=True),
                      'corte1_y_by_row_mm': sorted(set(round(v, 3) for v in bc[:, 1]), reverse=True),
                      'matlab_row_of_3_is_at': 'bottom (y = (1-2.5)*pitch_y < 0)',
                      'corte1_row_of_3_is_at': 'top (y = (26/16 - 0) * sqrt(3) s/2 > 0)',
                      'centroid_offset_mm': float(np.mean(bm[:, 1]) - np.mean(bc[:, 1])),
                      'mean_y_matlab': float(np.mean(bm[:, 1])), 'mean_y_corte1': float(np.mean(bc[:, 1]))}
resA, serA = run(bm, lambda u, l: ik_pseudocode(u, l, 0))
resB, serB = run(bc, ik_corte1)
resA2, _ = run(bm, ik_corte1)
summary['M1_pseudocode_lattice_firstvalid'] = resA
summary['M1_corte1_lattice_nearest'] = resB
summary['M1_pseudocode_lattice_nearest'] = resA2

# --- pole / singularity demonstration (pseudocode vs Corte 1 policy)
def pole_demo():
    last = (math.radians(20), math.radians(10))
    rows = []
    for name, u in [('target along +x (exact pole)', (1.0, 0.0, 0.0)),
                    ('near pole (uy,uz)=(1e-7,0)', (math.sqrt(1 - 1e-14), 1e-7, 0.0)),
                    ('near pole (uy,uz)=(0,1e-7)', (math.sqrt(1 - 1e-14), 0.0, 1e-7)),
                    ('near pole (uy,uz)=(-1e-7,0)', (math.sqrt(1 - 1e-14), -1e-7, 0.0))]:
        a = ik_pseudocode(u, last); b = ik_corte1(u, last)
        rows.append(dict(case=name, pseudocode_q1_deg=math.degrees(a[0]), pseudocode_q2_deg=math.degrees(a[1]),
                         corte1_q1_deg=math.degrees(b[0]), corte1_q2_deg=math.degrees(b[1]), last_q1_deg=20.0))
    return rows
summary['pole_demo'] = pole_demo()

# --- branch B availability with +-90 deg vs wider limits
def branch_demo():
    out = {}
    for lim in (90, 120, 180):
        g = math.radians(lim)
        both = 0; tot = 0
        for ux in np.linspace(-0.999, 0.999, 41):
            for ang in np.linspace(-170, 170, 69):
                uy = -math.sqrt(1 - ux * ux) * math.sin(math.radians(ang)); uz = math.sqrt(1 - ux * ux) * math.cos(math.radians(ang))
                q2a = math.asin(ux); q1a = math.atan2(-uy, uz); wrap = lambda a: math.atan2(math.sin(a), math.cos(a))
                ca = (q1a, q2a); cb = (wrap(q1a + math.pi), wrap(math.pi - q2a)); tot += 1
                okc = lambda c: all(-g - 1e-12 <= x <= g + 1e-12 for x in c)
                both += int(okc(ca) and okc(cb))
        out[f'limit_{lim}deg'] = dict(directions_tested=tot, directions_with_both_branches_feasible=both)
    return out
summary['branch_B_availability'] = branch_demo()

# ---------------------------------------------------------------- M2 re-execution (Corte 1 Table VII)
def m2():
    dt = 1 / 30; tau = 0.10; vmax = math.radians(90); alpha = 1 - math.exp(-dt / tau)
    qbar = 0.0; qc = 0.0; step = math.radians(30); hist = []; max_inc = 0; t95 = None
    for k in range(1, 91):
        qbar = alpha * step + (1 - alpha) * qbar
        inc = max(-vmax * dt, min(vmax * dt, qbar - qc)); qc += inc; max_inc = max(max_inc, abs(inc))
        hist.append((k * dt, math.degrees(qc)))
        if t95 is None and qc >= 0.95 * step: t95 = k * dt
    return dict(alpha=alpha, max_increment_deg=math.degrees(max_inc), time_to_95pct_s=t95)
summary['M2_step_conditioning'] = m2()

# ---------------------------------------------------------------- M3 re-execution (heart wave clearance)
def m3(A_deg=5.0, f=0.5, Lam=240.0, n_cfg=181, tmax=6.0, a=98.62 / 2, g=2.0):
    base = lattice_corte1(); A = math.radians(A_deg); gaps = []
    for k in range(n_cfg):
        t = tmax * k / (n_cfg - 1)
        o3 = []
        for b in base:
            rho = math.hypot(b[0], b[1]); phi = math.atan2(b[1], b[0])
            w = math.sin(2 * math.pi * f * t - 2 * math.pi * rho / Lam)
            q1 = -A * math.sin(phi) * w; q2 = A * math.cos(phi) * w
            o2 = b + np.array([0, 0, Z12]); o3.append(o2 + (rx(q1) @ ry(q2)) @ np.array([0, 0, Z23]))
        o3 = np.array(o3)
        for i in range(16):
            for j in range(i + 1, 16): gaps.append(np.linalg.norm(o3[i] - o3[j]) - 2 * a)
    return dict(configs=n_cfg, pairs=120, min_sphere_gap_mm=float(min(gaps)), criterion_mm=g, passes=bool(min(gaps) >= g))
summary['M3_heart_clearance_corte1_params'] = m3()
summary['M3_heart_clearance_corte1_params_pitch_check'] = {'neutral_gap_mm_at_120_pitch': 120 - 98.62}

json.dump(summary, open(os.path.join(RES, "kinematics_summary.json"), "w"), indent=2)
with open(os.path.join(RES, "kinematics_module1_timeseries.csv"), "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(["t_s", "q1_deg", "q2_deg", "err_arccos_deg", "err_atan2_deg", "px_mm", "py_mm", "pz_mm"]); w.writerows(serA)

# ---------------------------------------------------------------- figures (Module 1, pseudocode lattice)
plt.rcParams.update({"font.size": 8, "axes.grid": True, "grid.alpha": .3, "figure.dpi": 150})
ser = np.array(serA)
fig, ax = plt.subplots(figsize=(3.4, 2.3)); ax.plot(ser[:, 0], ser[:, 1], label=r"$q_1$"); ax.plot(ser[:, 0], ser[:, 2], label=r"$q_2$", ls="--")
ax.set_xlabel("time (s)"); ax.set_ylabel("angle (deg)"); ax.legend(); fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_kin_angles.pdf")); plt.close(fig)
fig, ax = plt.subplots(figsize=(3.4, 2.3)); ax.semilogy(ser[:, 0], np.maximum(ser[:, 3], 1e-16), label="arccos metric"); ax.semilogy(ser[:, 0], np.maximum(ser[:, 4], 1e-16), ls="--", label="atan2 metric")
ax.set_xlabel("time (s)"); ax.set_ylabel("direction error (deg)"); ax.legend(); fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_kin_error.pdf")); plt.close(fig)
fig = plt.figure(figsize=(3.4, 2.6)); ax = fig.add_subplot(111, projection="3d")
tt = np.linspace(0, T, 200); P = np.array([p_of_t(t) for t in tt]); ax.plot(P[:, 0], P[:, 1], P[:, 2])
for b in bm: ax.scatter(*(b + [0, 0, Z12]), s=4, c="k")
ax.set_xlabel("x (mm)", labelpad=-2); ax.set_ylabel("y (mm)", labelpad=-2); ax.set_zlabel("z (mm)", labelpad=-2); ax.tick_params(labelsize=6)
fig.tight_layout(); fig.savefig(os.path.join(FIG, "fig_kin_traj3d.pdf")); plt.close(fig)
print(json.dumps(summary, indent=1))
