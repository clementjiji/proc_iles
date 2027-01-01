#include "tri.hpp"
#include <cstdio>

int main() {
    float a[7] = {7, 2, 9, 4, 1, 8, 2};
    float b[7] = {7, 2, 9, 4, 1, 8, 2};
    float tmp[7];
    tri_fusion(a, tmp, 7, 2);
    tri_rapide(b, tmp, 7, 2);
    for (int i = 0; i < 7; i++) printf("%g ", a[i]);
    printf("\n");
    for (int i = 0; i < 7; i++) printf("%g ", b[i]);
    printf("\n");
}