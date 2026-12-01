#!/usr/bin/env python3
"""
SOFIA - analysis and re-rendering of the supplied KiCad 9.0 project (no KiCad installation needed).

What this script DOES
  * parses SOFIA.kicad_sch and SOFIA.kicad_pcb (S-expressions),
  * extracts components, pad->net table, track widths/lengths per net,
  * extracts the schematic netlist (wires, junctions, global labels, pin positions) and compares it
    with the pad nets stored in the PCB (documentary consistency check),
  * checks geometric connectivity of every PCB net (NOT a KiCad DRC),
  * applies the first-order conductor model of Corte 1 Eq. (7)-(8) to the real track geometry,
  * redraws the board and the schematic from the original files (vector PDF).

What it does NOT do
  * it is not KiCad's ERC/DRC; it does not prove electrical correctness,
  * copper thickness is NOT stored in the files (no stackup); 35 um (1 oz) is an ASSUMPTION,
  * it says nothing about fabrication or measured behaviour.
Outputs: results/pcb_summary.json, figures/pcb/fig_pcb_top.pdf, fig_pcb_power.pdf, fig_schematic.pdf
"""
import json, math, os, sys, collections, heapq
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle, Polygon, Arc
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from sexp import parse, find, prop

SRC = os.path.join(ROOT, "..", "..", "electronica", "baseline")  # original board (was source/SOFIA_PCB)
OUT = os.path.join(ROOT, "figures", "pcb"); os.makedirs(OUT, exist_ok=True)
sch = parse(open(os.path.join(SRC, "SOFIA.kicad_sch"), encoding="utf-8").read())
pcb = parse(open(os.path.join(SRC, "SOFIA.kicad_pcb"), encoding="utf-8").read())
f = lambda x: float(x)

# =============================================================== PCB data
netname = {int(n[1]): n[2] for n in find(pcb, "net")}
def rot(x, y, a):
    a = math.radians(a); return (x * math.cos(a) + y * math.sin(a), -x * math.sin(a) + y * math.cos(a))
pads, fps = [], []
for fp in find(pcb, "footprint"):
    ref = prop(fp, "Reference"); at = find(fp, "at")[0]; fx, fy = f(at[1]), f(at[2]); fa = f(at[3]) if len(at) > 3 else 0.0
    fps.append(dict(ref=ref, value=prop(fp, "Value"), lib=fp[1], x=fx, y=fy, rot=fa, layer=find(fp, "layer")[0][1], node=fp))
    for p in find(fp, "pad"):
        pat = find(p, "at")[0]; rx, ry = rot(f(pat[1]), f(pat[2]), fa)
        nl = find(p, "net"); size = find(p, "size")[0]; dr = find(p, "drill")
        pads.append(dict(ref=ref, num=p[1], type=p[2], shape=p[3], x=fx + rx, y=fy + ry, net=int(nl[0][1]) if nl else 0,
                         w=f(size[1]), h=f(size[2]), drill=dr[0][1:] if dr else None, prot=fa))
segs = [dict(x1=f(find(s, "start")[0][1]), y1=f(find(s, "start")[0][2]), x2=f(find(s, "end")[0][1]), y2=f(find(s, "end")[0][2]),
             w=f(find(s, "width")[0][1]), layer=find(s, "layer")[0][1], net=int(find(s, "net")[0][1])) for s in find(pcb, "segment")]
vias = [dict(x=f(find(v, "at")[0][1]), y=f(find(v, "at")[0][2]), size=f(find(v, "size")[0][1]), drill=f(find(v, "drill")[0][1]), net=int(find(v, "net")[0][1])) for v in find(pcb, "via")]
edge = find(pcb, "gr_rect")[0]; ex0, ey0 = f(find(edge, "start")[0][1]), f(find(edge, "start")[0][2]); ex1, ey1 = f(find(edge, "end")[0][1]), f(find(edge, "end")[0][2])
named = lambda n: n and not netname[n].startswith("unconnected")

def pt_seg(px, py, x1, y1, x2, y2):
    dx, dy = x2 - x1, y2 - y1; L2 = dx * dx + dy * dy
    if L2 == 0: return math.hypot(px - x1, py - y1)
    u = max(0, min(1, ((px - x1) * dx + (py - y1) * dy) / L2)); return math.hypot(px - (x1 + u * dx), py - (y1 + u * dy))
