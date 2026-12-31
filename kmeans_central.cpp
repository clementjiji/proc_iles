#include "niv3.hpp"
#include <mpi.h>
#include <omp.h>
#include <vector>

void ev_niv3_central(struct monde* m, const int* proprio_v,
                     int root, MPI_Comm comm) {

    int rang, size;

    MPI_Comm_rank(comm, &rang);
    MPI_Comm_size(comm, &size);

    if (m->nb_iles < 3) {
        return;
    }

    std::vector<int> iles_locales;

    for(int i=0;i<m->nb_iles;i++){
        if(proprio_v[i] == rang){
            iles_locales.push_back(i);
        }
    }

    int nb_locales = (int) iles_locales.size();

    std::vector<float> vecteurs_locaux(3 * nb_locales);

    #pragma omp parallel for
    for(int j=0;j<nb_locales;j++){
        int indice = iles_locales[j];
        i_vector(m->mes_iles[indice],&vecteurs_locaux[3*j]);
    }

    std::vector<int> nb_par_proc;

    if(rang==root){
        nb_par_proc.resize(size);
    }

    MPI_Gather(&nb_locales, 1, MPI_INT,nb_par_proc.data(),1,MPI_INT,root,comm);

    std::vector<int>counts;
    std::vector<int>displs;

    if(rang == root){
        counts.resize(size);
        displs.resize(size);

        displs[0] = 0;
        
        for(int i=0;i<size;i++){
            counts[i] = 3*nb_par_proc[i];
            if(i>0){
                displs[i] = displs[i-1] + counts[i-1];
            }
            
        }
    }

    std::vector<float>vecteurs_globaux;

    if(rang == root){
        vecteurs_globaux.resize(3 * m->nb_iles);
    }

    MPI_Gathery(&)

}



