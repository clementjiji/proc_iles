# proc_iles


# Compilation
make 
make clean

# Exécution 
mpirun -np <nb_procs> ./projet <file> <root> [années]

`<nb_procs>` : nombre de processus MPI
`<fichier>` : description du monde (ex. `monde100.txt`)
`<root>` : rang du processus qui lit le fichier (entre 0 et nb_procs-1)
`[années]` : nombre d'itérations simulées (10 par défaut)

Exemple :
mpirun -np 4 ./projet monde500.txt 0 50

## Parallélisation
-Le root s'occupe de lire le fichier et le diffuse avec MPI_Bcast
-Répartition cyclique: l'ile 'i' appartient au processus 'i % nb_procs'

## Fichiers
- `main.cpp` : lecture, répartition, boucle de simulation
- `monde.cpp/.hpp` : structures et création des habitants
- `niv1.cpp/.hpp`, `niv2.cpp/.hpp`, `niv3.cpp/.hpp` : règles d'évolution
- `monde1.txt`, `monde100.txt`, `monde500.txt` : mondes de test
- `mesure.py`, `c.py` : mesures de temps et graphiques

## Mesures
python3 mesure.py monde500.txt resultats.csv
python3 c.py resultats.csv

