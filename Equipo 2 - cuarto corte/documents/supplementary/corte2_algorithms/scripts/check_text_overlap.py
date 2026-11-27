#!/usr/bin/env python3
"""Layout check: reports overlapping words (>=3 letters) on the pages of a PDF.
Usage: pdftotext -bbox main.pdf /tmp/bbox.html && python3 scripts/check_text_overlap.py /tmp/bbox.html [pages_to_skip...]
Pages that embed clipped pages of the first-cut PDF (Figs. 1-2) contain hidden text and should be skipped."""
import re, sys, html
src = sys.argv[1]; skip = {int(x) for x in sys.argv[2:]}
txt = open(src, encoding='utf-8').read(); pages = re.split(r'<page ', txt)[1:]
isw = lambda w: len(re.sub(r'[^A-Za-z]', '', w)) >= 3
tot = 0
for pn, pg in enumerate(pages, 1):
    if pn in skip: continue
    ws = [(float(a), float(b), float(c), float(d), html.unescape(w)) for a, b, c, d, w in re.findall(r'<word xMin="([\d.]+)" yMin="([\d.]+)" xMax="([\d.]+)" yMax="([\d.]+)">(.*?)</word>', pg)]
    ws = [w for w in ws if isw(w[4])]; hits = []
    for i in range(len(ws)):
        x0, y0, x1, y1, w = ws[i]
        for j in range(i + 1, len(ws)):
            a0, b0, a1, b1, v = ws[j]; ox = min(x1, a1) - max(x0, a0); oy = min(y1, b1) - max(y0, b0)
            if ox > 1.5 and oy > 3:
                small = min((x1 - x0) * (y1 - y0), (a1 - a0) * (b1 - b0))
                if small > 0 and ox * oy / small > 0.2: hits.append((w, v, round(x0), round(y0)))
    if hits: tot += len(hits); print('page', pn, len(hits), hits[:8])
print('total real-word overlaps:', tot)
