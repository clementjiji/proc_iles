#include "niv3.hpp"
#include <mpi.h>
#include <limits>
#include <algorithm> 

float revenu_moyen(struct ile* ile) {
    float s = 0.0;
    if (ile->nb_hab == 0) {
        return 0.0;
    }
    for (int i = 0; i < ile->nb_hab; i++) {
        s += ile->liste_hab[i]->revenu;
    }
    return s/ile->nb_hab;
}

float age_moyen(struct ile* ile){
    float a = 0;
    if (ile->nb_hab == 0) {
        return 0.0;
    }
    for (int i = 0; i < ile->nb_hab; i++) {
        a += ile->liste_hab[i]->age;
    }
    return a/ile->nb_hab;
}

void i_vector(struct ile* ile, float v[3]) {
    v[0] = ile->gini;
    v[1] = revenu_moyen(ile);
    v[2] = age_moyen(ile);
}

float distance_au_carre(const float* a, const float* b) {
    float d = 0.0;
    for (int i = 0; i < 3; i++) {
        float moins = a[i]-b[i];
        d = d + (moins*moins);
    }
    return d;
}

int centre_le_plus_proche(const float* v, float c[3][3]) {

    float a1 = distance_au_carre(v, c[0]);
    float a2 = distance_au_carre(v, c[1]);
    float a3 = distance_au_carre(v, c[2]);
    
    if (a1 <= a2 && a1 <= a3) {
        return 0;
    } else if (a2 <= a3) {
        return 1;
    } else {
        return 2;
    }
}

void applique_categorie(struct ile* ile, int cat) {
    if (cat == 1) {
        ile->inflation -= 0.5;
    } else if (cat == 3) {
        ile->inflation += 0.5;
    } else {
        return;
    }
}
//Pour le moment je fais ça séparemment puis ensuite je les mets dans une seule grosse fonction
void calcul_vecteurs(struct monde* m, const int* proprio_v, int rang, float* v) {
    for (int i = 0; i < m->nb_iles; i++) {
        if (proprio_v[i] == rang) {
            i_vector(m->mes_iles[i], &v[3*i]);
        }
    }
}

void normaliser(struct monde* m, const int* proprio_v, int rang, float* v, MPI_Comm comm) {
    float gini_min = std::numeric_limits<float>::max();
    float gini_max = -std::numeric_limits<float>::max();
    float rev_min = std::numeric_limits<float>::max();
    float rev_max = -std::numeric_limits<float>::max();
    float age_min = std::numeric_limits<float>::max();
    float age_max = -std::numeric_limits<float>::max();

    for (int i = 0; i < m->nb_iles; i++) {
        if(proprio_v[i] == rang) {
            gini_min = std::min(gini_min,v[3*i]);
            gini_max = std::max(gini_max,v[3*i]);
            rev_min = std::min(rev_min,v[3*i+1]);
            rev_max = std::max(rev_max,v[3*i+1]);
            age_min = std::min(age_min,v[3*i+2]);
            age_max = std::max(age_max,v[3*i+2]);
        }
    }
    MPI_Allreduce(MPI_IN_PLACE,&gini_min,1,MPI_FLOAT,MPI_MIN,comm);
    MPI_Allreduce(MPI_IN_PLACE,&gini_max,1,MPI_FLOAT,MPI_MAX,comm);
    MPI_Allreduce(MPI_IN_PLACE,&rev_min,1,MPI_FLOAT,MPI_MIN,comm);
    MPI_Allreduce(MPI_IN_PLACE,&rev_max,1,MPI_FLOAT,MPI_MAX,comm);
    MPI_Allreduce(MPI_IN_PLACE,&age_min,1,MPI_FLOAT,MPI_MIN,comm);
    MPI_Allreduce(MPI_IN_PLACE,&age_max,1,MPI_FLOAT,MPI_MAX,comm);

    for (int j = 0; j < m->nb_iles; j++) {
        if (proprio_v[j] == rang) {
            if (gini_max == gini_min) {
                v[3*j] = 0.0;
            } else {
                v[3*j] = (v[3*j]-gini_min)/(gini_max-gini_min);
            }
            if (rev_max == rev_min) {
                v[3*j+1] = 0.0;
            } else {
                v[3*j+1] = (v[3*j+1]-rev_min)/(rev_max-rev_min);
            }
            if (age_max == age_min) {
                v[3*j+2] = 0.0;
            } else {
                v[3*j+2] = (v[3*j+2]-age_min)/(age_max-age_min);
            }            
        }
    }
}