seglen = lambda s: math.hypot(s["x2"] - s["x1"], s["y2"] - s["y1"])
players = lambda p: {"F.Cu"} if p["type"] == "smd" else {"F.Cu", "B.Cu"}

# ---- per-net track statistics
nets = []
for n in sorted(netname):
    if n == 0: continue
    S = [s for s in segs if s["net"] == n]; P = [p for p in pads if p["net"] == n]; V = [v for v in vias if v["net"] == n]
    if not named(n): continue
    nets.append(dict(net=netname[n], pads=[f'{p["ref"]}.{p["num"]}' for p in P], segments=len(S), vias=len(V),
                     length_mm=round(sum(seglen(s) for s in S), 1), widths_mm=sorted(set(s["w"] for s in S)), layers=sorted(set(s["layer"] for s in S))))

# ---- geometric connectivity per net (own check, not KiCad DRC)
def connectivity(n):
    S = [s for s in segs if s["net"] == n]; P = [p for p in pads if p["net"] == n]; V = [v for v in vias if v["net"] == n]
    nodes = [("s", i) for i in range(len(S))] + [("p", i) for i in range(len(P))] + [("v", i) for i in range(len(V))]
    par = {k: k for k in nodes}
    def fd(k):
        while par[k] != k: par[k] = par[par[k]]; k = par[k]
        return k
    un = lambda a, b: par.__setitem__(fd(a), fd(b))
    def touch(a, b):
        d = min(pt_seg(a["x1"], a["y1"], b["x1"], b["y1"], b["x2"], b["y2"]), pt_seg(a["x2"], a["y2"], b["x1"], b["y1"], b["x2"], b["y2"]),
                pt_seg(b["x1"], b["y1"], a["x1"], a["y1"], a["x2"], a["y2"]), pt_seg(b["x2"], b["y2"], a["x1"], a["y1"], a["x2"], a["y2"]))
        return d <= max(a["w"], b["w"]) / 2 + 0.01
    for i in range(len(S)):
        for j in range(i + 1, len(S)):
            if S[i]["layer"] == S[j]["layer"] and touch(S[i], S[j]): un(("s", i), ("s", j))
    for i, p in enumerate(P):
        for j, s in enumerate(S):
            if s["layer"] in players(p) and pt_seg(p["x"], p["y"], s["x1"], s["y1"], s["x2"], s["y2"]) <= max(p["w"], p["h"]) / 2 + s["w"] / 2 + 0.01: un(("p", i), ("s", j))
    for i, v in enumerate(V):
        for j, s in enumerate(S):
            if pt_seg(v["x"], v["y"], s["x1"], s["y1"], s["x2"], s["y2"]) <= v["size"] / 2 + 0.01: un(("v", i), ("s", j))
    comp = collections.defaultdict(list)
    for i, p in enumerate(P): comp[fd(("p", i))].append(f'{p["ref"]}.{p["num"]}')
    return list(comp.values())
conn = {netname[n]: connectivity(n) for n in netname if n and named(n)}
unrouted = {k: v for k, v in conn.items() if len(v) > 1}

