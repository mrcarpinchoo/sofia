#!/usr/bin/env python3
"""Audit of the HTML's OWN code (from 'const SOFIA_K' to the end; the embedded three.js is excluded)
for persistence, network upload and recording calls. Pattern search only: MediaPipe/three.js internals are NOT audited."""
import re, json, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
s = open(os.path.join(ROOT, 'source/SOFIA_Camara_Tracking/SOFIA_Camara_TRACK.html'), encoding='utf-8', errors='replace').read()
app = s[s.index('const SOFIA_K = (() => {'):]
pats = {'localStorage': r'localStorage', 'sessionStorage': r'sessionStorage', 'indexedDB': r'indexedDB',
        'fetch(': r'\bfetch\(', 'XMLHttpRequest': r'XMLHttpRequest', 'sendBeacon': r'sendBeacon', 'WebSocket': r'WebSocket',
        'MediaRecorder (page recording, user-triggered)': r'new MediaRecorder', 'getDisplayMedia (tab capture)': r'getDisplayMedia',
        'Blob download (CSV/video, user-triggered)': r'download\(new Blob', 'dynamic import() of MediaPipe SDK': r"import\('https://cdn"}
res = {k: len(re.findall(v, app)) for k, v in pats.items()}
res['in_memory_row_buffer_max'] = int(re.search(r'rows\.length>(\d+)', app).group(1))
res['csv_header_fields'] = re.search(r"const header=\[(.*?)\];", app).group(1).replace("'", '').split(',')
json.dump(res, open(os.path.join(ROOT, 'results/html_storage_audit.json'), 'w'), indent=2); print(json.dumps(res, indent=1))
