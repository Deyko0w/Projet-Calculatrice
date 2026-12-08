#ifndef ETUDE_C_H
#define ETUDE_C_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

double complexe_module(double re, double im);
double complexe_argument(double re, double im);

void int_contour_cercle(const FonctionEtude *f,
                      double z0_re, double z0_im, double R,
                      double *res_re, double *res_im);

#ifdef __cplusplus
}
#endif

#endif