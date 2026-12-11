#ifndef ETUDE_C_HPP
#define ETUDE_C_HPP
#include "types.h"
constexpr double PI = 3.14159265358979323846;

double complexe_module(double re, double im);
double complexe_argument(double re, double im);
void int_contour_cercle(const FonctionEtude *f,
                        double z0_re, double z0_im, double R,
                        double *resultat_reel, double *resultat_imaginaire);

#endif