# ---- current path lengths and first-order resistance (Corte 1 Eq. 7)
def path_len(netn, a, b):
    S = [s for s in segs if netname[s["net"]] == netn]; Pd = {(p["ref"], p["num"]): p for p in pads}
    adj = collections.defaultdict(list)
    for i in range(len(S)):
        for j in range(i + 1, len(S)):
            if S[i]["layer"] == S[j]["layer"]:
                ends = [(S[i]["x1"], S[i]["y1"]), (S[i]["x2"], S[i]["y2"])]; ends2 = [(S[j]["x1"], S[j]["y1"]), (S[j]["x2"], S[j]["y2"])]
                if any(pt_seg(x, y, S[j]["x1"], S[j]["y1"], S[j]["x2"], S[j]["y2"]) <= .01 for x, y in ends) or any(pt_seg(x, y, S[i]["x1"], S[i]["y1"], S[i]["x2"], S[i]["y2"]) <= .01 for x, y in ends2):
                    adj[i].append(j); adj[j].append(i)
    for v in vias:
        if netname[v["net"]] == netn:
            idx = [i for i, s in enumerate(S) if pt_seg(v["x"], v["y"], s["x1"], s["y1"], s["x2"], s["y2"]) <= v["size"] / 2 + .01]
            for x in idx:
                for y in idx:
                    if x != y: adj[x].append(y)
    for p in pads:
        if netname[p["net"]] == netn and p["type"] == "thru_hole":
            idx = [i for i, s in enumerate(S) if pt_seg(p["x"], p["y"], s["x1"], s["y1"], s["x2"], s["y2"]) <= max(p["w"], p["h"]) / 2 + s["w"] / 2 + .01]
            for x in idx:
                for y in idx:
                    if x != y and S[x]["layer"] != S[y]["layer"]: adj[x].append(y)
    touching = lambda p: [i for i, s in enumerate(S) if pt_seg(p["x"], p["y"], s["x1"], s["y1"], s["x2"], s["y2"]) <= max(p["w"], p["h"]) / 2 + s["w"] / 2 + .01]
    src = touching(Pd[a]); dst = set(touching(Pd[b])); dist = {i: seglen(S[i]) for i in src}; pq = [(d, i) for i, d in dist.items()]; heapq.heapify(pq)
    while pq:
        d, i = heapq.heappop(pq)
        if d > dist.get(i, 1e18): continue
        if i in dst: return d
        for j in adj[i]:
            nd = d + seglen(S[j])
            if nd < dist.get(j, 1e18): dist[j] = nd; heapq.heappush(pq, (nd, j))
    return None
RHO, T_CU = 1.724e-8, 35e-6     # ohm m ; ASSUMED finished copper thickness (not in file)
pairs = [("+5V_SERVOS", ("J2", "1"), ("U2", "6")), ("+5V_SERVOS", ("J2", "1"), ("U3", "6")),
         ("GND", ("J2", "2"), ("U2", "1")), ("GND", ("J2", "2"), ("U3", "1"))]
paths = []
for net, a, b in pairs:
    L = path_len(net, a, b); w = [s["w"] for s in segs if netname[s["net"]] == net][0]
    R = RHO * (L * 1e-3) / ((w * 1e-3) * T_CU); paths.append(dict(net=net, frm=".".join(a), to=".".join(b), length_mm=round(L, 1), width_mm=w, R_mohm=round(R * 1e3, 1)))
loops = {}
for mod, (v, g) in {"U2": (0, 2), "U3": (1, 3)}.items():
    R = (paths[v]["R_mohm"] + paths[g]["R_mohm"]) / 1e3; loops[mod] = dict(R_loop_mohm=round(R * 1e3, 1), I_at_100mV_A=round(0.10 / R, 2), drop_at_1A_mV=round(R * 1e3, 1), drop_at_4A_mV=round(R * 4e3, 1))
w_req = lambda L, I, dV: 2 * RHO * (L * 1e-3) * I / (T_CU * dV) * 1e3   # Corte 1 Eq. (9) in mm
eq9 = {"paper_example_L100_I4_dV0.10_mm": round(w_req(100, 4, .10), 2),
       # uniform width needed so that supply path + return path of the REAL longest module path stay within 0.10 V at 4 A
       "uniform_width_for_U3_loop_at_4A_0p10V_mm": round(RHO * 4 * ((paths[1]["length_mm"] + paths[3]["length_mm"]) * 1e-3) / (T_CU * 0.10) * 1e3, 2),
       "uniform_width_for_U2_loop_at_4A_0p10V_mm": round(RHO * 4 * ((paths[0]["length_mm"] + paths[2]["length_mm"]) * 1e-3) / (T_CU * 0.10) * 1e3, 2)}

# =============================================================== schematic data
lib = {s[1]: s for s in find(find(sch, "lib_symbols")[0], "symbol")}
def lib_pins(name, unit):
    out = []
    for sub in find(lib[name], "symbol"):
        parts = sub[1].split("_"); u = int(parts[-2]) if len(parts) >= 3 and parts[-2].isdigit() else 0
        if u not in (0, unit): continue
        for p in find(sub, "pin"):
            at = find(p, "at")[0]; out.append(dict(x=f(at[1]), y=f(at[2]), a=f(at[3]) if len(at) > 3 else 0, L=f(find(p, "length")[0][1]),
                                                   name=find(p, "name")[0][1], num=find(p, "number")[0][1], etype=p[1]))
    return out
