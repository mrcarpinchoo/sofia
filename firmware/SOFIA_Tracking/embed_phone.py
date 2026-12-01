"""Copia phone.html dentro de phone_page.h para que el ESP32 la sirva.

Uso (en esta carpeta):  python embed_phone.py
Después vuelve a cargar SOFIA_Tracking.ino. No edites phone_page.h a mano.
"""
from pathlib import Path

HERE = Path(__file__).resolve().parent
DELIMITER = "SOFIA_PAGE"

html = (HERE / "phone.html").read_text(encoding="utf-8")
if f"){DELIMITER}\"" in html:
    raise SystemExit(f'phone.html no puede contener ){DELIMITER}"')

header = (
    "// Generado por embed_phone.py a partir de phone.html. No editar a mano.\n"
    "#pragma once\n"
    f'const char PHONE_PAGE[] PROGMEM = R"{DELIMITER}({html}){DELIMITER}";\n'
)
(HERE / "phone_page.h").write_text(header, encoding="utf-8", newline="\n")
print(f"phone_page.h: {len(html.encode('utf-8'))} bytes de página")
