import sys
import pandas as pd
import matplotlib.pyplot as plt

# usage : python3 courbes.py v1_monde500.csv [v2_monde500.csv]
fichiers = sys.argv[1:]
noms = ["v1 (un message par pont)", "v2 (ghosts)"]

fig, ax = plt.subplots(1, 3, figsize=(15, 4))

for f, nom in zip(fichiers, noms):
    df = pd.read_csv(f)
    med = df.groupby("np").median().drop(columns="run")
    speedup = med.loc[1, "total"] / med["total"]
    ax[0].plot(med.index, med["total"], "o-", label=nom)
    ax[1].plot(med.index, speedup, "o-", label=nom)

ax[1].plot(med.index, med.index, "--", color="gray", label="idéal")
ax[0].set_title("Temps total"); ax[0].set_ylabel("secondes")
ax[1].set_title("Speedup")
for a in ax[:2]:
    a.set_xlabel("nombre de processus"); a.grid(True); a.legend()

df = pd.read_csv(fichiers[0])
med = df.groupby("np").median().drop(columns="run")
x = med.index.astype(str)
ax[2].bar(x, med["niv1"], label="niveau 1")
ax[2].bar(x, med["niv2"], bottom=med["niv1"], label="niveau 2")
ax[2].bar(x, med["niv3"], bottom=med["niv1"] + med["niv2"], label="niveau 3")
ax[2].set_title("Temps par phase"); ax[2].set_xlabel("nombre de processus")
ax[2].legend()

plt.tight_layout()
plt.savefig(fichiers[0].replace(".csv", ".png"), dpi=200)