def xf(sym):
    at = find(sym, "at")[0]; X, Y = f(at[1]), f(at[2]); th = f(at[3]) if len(at) > 3 else 0
    mir = find(sym, "mirror"); mx = bool(mir and mir[0][1] == "x"); my = bool(mir and mir[0][1] == "y")
    def T(x, y):
        if mx: y = -y
        if my: x = -x
        a = math.radians(th); xr = x * math.cos(a) - y * math.sin(a); yr = x * math.sin(a) + y * math.cos(a)
        return (X + xr, Y - yr)
    return T
placed = []
for s in find(sch, "symbol"):
    lid = find(s, "lib_id")
    if not lid: continue
    unit = int(find(s, "unit")[0][1]) if find(s, "unit") else 1
    placed.append(dict(node=s, lib=lid[0][1], ref=prop(s, "Reference"), value=prop(s, "Value"), footprint=prop(s, "Footprint"), unit=unit, T=xf(s)))
key = lambda x, y: (round(x, 2), round(y, 2))
wires = [((f(find(w, "pts")[0][1][1]), f(find(w, "pts")[0][1][2])), (f(find(w, "pts")[0][2][1]), f(find(w, "pts")[0][2][2]))) for w in find(sch, "wire")]
junc = [key(f(find(j, "at")[0][1]), f(find(j, "at")[0][2])) for j in find(sch, "junction")]
glabels = [(g[1], key(f(find(g, "at")[0][1]), f(find(g, "at")[0][2]))) for g in find(sch, "global_label")]
pinpos = []   # (ref, num, name, pt)
for p in placed:
    if p["lib"].startswith("power:"): continue
    for pin in lib_pins(p["lib"], p["unit"]):
        x, y = p["T"](pin["x"], pin["y"]); pinpos.append((p["ref"], pin["num"], pin["name"], key(x, y)))
par = {}
def fd(k):
    par.setdefault(k, k)
    while par[k] != k: par[k] = par[par[k]]; k = par[k]
    return k
def un(a, b): par[fd(a)] = fd(b)
W = [(key(*a), key(*b)) for a, b in wires]
for a, b in W: un(("pt", a), ("pt", b))
extra_pts = [pt for _, _, _, pt in pinpos] + [pt for _, pt in glabels] + junc
for pt in extra_pts:
    fd(("pt", pt))
    for a, b in W:
        if pt_seg(pt[0], pt[1], a[0], a[1], b[0], b[1]) < 0.02: un(("pt", pt), ("pt", a))
for name, pt in glabels: un(("pt", pt), ("name", name))
pin_net = {}
for ref, num, name, pt in pinpos:
    root = fd(("pt", pt)); names = sorted({k[1] for k in par if k[0] == "name" and fd(k) == root})
    pin_net[(ref, num)] = dict(name=name, net=names[0] if names else None)
# cross-check against PCB pad nets
agree, disagree, pcb_only, sch_only = 0, [], [], []
pad_net = {(p["ref"], p["num"]): netname[p["net"]] for p in pads if named(p["net"])}
for k, nn in pad_net.items():
    sn = pin_net.get(k, {}).get("net")
    if sn == nn: agree += 1
    else: disagree.append(dict(pad=".".join(k), pcb=nn, schematic=sn))
for k, v in pin_net.items():
    if v["net"] and k not in pad_net: sch_only.append(dict(pin=".".join(k), name=v["name"], schematic=v["net"]))

# full pin table (reference, pin number, symbol pin name, net) for every connected pin
pin_table = [dict(ref=r, pin=n, name=info["name"], net=info["net"]) for (r, n), info in sorted(pin_net.items(), key=lambda kv: (kv[0][0], int(kv[0][1]) if kv[0][1].isdigit() else 0)) if info["net"]]
# component table
comp_rows = []
for p in placed:
    if p["lib"].startswith("power:"): continue
    comp_rows.append(dict(ref=p["ref"], value=p["value"], lib=p["lib"], footprint=p["footprint"]))
