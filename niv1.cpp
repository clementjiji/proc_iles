#include "niv1.hpp"

void vieillir(struct ile* ile) {
    for (int i = 0; i < ile -> nb_hab; i++) {
       ile -> liste_hab[i] -> age++;
    }
}

void init_revenu(struct ile* ile) {
    for (int i = 0; i < ile -> nb_hab; i++) {
        if (ile->liste_hab[i] -> age == 18) {
            ile ->liste_hab[i] -> revenu = revenu_min +  ((float)rand()/ (float) RAND_MAX) * (revenu_max-revenu_min);
        }
    }
}

/*void maj_gini(struct ile* ile) {
    double e = 0.0;
    double m = 0.0;
    
    if (ile->nb_hab == 0) {
        return;
    }
    for (int i = 0; i < ile -> nb_hab; i++) {
        for (int j = 0; j < ile -> nb_hab; j++) {
            if (ile->liste_hab[i]->revenu > ile->liste_hab[j]->revenu) {
                e += ile->liste_hab[i]->revenu - ile->liste_hab[j]->revenu;
            } else {
                e += ile->liste_hab[j]->revenu- ile->liste_hab[i]->revenu;
            }
        }
        m += ile->liste_hab[i]->revenu; 
    }
    if (m == 0.0) {
        ile -> gini = 0.0;
    } else {
        e = e * (1.0/((ile->nb_hab)*(ile->nb_hab)));
        m = m * (1.0/(ile->nb_hab));
        ile->gini = e/(2*m);
    }
}*/
static int comparer_double(const void* a, const void* b) {
    double x = *(const double*)a;
    double y = *(const double*)b;
    if (x < y) {
        return -1;
    }
    if (x > y) {
        return 1;
    }
    return 0;
}

void maj_gini(struct ile* ile) {

    if (ile->nb_hab == 0) {
        return;
    }

    double* lr = (double*)malloc(ile->nb_hab * sizeof(double));
    double m = 0.0;

    for (int i = 0; i < ile->nb_hab; i++) {
        lr[i] = ile->liste_hab[i]->revenu;
        m += lr[i];
    }

    if (m == 0.0) {
        ile->gini = 0.0;
        free(lr);
        return;
    }

    qsort(lr, ile->nb_hab, sizeof(double), comparer_double);

    double s = 0.0;
    for (int k = 1; k <= ile->nb_hab; k++) {
        s = s + (2.0 * k - (ile->nb_hab) - 1) * lr[k - 1];
    }

    ile->gini = s / ((double)ile->nb_hab * m);
    free(lr);
}

void index_revenu(struct ile* ile) {
    float inf = ile->inflation; 

    for (int i = 0; i < ile->nb_hab; i++) {
        if (ile->liste_hab[i]->age >= 18) {
            ile->liste_hab[i]->revenu = ile->liste_hab[i]->revenu*(1.0+(inf/100));
        }
    }
}

void renouv_population(struct ile* ile){
    int c = rand() % 6;
    int l = ((ile->nb_hab) * c) / 100;
     
    if (ile->nb_hab == 0) {
        return;
    }

    int *died = (int *)calloc(ile->nb_hab, sizeof(int));

    for (int i = 0; i < l; i++) {
        int j = rand() % (ile->nb_hab);
        while (died[j]) {
            j = rand() % (ile->nb_hab);
        }
        died[j] = 1;

        free(ile->liste_hab[j]);
        ile->liste_hab[j] = creation_habitant(ile->nom, ile->next_id++);
        ile->liste_hab[j]->age = 0;
        ile->liste_hab[j]->revenu = 0;
    }
    free(died);
}
void ev_niv1(struct ile* ile) {
    vieillir(ile);
    init_revenu(ile);
    index_revenu(ile); //on prend d'abord en compte l'inflation puis on calcule le coefficient de gini
    maj_gini(ile);
    
    renouv_population(ile);
}