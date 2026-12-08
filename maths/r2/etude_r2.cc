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
#include "etude_r2.h"
#include "eval_base.h"

extern "C" double derivee_partielle_x(const FonctionEtude *f, double x0, double y0) {
    (void)f; (void)x0; (void)y0;
    return 0.0; // TODO
}

extern "C" double derivee_partielle_y(const FonctionEtude *f, double x0, double y0) {
    (void)f; (void)x0; (void)y0;
    return 0.0; // TODO
}