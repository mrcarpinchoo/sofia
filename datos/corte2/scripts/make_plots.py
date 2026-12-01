#!/usr/bin/env python3
"""Plots from results/*.json|csv produced by the other scripts (no new simulation except the A=5 deg reference curve)."""
import json, os, csv, math
import numpy as np, matplotlib
matplotlib.use("Agg"); import matplotlib.pyplot as plt
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); R = os.path.join(ROOT, "results"); F = os.path.join(ROOT, "figures")
plt.rcParams.update({"font.size": 7.5, "axes.grid": True, "grid.alpha": .3, "figure.dpi": 150})
# ---- filter step responses (HTML code executed in Node, 120 Hz, default parameters)
d = json.load(open(os.path.join(R, "filter_responses.json"))); t = np.arange(len(d["series"]["none"])) * 2 / 120
lab = {"none": "none", "ema": "EMA", "mean": "moving mean", "butter": "Butterworth", "median": "median", "rate": "rate limit", "trapezoid": "trapezoid", "scurve": "S-curve", "spring": "spring / PD"}
fig, ax = plt.subplots(1, 2, figsize=(7.1, 2.3), sharey=True)
for k in ["none", "median", "mean", "rate", "trapezoid"]: ax[0].plot(t, d["series"][k], label=lab[k], ls="-" if k != "median" else "--")
for k in ["ema", "butter", "scurve", "spring"]: ax[1].plot(t, d["series"][k], label=lab[k])
for a in ax: a.set_xlim(0, 2.0); a.set_xlabel("time (s)"); a.legend(fontsize=6, loc="lower right")
ax[0].set_ylabel("filter output for a 10$^\\circ$ step (deg)"); ax[0].set_title("(a) short-memory / limiting filters", fontsize=7); ax[1].set_title("(b) smoothing / second-order filters", fontsize=7)
fig.tight_layout(); fig.savefig(os.path.join(F, "filters", "fig_filter_steps.pdf")); plt.close(fig)
# ---- heart clearance: HTML reaction vs Corte 1 reference pattern
h = json.load(open(os.path.join(R, "html_heart_gap_series.json")))
def rx(a): c, s = math.cos(a), math.sin(a); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def ry(a): c, s = math.cos(a), math.sin(a); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def corte1_gap(spacing=120.0, A=5.0, n=181, tmax=6.0):
    rows = [3, 4, 5, 4]; rbar = 26 / 16; base = [(spacing * (j - (nn - 1) / 2), (rbar - r) * math.sqrt(3) * spacing / 2) for r, nn in enumerate(rows) for j in range(nn)]
    out = []
    for k in range(n):
        tt = tmax * k / (n - 1); o3 = []
        for (x, y) in base:
            rho = math.hypot(x, y); phi = math.atan2(y, x); w = math.sin(2 * math.pi * .5 * tt - 2 * math.pi * rho / 240.0); a = math.radians(A)
            q1 = -a * math.sin(phi) * w; q2 = a * math.cos(phi) * w; o3.append(np.array([x, y, 60.0]) + rx(q1) @ ry(q2) @ np.array([0, 0, 100.0]))
        out.append((tt, min(np.linalg.norm(o3[i] - o3[j]) - 98.62 for i in range(16) for j in range(i + 1, 16))))
    return np.array(out)
c1 = corte1_gap()
fig, ax = plt.subplots(figsize=(3.45, 2.5))
ax.plot(c1[:, 0], c1[:, 1], label="Corte 1 pattern ($A$=5$^\\circ$, 120 mm)")
for key, name in (("s135", "HTML heart (32$^\\circ$ cmd), 135 mm"), ("s120", "HTML heart (32$^\\circ$ cmd), 120 mm")):
    a = np.array(h[key]); ax.plot(a[:, 0], a[:, 1], label=name, lw=.9)
ax.axhline(2, color="k", ls="--", lw=.8); ax.text(7.95, 3.5, "2 mm criterion", ha="right", fontsize=6); ax.axhline(0, color="r", lw=.6)
ax.set_xlabel("time (s)"); ax.set_ylabel("min. sphere-envelope gap (mm)"); ax.legend(fontsize=5.5, loc="lower left"); fig.tight_layout(); fig.savefig(os.path.join(F, "kinematics", "fig_heart_gap.pdf")); plt.close(fig)
# ---- firmware: MOVE vs TRACK (host-stub run)
rows = list(csv.DictReader(open(os.path.join(R, "fw_pwm_series.csv"))))
def ser(case, ax_): 
    s = [(int(r["t_ms"]), float(r["angle_deg"])) for r in rows if r["case"] == case and r["axis"] == ax_]; return np.array(s)
fig, ax = plt.subplots(figsize=(3.45, 2.4))
m = ser("MOVE_15", "q1"); tr = ser("TRACK_15", "q1")
ax.step(m[:, 0] / 1000, m[:, 1], where="post", label="MOVE 15 0 (rest-to-rest planner)")
ax.step(tr[:, 0] / 1000, tr[:, 1], where="post", label="TRACK 15 0 (no profile)", color="C3")
ax.set_xlim(-0.02, 0.8); ax.set_xlabel("time since command (s)"); ax.set_ylabel("$q_1$ written to PCA9685 (deg)"); ax.legend(fontsize=6, loc="lower right"); fig.tight_layout(); fig.savefig(os.path.join(F, "firmware", "fig_fw_move_vs_track.pdf")); plt.close(fig)
print("plots ok")
