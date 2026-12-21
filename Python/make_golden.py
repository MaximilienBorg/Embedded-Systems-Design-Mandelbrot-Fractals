# Regenere le fichier de reference golden_320x240_100.txt a partir du code
# EXACT de la premiere cellule du notebook original (fonction compute()).
# Usage : python make_golden.py mandelbrotSoft.ipynb
import json
import sys
import time
import numpy as np

nb_path = sys.argv[1] if len(sys.argv) > 1 else "mandelbrotSoft.ipynb"
nb = json.load(open(nb_path, encoding="utf-8"))
exec("".join(nb["cells"][0]["source"]))          # definit compute()

t0 = time.perf_counter()
result = compute(320, 240, 100, -2.0, 1.0, -1.2, 1.2)
dt = time.perf_counter() - t0

np.savetxt("golden_320x240_100.txt", result.flatten(), fmt="%d")
print(f"compute() : {dt:.3f} s, forme {result.shape}")
print(f"somme des iterations = {result.sum()}, pixels non echappes = {np.sum(result == 100)}")
print("golden_320x240_100.txt ecrit (une valeur par ligne, ordre ligne par ligne)")