fp_info = {fp["ref"]: dict(x=fp["x"], y=fp["y"], rot=fp["rot"], layer=fp["layer"]) for fp in fps}
# signal table: ESP32 pins used
esp = [dict(pad=num, symbol_pin=info["name"], net=info["net"]) for (ref, num), info in sorted(pin_net.items(), key=lambda kv: (kv[0][0], int(kv[0][1]) if kv[0][1].isdigit() else 0)) if ref == "U1" and info["net"]]
summary = dict(board=dict(width_mm=round(ex1 - ex0, 1), height_mm=round(ey1 - ey0, 1), copper_layers=2, thickness_mm=1.6, zones=len(find(pcb, "zone")), footprints=len(fps), segments=len(segs), vias=len(vias),
                          via_size_mm=vias[0]["size"] if vias else None, via_drill_mm=vias[0]["drill"] if vias else None, kicad_version=find(pcb, "generator_version")[0][1],
                          netclass_default_track_mm=0.2, stackup_defined=("stackup" in open(os.path.join(SRC, "SOFIA.kicad_pcb"), encoding="utf-8").read())),
               schematic=dict(placed_symbols=len(placed), wires=len(wires), global_labels=len(glabels), junctions=len(junc), no_connect_markers=len(find(sch, "no_connect")),
                              notes=[t[1] for t in find(sch, "text")]),
               components=comp_rows, footprints_xy=fp_info, nets=nets, routing_connectivity_components_per_net={k: len(v) for k, v in conn.items()}, nets_with_split_pads=list(unrouted.keys()),
               schematic_vs_pcb=dict(pads_compared=len(pad_net), agree=agree, disagree=disagree, schematic_only_connected_pins=sch_only),
               esp32_signal_pins=esp, pin_table=pin_table, current_paths=paths, loop_estimates=loops, eq9=eq9,
               assumptions=dict(rho_ohm_m=RHO, copper_um=T_CU * 1e6, note="Copper thickness is not defined in the KiCad files; 35 um (1 oz) is an assumption. Path lengths are sums of segment lengths on the shortest segment path (upper-biased at corners). Resistances ignore pads, vias, temperature and the PCA9685 module's own traces."))
json.dump(summary, open(os.path.join(ROOT, "results", "pcb_summary.json"), "w"), indent=2)

# =============================================================== render: PCB
plt.rcParams.update({"font.size": 6})
def draw_fp_graphics(ax, fp, layers=("F.SilkS", "F.CrtYd", "F.Fab")):
    node = fp["node"]
    for it in node:
        if not isinstance(it, list) or not it: continue
        lay = find(it, "layer"); L = lay[0][1] if lay else ""
        if L not in layers: continue
        col = {"F.SilkS": "#1f7a1f", "F.CrtYd": "#9a9a9a", "F.Fab": "#c9b08a"}[L]
        def T(x, y): rx, ry = rot(x, y, fp["rot"]); return (fp["x"] + rx, fp["y"] + ry)
        if it[0] == "fp_line":
            a = find(it, "start")[0]; b = find(it, "end")[0]; p1 = T(f(a[1]), f(a[2])); p2 = T(f(b[1]), f(b[2])); ax.plot([p1[0], p2[0]], [p1[1], p2[1]], color=col, lw=.4, zorder=1)
        elif it[0] == "fp_rect":
            a = find(it, "start")[0]; b = find(it, "end")[0]; xs = [f(a[1]), f(b[1]), f(b[1]), f(a[1]), f(a[1])]; ys = [f(a[2]), f(a[2]), f(b[2]), f(b[2]), f(a[2])]
            pts = [T(x, y) for x, y in zip(xs, ys)]; ax.plot([p[0] for p in pts], [p[1] for p in pts], color=col, lw=.4, zorder=1)
