import subprocess, re, sys
import pandas as pd

fichier = sys.argv[1]
sortie = sys.argv[2]
annees = 50
nps = [1, 2, 4]
reps = 5

lignes = []
for r in range(reps):
    for np_ in nps:
        out = subprocess.run(
            ["mpirun", "-np", str(np_), "./projet", fichier, "0", str(annees)],
            capture_output=True, text=True).stdout
        p = re.search(r"niv1=([\d.eE+-]+) niv2=([\d.eE+-]+) niv3=([\d.eE+-]+)", out)
        t = re.search(r"ans : ([\d.eE+-]+) s", out)
        lignes.append({"np": np_, "run": r,
                       "niv1": float(p.group(1)), "niv2": float(p.group(2)),
                       "niv3": float(p.group(3)), "total": float(t.group(1))})
        print(lignes[-1], flush=True)

df = pd.DataFrame(lignes)
df.to_csv(sortie, index=False)
med = df.groupby("np").median().drop(columns="run")
med["speedup"] = med.loc[1, "total"] / med["total"]
med["efficacite"] = med["speedup"] / med.index
print(med)
print("\nDispersion (max/min du total par np) :")
print(df.groupby("np")["total"].agg(lambda s: s.max() / s.min()))