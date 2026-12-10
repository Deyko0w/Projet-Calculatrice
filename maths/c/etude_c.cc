#ifndef ETUDE_C_H
#define ETUDE_C_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

double complexe_module(double re, double im);
double complexe_argument(double re, double im);
constexpr double PI = 3.14159265358979323846;
#ifdef __cplusplus
}
#endif

#endif
#include "etude_c.h"
#include <cmath>

extern "C" double complexe_module(double re, double im) {
    return std::hypot(re, im);
}

extern "C" double complexe_argument(double re, double im) {
    return std::atan2(im, re);
};
static void paramtrisation_cercle(double z0_re, double z0_im, double R, double t,std::complex<double> &z_cercle,
    std::complex<double> &dz_cercle){
                        const double cos_t = std::cos(t)
                        const double sin_t = std::sin(t)
                        z_cercle = sdt::<double>(z0_re + R*cos_t, z0_im + R*sin_t)
                        dz_cercle = std::<double>(-R*sin_t, R*cos_t)
                      }
// fait par IA 
tatic std::complex<double> evaluer_f_complexe(const FonctionEtude *f,
                                               std::complex<double> z) {
    // TODO : remplacer par l'appel à votre fonction d'évaluation de f en (z.real(), z.imag())
    (void)f;
    return std::complex<double>(0.0, 0.0);
}

extern "C" void int_contour_cercle(const FonctionEtude *f, double z0_re, double z0_im, 
    double R, double *resultat_reel, double *resultat_immaginaire){
        const int n =1000;
    const double h = (2* double PI)/n;
    std::complexe<double> somme = (0.0,0.0);
    
    for (int k =0;k<= n;++k ){
        const double t_k = k*h;
        std::complexe<double> z_k;
        std::complexe<double> dz_k;

        parametrisation_cercle(z0_re, z0_im, R, t_k, z_k, dz_k);
        const std::complexe<double> f_zk = evaluer_f_complexe(f,z_k);
        const std::complexe<double> g_tk = f_zk * dz_k;

        somme += g_tk;
                                   }
    }
    
    const std::complexe<double> resultat = h* somme;
    *resultat_reel=resultat.real();
    *resultat_immaginaire=resultat.imag();