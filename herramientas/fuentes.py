#!/usr/bin/env python3
"""Recorta las letras a los caracteres latinos y las guarda en source/oqb_fuentes.hpp.
Uso: python3 herramientas/fuentes.py   (necesita fonttools)"""
import io, pathlib
from fontTools import subset, ttLib
RAIZ = pathlib.Path(__file__).resolve().parent.parent
LATIN = [*range(0x20,0x7F), *range(0xA0,0x180), 0x2013,0x2014,0x2018,0x2019,0x201C,0x201D,0x2022,0x2026,0x20AC,0x2122]
FLECHAS = [0x25B2,0x25B6,0x25BC,0x25C0,0x2190,0x2191,0x2192,0x2193]
def recorta(nombre, codigos):
    f = ttLib.TTFont(RAIZ/"herramientas/fuentes"/nombre)
    o = subset.Options(); o.hinting = False; o.layout_features = ["kern"]; o.name_IDs = [0,1,2,13,14]; o.notdef_outline = True
    s = subset.Subsetter(o); s.populate(unicodes=codigos); s.subset(f)
    b = io.BytesIO(); f.save(b)
    print(nombre, len(b.getvalue()), "bytes;", "flechas:", [hex(c) for c in FLECHAS if c in f.getBestCmap()])
    return b.getvalue()
salida = ["// Generado por herramientas/fuentes.py: no editar a mano.",
          "// Instrument Sans y JetBrains Mono, licencia SIL Open Font License 1.1",
          "// (textos completos en herramientas/fuentes/OFL-*.txt).", "#pragma once", "namespace oqb::fuentes {"]
for var, nombre in (("media","instrument_sans_medium.ttf"),("negrita","instrument_sans_semibold.ttf"),("mono","jetbrains_mono_medium.ttf")):
    d = recorta(nombre, LATIN + FLECHAS)
    salida.append(f"alignas(4) inline constexpr unsigned char {var}[{len(d)}] = {{")
    salida += [",".join(map(str, d[i:i+32]))+"," for i in range(0, len(d), 32)]
    salida.append("};")
(RAIZ/"source/oqb_fuentes.hpp").write_text("\n".join(salida)+"\n}\n", encoding="utf-8")
