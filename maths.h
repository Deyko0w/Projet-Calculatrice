#ifndef MATHS_H
#define MATHS_H

typedef enum {
    TYPE_2D = 0,
    TYPE_3D = 1,
    TYPE_COMPLEXE = 2
} GraphType;

typedef struct {
    char expr[128];   // La fonction tapée par l'utilisateur
    GraphType type;   // 2D, 3D ou Complexe
    double xmin;      // Borne min de X (ou partie réelle)
    double xmax;      // Borne max de X
    double ymin;      // Borne min de Y (ou partie imaginaire)
    double ymax;      // Borne max de Y
} FonctionEtude;
#ifdef __cplusplus
extern "C" {
#endif

void etudier_fonction(const FonctionEtude *f);

// Tes 4 fonctions mathématiques pour R :
double calculer_derivee(const FonctionEtude *f, double x0);
double calculer_integrale(const FonctionEtude *f, double a, double b);
void calculer_maximum(const FonctionEtude *f, double *x_max, double *y_max);
void calculer_minimum(const FonctionEtude *f, double *x_min, double *y_min);

#ifdef __cplusplus
}
#endif
#endif