def render_pcb(path, highlight=None, title=None):
    fig, ax = plt.subplots(figsize=(7.1, 4.3 if highlight is None else 3.6)); ax.set_aspect("equal"); ax.invert_yaxis()
    ax.add_patch(Rectangle((ex0, ey0), ex1 - ex0, ey1 - ey0, fill=False, ec="#d4b500", lw=.8, zorder=0))
    ax.set_xlim(ex0 - 2, ex1 + 2); ax.set_ylim(ey1 + 2, ey0 - 2)
    pt_per_mm = (7.1 * 72 * 0.86) / (ex1 - ex0 + 4)
    for fp in fps: draw_fp_graphics(ax, fp)
    cmap = {"+5V_SERVOS": "#e8590c", "+5V_LOGICA": "#7048e8", "+3V3": "#2f9e44", "GND": "#495057"}
    for s in sorted(segs, key=lambda s: s["layer"] == "F.Cu"):
        nm = netname[s["net"]]
        if highlight is None: col = "#c92a2a" if s["layer"] == "F.Cu" else "#1c7ed6"; al = .85
        else:
            if nm in highlight: col = cmap[nm]; al = .9 if s["layer"] == "B.Cu" else .7
            else: col = "#ced4da"; al = .6
        ax.plot([s["x1"], s["x2"]], [s["y1"], s["y2"]], color=col, lw=s["w"] * pt_per_mm, alpha=al, solid_capstyle="round", zorder=2)
    for v in vias: ax.add_patch(Circle((v["x"], v["y"]), v["size"] / 2, fc="#2b8a3e", ec="k", lw=.2, zorder=4))
    for p in pads:
        if p["type"] == "np_thru_hole": ax.add_patch(Circle((p["x"], p["y"]), p["w"] / 2 * .7, fc="none", ec="#888", lw=.3, zorder=3)); continue
        w, h = p["w"], p["h"]
        if p["shape"] in ("circle", "oval"): ax.add_patch(Circle((p["x"], p["y"]), w / 2, fc="#f2c94c", ec="k", lw=.15, zorder=5))
        else: ax.add_patch(Rectangle((p["x"] - w / 2, p["y"] - h / 2), w, h, fc="#f2c94c", ec="k", lw=.15, zorder=5))
        if p["drill"] is not None: ax.add_patch(Circle((p["x"], p["y"]), f(p["drill"][0]) / 2 if p["drill"][0] not in ("oval",) else 0.4, fc="white", ec="none", zorder=6))
    for fp in fps:
        dy = {"U1": 0, "U2": -4.5, "U3": -4.5, "U4": 0, "U5": -3, "R1": 0, "C1": 0, "J1": 0, "J2": 5, "J3": 5}.get(fp["ref"], 0)
        ax.text(fp["x"], fp["y"] + dy, fp["ref"], color="k", fontsize=7, weight="bold", ha="center", va="center", zorder=8, bbox=dict(fc="white", ec="none", alpha=.7, pad=.5))
    ax.set_xlabel("x (mm)"); ax.set_ylabel("y (mm)"); ax.tick_params(labelsize=6)
    if highlight is None:
        from matplotlib.lines import Line2D
        ax.legend(handles=[Line2D([], [], color="#c92a2a", lw=2, label="F.Cu"), Line2D([], [], color="#1c7ed6", lw=2, label="B.Cu"), Line2D([], [], marker="o", color="#2b8a3e", lw=0, label="via"), Line2D([], [], marker="o", color="#f2c94c", mec="k", lw=0, label="pad")], loc="upper center", bbox_to_anchor=(0.5, -0.16), fontsize=5.5, ncol=4, frameon=False)
    else:
        from matplotlib.lines import Line2D
        ax.legend(handles=[Line2D([], [], color=cmap[n], lw=2, label=n + (" (0.8 mm)" if n in ("+5V_SERVOS", "+5V_LOGICA", "+3V3", "GND") else "")) for n in highlight], loc="upper center", bbox_to_anchor=(0.5, -0.20), fontsize=5.5, ncol=4, frameon=False)
    fig.tight_layout(); fig.savefig(path); plt.close(fig)
render_pcb(os.path.join(OUT, "fig_pcb_top.pdf"))
render_pcb(os.path.join(OUT, "fig_pcb_power.pdf"), highlight=["+5V_SERVOS", "+5V_LOGICA", "+3V3", "GND"])

