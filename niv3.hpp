#ifndef NIVEAU3_HPP
#define NIVEAU3_HPP

#include "monde.hpp"
#include <mpi.h>

float revenu_moyen(struct ile* ile);
float age_moyen(struct ile* ile);
void i_vector(struct ile* ile, float v[3]);
float distance_au_carre(const float* a, const float* b);
int centre_le_plus_proche(const float* v, float c[3][3]);
void applique_categorie(struct ile* ile, int cat);

void calcul_vecteurs(struct monde* m, const int* proprio_v, int rang, float* v);
void normaliser(struct monde* m, const int* proprio_v, int rang, float* vec, MPI_Comm comm);
void kmeans(struct monde* m, const int* proprio_v, int rang, const float* v, float c[3][3], int* affectation, MPI_Comm comm);
void classification_clusters(float c[3][3], int categorie[3]);
void ev_niv3(struct monde* m, const int* proprio_v, int annee, MPI_Comm comm);

#endif