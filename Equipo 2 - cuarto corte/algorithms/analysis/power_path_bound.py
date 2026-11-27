"""Conservative loop-resistance bound for the revised SOFIA power board (Corte 4, R3.2).

Supply (+5V_SERVOS): only the B.Cu track segments between J2.1 and the V+ pad of each
PCA9685 module are counted, in series; the +5V copper zones are ignored.
Return (GND): the F.Cu ground pour is replaced by a strip of width W_RET that fits
entirely inside the filled copper (checked on a 0.1 mm raster), plus one thermal spoke
at each end of the path. By Rayleigh's monotonicity principle, deleting copper can only
raise resistance, so both values are upper bounds for the board copper alone (headers,
terminal contact, solder joints and cables are excluded).

usage: python3 power_path_bound.py <SOFIA.kicad_pcb> [out.json]
"""
import heapq, json, math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from sexp import parse

RHO, T_CU = 1.724e-8, 35e-6            # ohm m, m (1 oz copper, same as the baseline)
SHEET = RHO / T_CU                     # ohm per square
W_RET, STEP = 3.0, 0.1                 # mm
SPOKE = (0.5, 0.5)                     # thermal gap (length), bridge width, mm (zone settings)
LIMIT_V = 0.10

def kids(n, name): return [c for c in n if isinstance(c, list) and c and c[0] == name]
def one(n, name):
    k = kids(n, name); return k[0] if k else None

def pads(board):
    out = {}
    for fp in kids(board, 'footprint'):
        at = one(fp, 'at'); x, y = float(at[1]), float(at[2]); rot = math.radians(-float(at[3]) if len(at) > 3 else 0)
        ref = [p[2] for p in kids(fp, 'property') if p[1] == 'Reference'][0]
        for pad in kids(fp, 'pad'):
            net = one(pad, 'net')
            if not net: continue
            pa = one(pad, 'at'); px, py = float(pa[1]), float(pa[2])
            out.setdefault((ref, net[2]), []).append((x + px*math.cos(rot) - py*math.sin(rot), y + px*math.sin(rot) + py*math.cos(rot), float(one(pad, 'size')[1])))
    return out

def supply_path(board, start, goal):
    net = [n for n in kids(board, 'net') if len(n) > 2 and n[2] == '+5V_SERVOS'][0][1]
    segs = []
    for s in kids(board, 'segment'):
        if one(s, 'net')[1] != net: continue
        a = tuple(map(float, one(s, 'start')[1:3])); b = tuple(map(float, one(s, 'end')[1:3]))
        segs.append((a, b, float(one(s, 'width')[1])))
    key = lambda p: (round(p[0], 1), round(p[1], 1))
    graph = {}
    for a, b, w in segs:
        r = SHEET * math.dist(a, b) / w
        graph.setdefault(key(a), []).append((key(b), r, math.dist(a, b), w))
        graph.setdefault(key(b), []).append((key(a), r, math.dist(a, b), w))
    inside = lambda p, pad: abs(p[0] - pad[0]) <= pad[2]/2 and abs(p[1] - pad[1]) <= pad[2]/2
    starts = [k for k in graph if inside(k, start)]; goals = {k for k in graph if inside(k, goal)}
    if not starts or not goals: raise SystemExit('track ends do not land on the pads')
    best, queue = {}, [(0.0, s, ()) for s in starts]
    while queue:
        r, node, path = heapq.heappop(queue)
        if node in best: continue
        best[node] = (r, path)
        if node in goals: return r, path
        for nxt, dr, L, w in graph[node]:
            heapq.heappush(queue, (r + dr, nxt, path + ((round(L, 3), w),)))
    raise SystemExit('no supply path')

def raster(board):
    zone = [z for z in kids(board, 'zone') if one(z, 'net_name')[1] == 'GND'][0]
    polys = [[(float(p[1]), float(p[2])) for p in kids(one(f, 'pts'), 'xy')] for f in kids(zone, 'filled_polygon')]
    xs = [p[0] for q in polys for p in q]; ys = [p[1] for q in polys for p in q]
    x0, y0 = min(xs), min(ys); nx = int((max(xs) - x0)/STEP) + 2; ny = int((max(ys) - y0)/STEP) + 2
    grid = [bytearray(nx) for _ in range(ny)]
    edges = [(q[i], q[(i+1) % len(q)]) for q in polys for i in range(len(q))]
    for j in range(ny):
        yc = y0 + (j + .5)*STEP; cuts = []
        for (ax, ay), (bx, by) in edges:
            if (ay <= yc) != (by <= yc): cuts.append(ax + (yc - ay)*(bx - ax)/(by - ay))
        cuts.sort()
        for c0, c1 in zip(cuts[::2], cuts[1::2]):          # even-odd fill
            for i in range(max(0, int((c0 - x0)/STEP + .5)), min(nx, int((c1 - x0)/STEP + .5))): grid[j][i] = 1
    return grid, x0, y0, nx, ny

