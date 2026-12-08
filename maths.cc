#include "maths.h"
#include <stdio.h>
#include <cmath>

extern "C" void etudier_fonction(const FonctionEtude *f) {
    printf("\n--- NOUVELLE ETUDE ---\n");
    printf("Fonction  : %s\n", f->expr);
    printf("Type      : %d (0=2D, 1=3D, 2=Complexe)\n", f->type);
    printf("Domaine X : [%.2f ; %.2f]\n", f->xmin, f->xmax);
    printf("Domaine Y : [%.2f ; %.2f]\n", f->ymin, f->ymax);
    fflush(stdout);
}
extern "C" double calculer_derivee(const FonctionEtude *f, double x0) {
    printf("Derivee demandee pour %s en x0 = %.4f\n", f->expr, x0);
    fflush(stdout);
    return 0.0; // TODO : remplacer par ton calcul de f'(x0)
}

extern "C" double calculer_integrale(const FonctionEtude *f, double a, double b) {
    printf("Integrale demandee pour %s sur [%.4f ; %.4f]\n", f->expr, a, b);
    fflush(stdout);
    return 0.0; // TODO : remplacer par ton calcul d'integrale
}

extern "C" void calculer_maximum(const FonctionEtude *f, double *x_max, double *y_max) {
    printf("Maximum demande pour %s sur [%.2f ; %.2f]\n", f->expr, f->xmin, f->xmax);
    fflush(stdout);
    *x_max = 0.0; // TODO : remplacer par ton x_max
    *y_max = 0.0; // TODO : remplacer par ton f(x_max)
}

extern "C" void calculer_minimum(const FonctionEtude *f, double *x_min, double *y_min) {
    printf("Minimum demande pour %s sur [%.2f ; %.2f]\n", f->expr, f->xmin, f->xmax);
    fflush(stdout);
    *x_min = 0.0; // TODO : remplacer par ton x_min
    *y_min = 0.0; // TODO : remplacer par ton f(x_min)
}