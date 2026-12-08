#ifndef ETUDE_R2_H
#define ETUDE_R2_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

double derivee_partielle_x(const FonctionEtude *f, double x0, double y0);
double derivee_partielle_y(const FonctionEtude *f, double x0, double y0);

#ifdef __cplusplus
}
#endif

#endif