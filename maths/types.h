#ifndef MATHS_TYPES_H
#define MATHS_TYPES_H

typedef enum {
    TYPE_2D,
    TYPE_3D,
    TYPE_COMPLEXE
} GraphType;

typedef struct {
    char expr[128];
    GraphType type;
    double xmin;
    double xmax;
    double ymin;
    double ymax;
} FonctionEtude;

#endif