def distance(grid, nx, ny):
    INF = 1e9; d = [[0.0 if not grid[j][i] else INF for i in range(nx)] for j in range(ny)]
    nb = [(-1, 0, 1), (0, -1, 1), (-1, -1, math.sqrt(2)), (1, -1, math.sqrt(2))]
    for j in range(ny):                                     # two-pass chamfer distance to empty cells
        for i in range(nx):
            if d[j][i]:
                for di, dj, w in nb:
                    a, b = i + di, j + dj
                    d[j][i] = min(d[j][i], (d[b][a] + w) if 0 <= a < nx and 0 <= b < ny else w)
    for j in reversed(range(ny)):
        for i in reversed(range(nx)):
            if d[j][i]:
                for di, dj, w in nb:
                    a, b = i - di, j - dj
                    d[j][i] = min(d[j][i], (d[b][a] + w) if 0 <= a < nx and 0 <= b < ny else w)
    return d

def return_path(ras, dist, start, goals):
    grid, x0, y0, nx, ny = ras
    half = W_RET/2/STEP + 1.5                               # strip half-width plus raster margin, cells
    ok = lambda i, j: 0 <= i < nx and 0 <= j < ny and dist[j][i] >= half
    cell = lambda p: (int((p[0] - x0)/STEP), int((p[1] - y0)/STEP))
    def entry(pad):                                        # nearest strip cell and its distance to the pad edge
        ci, cj = cell(pad); best = None
        for j in range(max(0, cj - 80), min(ny, cj + 80)):
            for i in range(max(0, ci - 80), min(nx, ci + 80)):
                if ok(i, j):
                    gap = max(0.0, math.dist(((i + .5)*STEP + x0, (j + .5)*STEP + y0), pad[:2]) - pad[2]/2)
                    if best is None or gap < best[0]: best = (gap, (i, j))
        return best
    s_gap, s = entry(start); targets = {}
    for g in goals:
        g_gap, c = entry(g); targets[c] = min(targets.get(c, 1e9), g_gap)
    seen, queue = set(), [(0.0, s)]
    while queue:
        L, (i, j) = heapq.heappop(queue)
        if (i, j) in seen: continue
        seen.add((i, j))
        if (i, j) in targets: return L*STEP, s_gap, targets[(i, j)]
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                if (di or dj) and ok(i + di, j + dj): heapq.heappush(queue, (L + math.hypot(di, dj), (i + di, j + dj)))
    raise SystemExit('no 3 mm return strip')

def main():
    board = parse(Path(sys.argv[1]).read_text())
    P = pads(board); ras = raster(board); dist = distance(ras[0], ras[3], ras[4])
    spoke = SHEET * SPOKE[0] / SPOKE[1]
    j2_v, j2_g = P[('J2', '+5V_SERVOS')][0], P[('J2', 'GND')][0]
    result = {'assumptions': {'rho_ohm_m': RHO, 'copper_um': T_CU*1e6, 'return_strip_mm': W_RET,
              'spoke_gap_mm': SPOKE[0], 'spoke_width_mm': SPOKE[1], 'spokes_per_junction': 1,
              'excluded': 'module headers, terminal contact, solder joints, cables, +5V zones, parallel GND pads'}, 'paths': {}}
    for ref in ('U2', 'U3'):
        r_sup, segs = supply_path(board, j2_v, P[(ref, '+5V_SERVOS')][0])
        L_ret, gap_a, gap_b = return_path(ras, dist, j2_g, P[(ref, 'GND')])
        # Pad-to-strip approach treated as a 0.5 mm wide spoke, plus one spoke per end.
        r_ret = SHEET*L_ret/W_RET + SHEET*(gap_a + gap_b)/SPOKE[1] + 2*spoke
        R = r_sup + r_ret
        result['paths'][ref] = {'supply_segments_mm': segs, 'supply_mohm': round(r_sup*1e3, 3),
            'return_strip_length_mm': round(L_ret, 2), 'return_approach_mm': [round(gap_a, 2), round(gap_b, 2)],
            'return_mohm': round(r_ret*1e3, 3), 'loop_mohm': round(R*1e3, 3), 'current_at_0p10V_A': round(LIMIT_V/R, 1)}
    print(json.dumps(result, indent=1))
    if len(sys.argv) > 2: Path(sys.argv[2]).write_text(json.dumps(result, indent=1) + '\n')

if __name__ == '__main__':
    main()
