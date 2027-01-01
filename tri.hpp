#ifndef TRI_HPP
#define TRI_HPP

#include "monde.hpp"

void fusionner(float* t, float* tmp, int m, int n);
void tri_fusion(float* t, float* tmp, int n, int s); 
int partitionner(float* t, float* tmp, int n, int s); 
void tri_rapide(float* t, float* tmp, int n, int s); 
float mediane_adultes(const struct ile* ile, float*t, float* tmp, int s);
void launch_tri_fusion(float* t, float* tmp, int n, int s);
void launch_tri_rapide(float* t, float* tmp, int n, int s);

#endif