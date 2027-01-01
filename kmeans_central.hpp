#ifndef KMEANSCENTRAL_HPP
#define KMEANSCENTRAL_HPP

#include "monde.hpp"
#include <mpi.h>

void ev_niv3_central(struct monde* m, const int* proprio_v, 
    int root, MPI_Comm comm);
#endif