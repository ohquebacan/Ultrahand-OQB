#!/usr/bin/env python3
"""Compila pantallas.cpp y dibuja cada página, junto al mockup y en cada tema.
Uso: comparar.py <carpeta de salida> [carpeta de mockups]   (necesita Pillow)"""
import pathlib, subprocess, sys
from PIL import Image
AQUI = pathlib.Path(__file__).resolve().parent; RAIZ = AQUI.parent.parent
sal = pathlib.Path(sys.argv[1]).resolve(); sal.mkdir(parents=True, exist_ok=True)
subprocess.run(["c++","-std=c++20","-O1","-w","-fsanitize=address,undefined",str(AQUI/"pantallas.cpp"),"-o",str(sal/"pantallas")], check=True)
def pinta(tema, *cual):
    f = sal/"t.rgb"; subprocess.run([str(sal/"pantallas"), str(RAIZ/"themes"/f"{tema}.ini"), str(f), *map(str, cual)], check=True)
    return Image.frombytes("RGB", (448,720), f.read_bytes())
todas = ("inicio","sinjuego","vacio","paquetes","controles","fijado","tema","barras","paquete")
paginas = (("ajustes",0,0),("ajustes",302,10),("mas",0,0),("mas",542,7),("overlay",0,0),("avisos",0,0),("barra",0,0),("barra",192,9),("aspecto",0,0),("aspecto",372,11),("sistema",0,0),("herramientas",0,0),("raras",0,0),("raras",172,10))
def tira(nombre, piezas, columnas):
    t = Image.new("RGB", (columnas*468, -(-len(piezas)//columnas)*740), "#777")
    for i, im in enumerate(piezas): t.paste(im, ((i%columnas)*468, (i//columnas)*740))
    t.save(sal/nombre)
tira("paginas.png", [pinta("Verde OQB", c) for c in todas], 4)
tira("ajustes.png", [pinta("Miami", *c) for c in paginas], 4)
tira("ajustes-en.png", [pinta("Miami", *c, "en") for c in paginas], 4)
if len(sys.argv) > 2:
    m = lambda n: Image.open(pathlib.Path(sys.argv[2])/f"{n}.png").convert("RGB").crop((0,0,896,1440)).resize((448,720), Image.BOX)
    tira("comparar.png", [m("1-inicio"), pinta("Verde OQB","inicio"), m("4-ajustes"), pinta("Verde OQB","ajustes",0,0)], 4)
temas = ["Verde OQB","Ambar","Bosque","Grafito","Amatista","Rojo","Neon","Lima","Oscuro","Miami"]
for cual in ("inicio","tema"): tira(f"temas-{cual}.png", [pinta(n, cual) for n in temas], 5)
