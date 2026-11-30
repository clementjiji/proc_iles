# proc_iles

# Un monde imaginaire (MPI)


# Compilation
make 
make clean

# Exécution 
mpirun -np <nb_procs> ./projet <file> <root> [années]

## Parallélisation
-Le root s'occupe de lire le fichier et le diffuse avec MPI_Bcast
-Répartition cyclique: l'ile 'i' appartient au processus 'i % nb_procs'

