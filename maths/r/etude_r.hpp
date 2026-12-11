#ifndef ETUDE_R_HPP
#define ETUDE_R_HPP
#include "types.h"

void etudier_fonction(const FonctionEtude *f);
double calculer_derivee(const FonctionEtude *f, double x0);
double calculer_integrale(const FonctionEtude *f, double a, double b);
void calculer_maximum(const FonctionEtude *f, double *x_max, double *y_max);
void calculer_minimum(const FonctionEtude *f, double *x_min, double *y_min);

#endif