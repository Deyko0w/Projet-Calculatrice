#ifndef ETUDE_C_H
#define ETUDE_C_H

#include "types.h"

#ifndef PI
#define PI 3.14159265358979323846
#endif

#ifdef __cplusplus
extern "C" {
#endif

double complexe_module(double re, double im);
double complexe_argument(double re, double im);
void int_contour_cercle(const FonctionEtude *f,
                        double z0_re, double z0_im, double R,
                        double *resultat_reel, double *resultat_imaginaire);

#ifdef __cplusplus
}
#endif

#endif