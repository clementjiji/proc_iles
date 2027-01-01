#include "kmeans_central.hpp"
#include "niv3.hpp"
#include <mpi.h>
#include <omp.h>
#include <vector>
#include <limits>
#include <algorithm>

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

    MPI_Gatherv(vecteurs_locaux.data(), 3 * nb_locales, MPI_FLOAT,vecteurs_globaux.data(), counts.data(), displs.data(),MPI_FLOAT, root, comm);

    std::vector<int> categories_globales;

    if(rang == root){
        float gini_min = std::numeric_limits<float>::max();
        float gini_max = std::numeric_limits<float>::lowest();
        float rev_min = std::numeric_limits<float>::max();
        float rev_max = std::numeric_limits<float>::lowest();
        float age_min = std::numeric_limits<float>::max();
        float age_max = std::numeric_limits<float>::lowest();

        #pragma omp parallel for reduction(min:gini_min,rev_min,age_min) reduction(max:gini_max,rev_max,age_max)

        for(int i=0;i<m->nb_iles;i++){
            gini_min = std::min(gini_min,vecteurs_globaux[3*i]);
            gini_max = std::max(gini_max,vecteurs_globaux[3*i]);
            rev_min = std::min(rev_min,vecteurs_globaux[3*i+1]);
            rev_max = std::max(rev_max,vecteurs_globaux[3*i+1]);
            age_min = std::min(age_min,vecteurs_globaux[3*i+2]);
            age_max = std::max(age_max,vecteurs_globaux[3*i+2]);

        }

        #pragma omp parallel for
        for (int i = 0; i < m->nb_iles; i++) {

            if (gini_max == gini_min) {
                vecteurs_globaux[3*i] = 0;
            } else {
                vecteurs_globaux[3*i] =
                    (vecteurs_globaux[3*i] - gini_min) / (gini_max - gini_min);
            }

            if (rev_max == rev_min) {
                vecteurs_globaux[3*i+1] = 0;
            } else {
                vecteurs_globaux[3*i+1] =
                    (vecteurs_globaux[3*i+1] - rev_min) / (rev_max - rev_min);
            }

            if (age_max == age_min) {
                vecteurs_globaux[3*i+2] = 0;
            } else {
                vecteurs_globaux[3*i+2] =
                    (vecteurs_globaux[3*i+2] - age_min) / (age_max - age_min);
            }
        }


        float c[3][3];
        std::vector<int> affectation(m->nb_iles,-1);

        for(int k=0;k<3;k++){
            int position = displs[proprio_v[k]]+3*(k/size);

            for(int d=0;d<3;d++){
                c[k][d] = vecteurs_globaux[position+d];
            }
        }

        for(int it=0;it<100;it++){
            float somme[3][3];
            somme[0][0] = 0;
            somme[0][1] = 0;
            somme[0][2] = 0;
            somme[1][0] = 0;
            somme[1][1] = 0;
            somme[1][2] = 0;
            somme[2][0] = 0;
            somme[2][1] = 0;
            somme[2][2] = 0;

            int cpt[3];

            cpt[0] = 0;
            cpt[1] = 0;
            cpt[2] = 0;

            int change = 0;


            #pragma omp parallel for reduction(+:somme,cpt) reduction(max:change)

            for(int i=0;i<m->nb_iles;i++){
                int g = centre_le_plus_proche(&vecteurs_globaux[3*i], c);

                if (g != affectation[i]) {
                    change = 1;
                }

                affectation[i] = g;
                cpt[g]++;

                for (int d = 0; d < 3; d++) {
                    somme[g][d] += vecteurs_globaux[3*i + d];
                }
            }

            for (int k = 0; k < 3; k++) {
                if (cpt[k] > 0) {
                    for (int d = 0; d < 3; d++) {
                        c[k][d] = somme[k][d] / cpt[k];
                    }
                }
            }

            if (change == 0) {
                break;
            }
        }

        int categorie[3];

        classification_clusters(c, categorie);

        categories_globales.resize(m->nb_iles);

        for (int i = 0; i < m->nb_iles; i++) {
            categories_globales[i] = categorie[affectation[i]];
        }

        for (int p = 0; p < size; p++) {
            displs[p] /= 3;
        }
    }

    std::vector<int> categories_locales(nb_locales);

    MPI_Scatterv(categories_globales.data(), nb_par_proc.data(), displs.data(), MPI_INT,
                 categories_locales.data(), nb_locales, MPI_INT, root, comm);

    for (int j = 0; j < nb_locales; j++) {
        int indice = iles_locales[j];

        applique_categorie(m->mes_iles[indice],
                        categories_locales[j]);
    }
}
