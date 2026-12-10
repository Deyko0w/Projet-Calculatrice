#include "etude_c.h"
#include "eval_base.h"
#include <cmath>
#include <complex>

extern "C" double complexe_module(double re, double im) {
    return std::hypot(re, im);
}

extern "C" double complexe_argument(double re, double im) {
    return std::atan2(im, re);
}

static void parametrisation_cercle(double z0_re, double z0_im, double R, double t,
                                   std::complex<double> &z_cercle,
                                   std::complex<double> &dz_cercle) {
    const double cos_t = std::cos(t);
    const double sin_t = std::sin(t);

    z_cercle  = std::complex<double>(z0_re + R * cos_t, z0_im + R * sin_t);
    dz_cercle = std::complex<double>(-R * sin_t, R * cos_t);
}

static std::complex<double> evaluer_f_complexe(const FonctionEtude *f,
                                               std::complex<double> z) {
    if (f == nullptr) {
        return std::complex<double>(NAN, NAN);
    }

    double out_re = 0.0;
    double out_im = 0.0;
    eval_c(f->expr, z.real(), z.imag(), &out_re, &out_im);

    return std::complex<double>(out_re, out_im);
}

extern "C" void int_contour_cercle(const FonctionEtude *f,
                                   double z0_re, double z0_im, double R,
                                   double *resultat_reel, double *resultat_imaginaire) {
    if (resultat_reel == nullptr || resultat_imaginaire == nullptr) return;

    if (f == nullptr || R <= 0.0) {
        *resultat_reel = NAN;
        *resultat_imaginaire = NAN;
        return;
    }

    const int n = 10000;
    const double h = (2.0 * PI) / static_cast<double>(n);
    std::complex<double> somme(0.0, 0.0);

    for (int k = 0; k < n; ++k) {
        const double t_k = static_cast<double>(k) * h;
        std::complex<double> z_k;
        std::complex<double> dz_k;

        parametrisation_cercle(z0_re, z0_im, R, t_k, z_k, dz_k);
        const std::complex<double> f_zk = evaluer_f_complexe(f, z_k);

        if (!std::isfinite(f_zk.real()) || !std::isfinite(f_zk.imag()) || std::abs(f_zk) > 1e7) {
            *resultat_reel = NAN;
            *resultat_imaginaire = NAN;
            return;
        }

        const std::complex<double> g_tk = f_zk * dz_k;
        somme += g_tk;
    }

    const std::complex<double> resultat = h * somme;
    *resultat_reel = resultat.real();
    *resultat_imaginaire = resultat.imag();
}