#ifndef ETUDE_R_H
#define ETUDE_R_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void etudier_fonction(const FonctionEtude *f);
double calculer_derivee(const FonctionEtude *f, double x0);
double calculer_integrale(const FonctionEtude *f, double a, double b);
void calculer_maximum(const FonctionEtude *f, double *x_max, double *y_max);
void calculer_minimum(const FonctionEtude *f, double *x_min, double *y_min);

#ifdef __cplusplus
}
#endif

#endif
#include "etude_r.h"
#include "eval_base.h"
#include <stdio.h>
#include <cmath>
#include <algorithm>

extern "C" void etudier_fonction(const FonctionEtude *f) {
    printf("\n--- NOUVELLE ETUDE ---\n");
    printf("Fonction  : %s\n", f->expr);
    printf("Domaine X : [%.2f ; %.2f]\n", f->xmin, f->xmax);
    fflush(stdout);
}

static bool asymptote(const FonctionEtude *f, double u, double v) {
    const double M = 1e7; 
    double fu = eval_r(f->expr, u);
    double fv = eval_r(f->expr, v);

    if (!std::isfinite(fu) || !std::isfinite(fv)) return true;
    if (std::abs(fu) > M || std::abs(fv) > M) return true;

    for (int k = 0; k < 15; ++k) {
        double m = 0.5 * (u + v);
        double fm = eval_r(f->expr, m);

        if (!std::isfinite(fm) || std::abs(fm) > M) {
            return true; 
        }

        if (std::abs(fm - fu) > std::abs(fv - fm)) {
            v = m;
            fv = fm;
        } else {
            u = m;
            fu = fm;
        }
    }

    return false;
}

extern "C" double calculer_derivee(const FonctionEtude *f, double x) {
    double y = eval_r(f->expr, x);
    if (!std::isfinite(y)) return NAN;

    double h = 1e-5 * std::max(1.0, std::abs(x));
    double fplus = eval_r(f->expr, x + h) ;
    double fmoins = eval_r(f->expr, x - h) ;
    if (!std::isfinite(fplus) || !std::isfinite(fmoins)) return NAN;
    
    double derivee = (fplus-fmoins)/(2*h);
    if (!std::isfinite(derivee)) return NAN;
return derivee;
}

extern "C" double calculer_integrale(const FonctionEtude *f, double a, double b) {
    if (a == b) return 0.0;

    const int nsubdiv = 1000;
    double long_subdiv = (b - a) / nsubdiv;

    double fa = eval_r(f->expr, a);
    double fb = eval_r(f->expr, b);
    if (!std::isfinite(fa) || !std::isfinite(fb)) return NAN;

    double somme = fa + fb;

    double x_prec = a;
    double y_prec = fa;

    for (int i = 1; i <= nsubdiv; ++i) {
        double x = a + i * long_subdiv;
        double y = (i == nsubdiv) ? fb : eval_r(f->expr, x);
        if (!std::isfinite(y)) return NAN;

        if (std::abs(y) > 1e7 || std::abs(y - y_prec) / std::abs(long_subdiv) > 1e4) {
            if (asymptote(f, x_prec, x)) {
                return NAN; 
            }
        }

        if (i < nsubdiv) {
            if (i % 2 == 0) {
                somme += 2.0 * y;
            } else {
                somme += 4.0 * y;
            }
        }

        x_prec = x;
        y_prec = y;
    }

    return somme * long_subdiv / 3.0;
}

extern "C" void calculer_maximum(const FonctionEtude *f, double *x_max, double *y_max) {
    double a = f->xmin;
    double b = f->xmax;
    const double n = 1e4;
    double h = (b-a)/n;

    double yavant = eval_r(f->expr, a);
    if (!std::isfinite(yavant) || std::abs(yavant) > 1e7) {
        *x_max = NAN;
        *y_max = NAN;
        return;
    }

    double max = yavant;
    double x_du_max = a;
    double xavant = a;

    for (int i = 1; i <= n; ++i) {
        double x = a + i * h;
        double y = eval_r(f->expr, x);
        if (!std::isfinite(y)) {
            *x_max = NAN;
            *y_max = NAN;
            return;
        }


        if (std::abs(y) > 1e7 || std::abs(y - yavant) / std::abs(h) > 1e4) {
            if (asymptote(f, xavant, x)) {
                *x_max = NAN;
                *y_max = NAN;
                return;
            }
        }
            

        if (y > max) {
            max = y;
            x_du_max = x;
        }

        xavant = x;
        yavant = y;
    }

    *x_max = x_du_max;
    *y_max = max;

}
extern "C" void calculer_minimum(const FonctionEtude *f, double *x_min, double *y_min) {
    double a = f->xmin;
    double b = f->xmax;
    const double n = 1e4;
    double h = (b-a)/n;

    double yavant = eval_r(f->expr, a);
    if (!std::isfinite(yavant) || std::abs(yavant) > 1e7) {
        *x_min = NAN;
        *y_min = NAN;
        return;
    }

    double min = yavant;
    double x_du_min = a;
    double xavant = a;

    for (int i = 1; i <= n; ++i) {
        double x = a + i * h;
        double y = eval_r(f->expr, x);
        if (!std::isfinite(y)) {
            *x_min = NAN;
            *y_min = NAN;
            return;
        }


        if (std::abs(y) > 1e7 || std::abs(y - yavant) / std::abs(h) > 1e4) {
            if (asymptote(f, xavant, x)) {
                *x_min = NAN;
                *y_min = NAN;
                return;
            }
        }
            

        if (y < min) {
            min = y;
            x_du_min = x;
        }

        xavant = x;
        yavant = y;
    }

    *x_min = x_du_min;
    *y_min = min;
}

