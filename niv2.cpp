#include "niv2.hpp"
#include <algorithm>
#include <vector>
#include <cmath>
#include "tri.hpp"

float mediane(struct ile* ile){

    if(ile->nb_hab == 0){
        return 0;
    }

    std::vector<float>tab;

    for(int i = 0; ile->nb_hab>i;i++){
        tab.push_back(ile->liste_hab[i]->revenu);
    }

    std::sort(tab.begin(),tab.end());

    float milieu = 0;

    if(tab.size()%2 != 0){
        milieu = tab[tab.size()/2];
    }
    else{
        milieu = (tab[tab.size()/2]+tab[tab.size()/2-1])/2;
    }

    return milieu;


}



void regle1(struct monde* m, const int* proprio_v, MPI_Comm comm){
    int rang;
    MPI_Comm_rank(comm,&rang);
    std::vector<MPI_Request> requetes;
    int nb = m->nb_iles;
    std::vector<float> recu(nb*nb);

    // Boucle 1 : lancer les échanges de Gini avec les voisines des autres processus
    for(int i=0; i<nb;i++){
        if(proprio_v[i] == rang){
            for(int j=0;j<nb;j++){
                if(m->mat_adj[i*nb + j] == 1 && j!=i && proprio_v[j]!=rang){
                    MPI_Request r;
                    MPI_Isend(&m->mes_iles[i]->gini,1,MPI_FLOAT,proprio_v[j],i,comm,&r);
                    requetes.push_back(r);
                    MPI_Irecv(&recu[i*nb + j],1,MPI_FLOAT,proprio_v[j],j,comm,&r);
                    requetes.push_back(r);
                }
            }
        }
    }

    MPI_Waitall(requetes.size(),requetes.data(),MPI_STATUSES_IGNORE);

    // Boucle 2 : règle 1
    for(int i=0; i<nb;i++){
        if(proprio_v[i] == rang){
            bool plus = false;
            for(int j=0;j<nb;j++){
                if(m->mat_adj[i*nb + j] == 1 && j!=i){
                    float gini_j;
                    if(proprio_v[j] == rang){
                        gini_j = m->mes_iles[j]->gini;
                    }
                    else{
                        gini_j = recu[i*nb + j];
                    }
                    if(m->mes_iles[i]->gini < gini_j){
                        plus = true;
                    }
                }
            }
            if(plus){
                for(int h=0;h<m->mes_iles[i]->nb_hab;h++){
                    if(m->mes_iles[i]->liste_hab[h]->age<25){
                        m->mes_iles[i]->liste_hab[h]->revenu *= 1.05;
                    }
                }
            }
        }
    }
}


void regle2(struct monde* m, const int* proprio_v, MPI_Comm comm){
    int rang;
    int nb = m->nb_iles;
    MPI_Comm_rank(comm,&rang);
    std::vector<MPI_Request> requetes;
    std::vector<float> med(nb);
    
    std::vector<float> recu(nb*nb);

    std::vector<int>de(nb*nb, 0);
    std::vector<int>de_recu(nb*nb, 0);

    for(int i=0;i<nb;i++){
        if(proprio_v[i] == rang){
            struct ile* ile = m->mes_iles[i];
            std::vector<float> t(ile->nb_hab), tmp(ile->nb_hab);
            med[i] = mediane_adultes(ile, t.data(), tmp.data(),10000);
        }
        
    }


    for(int i=0;i<nb;i++){
        if(proprio_v[i] == rang){
            for(int j=0;j<nb;j++){
                if(m->mat_adj[i*nb + j] == 1 && j!=i && proprio_v[j]!=rang){
                    MPI_Request r;
                    MPI_Isend(&med[i],1,MPI_FLOAT,proprio_v[j],i,comm,&r);
                    requetes.push_back(r);
                    MPI_Irecv(&recu[i*nb + j],1,MPI_FLOAT,proprio_v[j],j,comm,&r);
                    requetes.push_back(r);
                }
                else if (m->mat_adj[i*nb + j] == 1 && j != i && proprio_v[j] == rang){
                    recu[i*nb+j] = med[j];
                }
            }
        }
    }
    
    MPI_Waitall(requetes.size(),requetes.data(),MPI_STATUSES_IGNORE);
    requetes.clear();

    for(int i=0;i<nb;i++){
        if(proprio_v[i] == rang){
            for(int j = 0;j<nb;j++){
                if(m->mat_adj[i*nb + j] == 1 && j != i){
                    float med_i = med[i];
                    float med_j = recu[i*nb+j];
                    float ecart = 0;
                    if(std::max(med_i,med_j) > 0){
                        ecart = std::abs(med_i - med_j)/std::max(med_i,med_j);
                    }
                    if(ecart<0.05){
                        continue;
                    }
                    else{
                        int nb_des = 0;
                        if(med_i<med_j){
                            nb_des = 2;
                        }
                        else{
                            nb_des = 4;
                        }
                        for(int d=0;d<nb_des;d++){
                            int des = rand() % 6 + 1;
                            if(des > de[i*nb + j]){
                                de[i*nb + j] = des;
                            }
                        }
                        if(proprio_v[j] != rang){
                            MPI_Request r;
                            MPI_Isend(&de[i*nb+j],1,MPI_INT,proprio_v[j],i,comm,&r);
                            requetes.push_back(r);
                            MPI_Irecv(&de_recu[i*nb+j],1,MPI_INT,proprio_v[j],j,comm,&r);
                            requetes.push_back(r);
                        }
                    }
                }
            }
        }
    }

    MPI_Waitall(requetes.size(),requetes.data(),MPI_STATUSES_IGNORE);
    requetes.clear();

    int des_j = 0;
    int des_i = 0;

    for(int i=0;i<nb;i++){
        if(proprio_v[i]==rang){
            for(int j=0;j<nb;j++){
                if(m->mat_adj[i*nb + j] == 1 && j != i && de[i*nb + j] != 0){
                    if(proprio_v[j] != rang){
                        des_j = de_recu[i*nb + j];
                    }
                    else{
                        des_j = de[j*nb + i];
                    }
                    des_i = de[i*nb + j];

                    bool riche_gagne;
                    if(med[i] > recu[i*nb + j]){
                        riche_gagne = des_i > des_j;
                    }
                    else{
                        riche_gagne = des_j > des_i;
                    }

                    if(riche_gagne){
                        m->mat_adj[i*nb + j] = 0;
                        m->mat_adj[j*nb + i] = 0;
                    }
                }
            }
        }
    }

}


void evolution_niv2(struct monde* m, const int* proprio_v, int annee, MPI_Comm comm) {
    regle1(m, proprio_v, comm);
    if(annee % 5 == 0){
        regle2(m, proprio_v, comm);
    }

}