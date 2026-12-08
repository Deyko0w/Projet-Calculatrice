#ifndef EVAL_BASE_H
#define EVAL_BASE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Évalue une expression réelle en x (pour la calculatrice simple : passer x = 0.0) */
double eval_r(const char *expr, double x);

/* Prêt pour la suite : évaluation dans R^2 et dans C */
double eval_r2(const char *expr, double x, double y);
void eval_c(const char *expr, double re, double im, double *out_re, double *out_im);

#ifdef __cplusplus
}
#endif

#endif