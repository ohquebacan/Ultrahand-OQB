#!/usr/bin/env python3
"""Compila pantallas.cpp y dibuja cada página, junto al mockup y en cada tema.
Uso: comparar.py <carpeta de salida> [carpeta de mockups]   (necesita Pillow)"""
import pathlib, subprocess, sys
from PIL import Image
AQUI = pathlib.Path(__file__).resolve().parent; RAIZ = AQUI.parent.parent
sal = pathlib.Path(sys.argv[1]).resolve(); sal.mkdir(parents=True, exist_ok=True)
subprocess.run(["c++","-std=c++20","-O1","-w","-fsanitize=address,undefined",str(AQUI/"pantallas.cpp"),"-o",str(sal/"pantallas")], check=True)
def pinta(tema, cual):
    f = sal/"t.rgb"; subprocess.run([str(sal/"pantallas"), str(RAIZ/"themes"/f"{tema}.ini"), str(f), cual], check=True)
    return Image.frombytes("RGB", (448,720), f.read_bytes())
todas = ("inicio","sinjuego","vacio","paquetes","controles","ajustes","tema","barras","paquete")
def tira(nombre, piezas, columnas):
    t = Image.new("RGB", (columnas*468, -(-len(piezas)//columnas)*740), "#777")
    for i, im in enumerate(piezas): t.paste(im, ((i%columnas)*468, (i//columnas)*740))
    t.save(sal/nombre)
tira("paginas.png", [pinta("Verde OQB", c) for c in todas], 4)
if len(sys.argv) > 2:
    m = lambda n: Image.open(pathlib.Path(sys.argv[2])/f"{n}.png").convert("RGB").crop((0,0,896,1440)).resize((448,720), Image.BOX)
    tira("comparar.png", [m("1-inicio"), pinta("Verde OQB","inicio"), m("4-ajustes"), pinta("Verde OQB","ajustes")], 4)
temas = ["Verde OQB","Ambar","Bosque","Grafito","Amatista","Rojo","Neon","Lima","Oscuro","Miami"]
for cual in ("inicio","tema"): tira(f"temas-{cual}.png", [pinta(n, cual) for n in temas], 5)
