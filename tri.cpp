#include <iostream>
#include <vector>
#include <string>
#include <ctime>

#include "monde.hpp"
#include "tri.hpp"



void fusionner(float* t, float* tmp, int m, int n) {
    int i = 0;
    int j = m;

    for (int l = 0; l < n; l++) {
        if ((j >= n ||t[i] <= t[j]) && i < m) {
            tmp[l] = t[i];
            i = i + 1;
        } else {
            tmp[l] = t[j];
            j = j + 1;
        }
    }

    for (int z = 0; z < n; z++) {
        t[z] = tmp[z];
    }
}

void tri_fusion(float* t, float* tmp, int n, int s) {
    if (n == 0 || n == 1) {
        return;
    }
    int m = 0;
    if (n % 2 == 0) {
        m = n/2;
    } else {
        m = n/2+1;
    }

    #pragma omp task if(n > s)
    tri_fusion(t,tmp,m,s);

    tri_fusion(t+m,tmp+m,n-m,s);

    #pragma omp taskwait
    fusionner(t,tmp,m,n); 
}

void launch_tri_fusion(float* t, float* tmp, int n, int s) {
    #pragma omp parallel
    #pragma omp single
    tri_fusion(t,tmp,n,s);
}

int partitionner(float* t, float* tmp, int n) {
    float pivot = t[n-1];
    int l = 0;

    for (int i = 0; i < n-1; i++) {
        if (t[i] < pivot) {
            tmp[l] = t[i];
            l++;
        }
    }
    int pos = l;
    tmp[l] = pivot;
    l++;
    for (int j = 0; j < n-1; j++) {
        if (t[j] >= pivot) {
            tmp[l] = t[j];
            l++;
        }
    }

    for (int z = 0; z < n; z++) {
        t[z] = tmp[z];
    }
    return pos;
}

void tri_rapide(float* t, float* tmp, int n, int s) {
    if (n == 0 || n == 1) {
        return;
    }

    int pos = partitionner(t,tmp,n);
    #pragma omp task if(n > s)
    tri_rapide(t,tmp,pos,s);
    #pragma omp task if(n > s)
    tri_rapide(t+pos+1,tmp+pos+1,n-pos-1,s);
}

void launch_tri_rapide(float* t, float* tmp, int n, int s) {
    #pragma omp parallel
    #pragma omp single
    tri_rapide(t,tmp,n,s);
}

float mediane_adultes(const struct ile* ile, float*t, float* tmp, int s) {
    int l = 0;
    for(int i = 0; i < ile->nb_hab; i++) {
        if(ile->liste_hab[i]->age >= 18) {
            t[l] = ile->liste_hab[i]->revenu;
            l++;           
        }
    }
    if (l == 0) {
        return 0;
    } 
    launch_tri_fusion(t,tmp,l,s);
    
    if (l % 2 == 1) {
        return t[l/2];
    }
    return (t[l/2 -1] + t[l/2])/2;
}