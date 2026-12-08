#ifndef ETUDE_C_H
#define ETUDE_C_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

double complexe_module(double re, double im);
double complexe_argument(double re, double im);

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