void kmeans(struct monde* m, const int* proprio_v, int rang, const float* v,
            float c[3][3], int* affectation, MPI_Comm comm) {

    // BLOC 1 : initialisation des centres (îles 0, 1 et 2)
    for (int k = 0; k < 3; k++) {
        for (int d = 0; d < 3; d++) {
            c[k][d] = 0.0f;
        }
    }
    for (int k = 0; k < 3; k++) {
        if (proprio_v[k] == rang) {
            c[k][0] = v[3*k];
            c[k][1] = v[3*k+1];
            c[k][2] = v[3*k+2];
        }
    }
    // tous les processus appellent cette réduction
    MPI_Allreduce(MPI_IN_PLACE, &c[0][0], 9, MPI_FLOAT, MPI_SUM, comm);

    // BLOC 2 : boucle principale
    for (int i = 0; i < m->nb_iles; i++) {
        affectation[i] = -1;
    }

    for (int it = 0; it < 100; it++) {
        float somme[3][3] = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
        int cpt[3] = {0, 0, 0};
        int change = 0;

        // affectation locale
        for (int i = 0; i < m->nb_iles; i++) {
            if (proprio_v[i] == rang) {
                int g = centre_le_plus_proche(&v[3*i], c);
                if (g != affectation[i]) {
                    change = 1;
                }
                affectation[i] = g;
                cpt[g]++;
                for (int d = 0; d < 3; d++) {
                    somme[g][d] += v[3*i + d];
                }
            }
        }

        // réductions : appelées par TOUS les processus
        MPI_Allreduce(MPI_IN_PLACE, &somme[0][0], 9, MPI_FLOAT, MPI_SUM, comm);
        MPI_Allreduce(MPI_IN_PLACE, cpt, 3, MPI_INT, MPI_SUM, comm);
        MPI_Allreduce(MPI_IN_PLACE, &change, 1, MPI_INT, MPI_MAX, comm);

        // recalcul des centres (groupe vide : on garde l'ancien centre)
        for (int k = 0; k < 3; k++) {
            if (cpt[k] > 0) {
                for (int d = 0; d < 3; d++) {
                    c[k][d] = somme[k][d] / cpt[k];
                }
            }
        }

        // décision identique sur tous les processus
        if (change == 0) {
            break;
        }
    }
}

void classification_clusters(float c[3][3], int categorie[3]) {
    if (c[0][0] >= c[1][0] && c[0][0] >= c[2][0]) {
        if (c[1][0] >= c[2][0]) {
            categorie[0] = 1;
            categorie[1] = 2;
            categorie[2] = 3;
        } else {
            categorie[0] = 1;
            categorie[1] = 3;
            categorie[2] = 2;
        }
    } else if (c[1][0] >= c[2][0]) {
        if (c[0][0] >= c[2][0]) {
            categorie[0] = 2;
            categorie[1] = 1;
            categorie[2] = 3;
        } else {
            categorie[0] = 3;
            categorie[1] = 1;
            categorie[2] = 2;
        }
    } else {
        if (c[0][0] >= c[1][0]) {
            categorie[0] = 2;
            categorie[1] = 3;
            categorie[2] = 1;
        } else {
            categorie[0] = 3;
            categorie[1] = 2;
            categorie[2] = 1;
        }
    }
}

void ev_niv3(struct monde* m, const int* proprio_v, int annee, MPI_Comm comm) {

    int rang;
    MPI_Comm_rank(comm, &rang);
    
    if (m->nb_iles < 3) {
        return;
    }

    float* v = (float*) calloc(3 * m->nb_iles, sizeof(float));
    int* affectation = (int*) malloc(m->nb_iles * sizeof(int));
    float c[3][3];
    int categorie[3];

    for(int i = 0; i < m->nb_iles; i++) {
        affectation[i] = -1;
    }

    calcul_vecteurs(m, proprio_v, rang, v);
    normaliser(m, proprio_v, rang, v, comm);
    kmeans(m, proprio_v, rang, v, c, affectation, comm);
    classification_clusters(c, categorie);

    for (int i = 0; i < m->nb_iles; i++) {
        if (proprio_v[i] == rang) {
            applique_categorie(m->mes_iles[i], categorie[affectation[i]]);
        }
    }
    free(v);
    free(affectation);
}