# =============================================================== render: schematic
fig, ax = plt.subplots(figsize=(7.1, 5.2)); ax.set_aspect("equal"); ax.invert_yaxis()
for p in placed:
    if p["lib"].startswith("power:"): continue
    T = p["T"]
    for sub in find(lib[p["lib"]], "symbol"):
        parts = sub[1].split("_"); u = int(parts[-2]) if len(parts) >= 3 and parts[-2].isdigit() else 0
        if u not in (0, p["unit"]): continue
        for it in sub:
            if not isinstance(it, list) or not it: continue
            if it[0] == "rectangle":
                a = find(it, "start")[0]; b = find(it, "end")[0]; pts = [T(f(a[1]), f(a[2])), T(f(b[1]), f(a[2])), T(f(b[1]), f(b[2])), T(f(a[1]), f(b[2]))]
                ax.add_patch(Polygon(pts, closed=True, fc="#fffbe0", ec="#7a1f1f", lw=.5, zorder=2))
            elif it[0] == "polyline":
                pts = [T(f(q[1]), f(q[2])) for q in find(find(it, "pts")[0], "xy")]; ax.plot([q[0] for q in pts], [q[1] for q in pts], color="#7a1f1f", lw=.5, zorder=2)
            elif it[0] == "circle":
                c = find(it, "center")[0]; r = f(find(it, "radius")[0][1]); cc = T(f(c[1]), f(c[2])); ax.add_patch(Circle(cc, r, fc="none", ec="#7a1f1f", lw=.5, zorder=2))
            elif it[0] == "arc":
                a = find(it, "start")[0]; m = find(it, "mid")[0]; b = find(it, "end")[0]; pts = [T(f(a[1]), f(a[2])), T(f(m[1]), f(m[2])), T(f(b[1]), f(b[2]))]; ax.plot([q[0] for q in pts], [q[1] for q in pts], color="#7a1f1f", lw=.5, zorder=2)
    for pin in lib_pins(p["lib"], p["unit"]):
        x0, y0 = p["T"](pin["x"], pin["y"]); ang = pin["a"]; x1, y1 = pin["x"] + pin["L"] * math.cos(math.radians(ang)), pin["y"] + pin["L"] * math.sin(math.radians(ang)); x1, y1 = p["T"](x1, y1)
        ax.plot([x0, x1], [y0, y1], color="#7a1f1f", lw=.4, zorder=3)
        dx, dy = x1 - x0, y1 - y0; n = math.hypot(dx, dy) or 1
        if pin["name"] not in ("~", ""): ax.text(x1 + dx / n * .6, y1 + dy / n * .6, pin["name"], fontsize=3.4, ha="left" if dx > .01 else ("right" if dx < -.01 else "center"), va="center", color="#1a1a8a", zorder=4)
        ax.text((x0 + x1) / 2 - dx / n * 0, y0 - (.9 if abs(dy) < .01 else 0), pin["num"], fontsize=2.8, ha="center", va="bottom" if abs(dy) < .01 else "center", color="#555", zorder=4)
    for pr in find(p["node"], "property"):
        if pr[1] in ("Reference", "Value") and not any(isinstance(e, list) and e and e[0] == "effects" and any(isinstance(h, list) and h and h[0] == "hide" and h[1] == "yes" for h in e) for e in pr):
            at = find(pr, "at")[0]; ax.text(f(at[1]), f(at[2]), pr[2], fontsize=5, color="#005500", weight="bold" if pr[1] == "Reference" else "normal", ha="center", va="center", zorder=5)
for a, b in W: ax.plot([a[0], b[0]], [a[1], b[1]], color="#0a6b0a", lw=.6, zorder=3)
for j in junc: ax.add_patch(Circle(j, .45, fc="#0a6b0a", ec="none", zorder=4))
for nc in find(sch, "no_connect"):
    at = find(nc, "at")[0]; x, y = f(at[1]), f(at[2]); ax.plot([x - .7, x + .7], [y - .7, y + .7], color="#1a1a8a", lw=.35, zorder=4); ax.plot([x - .7, x + .7], [y + .7, y - .7], color="#1a1a8a", lw=.35, zorder=4)
for g in find(sch, "global_label"):
    at = find(g, "at")[0]; ax.text(f(at[1]), f(at[2]), g[1], fontsize=3.6, color="#8a1a1a", ha="center", va="center", zorder=6, bbox=dict(fc="#fff0f0", ec="#8a1a1a", lw=.25, pad=.6))
for t in find(sch, "text"):
    at = find(t, "at")[0]; ax.text(f(at[1]), f(at[2]), t[1], fontsize=4.6, color="#333", ha="left", va="center", style="italic", zorder=6)
allx = [x for a, b in W for x in (a[0], b[0])] + [pt[0] for _, _, _, pt in pinpos]; ally = [y for a, b in W for y in (a[1], b[1])] + [pt[1] for _, _, _, pt in pinpos]
ax.set_xlim(min(allx) - 18, max(allx) + 22); ax.set_ylim(max(ally) + 8, min(ally) - 22); ax.axis("off")
fig.tight_layout(); fig.savefig(os.path.join(OUT, "fig_schematic.pdf")); plt.close(fig)
print(json.dumps({k: summary[k] for k in ("board", "schematic", "nets_with_split_pads", "schematic_vs_pcb", "current_paths", "loop_estimates", "eq9", "esp32_signal_pins")}, indent=1))
