#ifndef NIVEAU1_HPP
#define NIVEAU1_HPP

#include "monde.hpp"


void vieillir(struct ile* ile);

void init_revenu(struct ile* ile);

void maj_gini(struct ile* ile);

void index_revenu(struct ile* ile);

void renouv_population(struct ile* ile);

void ev_niv1(struct ile* ile);

static int comparer_double(const void* a, const void* b);

#endif

