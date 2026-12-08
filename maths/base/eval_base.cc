#include "eval_base.h"
#include <cmath>
#include <complex>
#include <cctype>
#include <cstring>
#include <cstdlib>

constexpr double PI = 3.14159265358979323846;
struct ParserC {
    const char *p;
    std::complex<double> z;
    bool err = false;

    void skip_spaces() {
        while (*p && std::isspace(static_cast<unsigned char>(*p))) {
            ++p;
        }
    }

    std::complex<double> parse_expr() {
        std::complex<double> val = parse_term();
        while (!err) {
            skip_spaces();
            if (*p == '+') {
                ++p;
                val += parse_term();
            } else if (*p == '-') {
                ++p;
                val -= parse_term();
            } else {
                break;
            }
        }
        return val;
    }

    std::complex<double> parse_term() {
        std::complex<double> val = parse_unary();
        while (!err) {
            skip_spaces();
            if (*p == '*') {
                ++p;
                val *= parse_unary();
            } else if (*p == '/') {
                ++p;
                std::complex<double> denom = parse_unary();
                if (std::abs(denom) == 0.0) {
                    err = true;
                    return std::complex<double>(NAN, NAN);
                }
                val /= denom;
            } else {
                break;
            }
        }
        return val;
    }

    std::complex<double> parse_unary() {
        skip_spaces();
        if (*p == '-') {
            ++p;
            return -parse_unary();
        }
        if (*p == '+') {
            ++p;
            return parse_unary();
        }
        return parse_power();
    }

    std::complex<double> parse_power() {
        std::complex<double> base = parse_primary();
        skip_spaces();
        if (*p == '^') {
            ++p;
            std::complex<double> exp_val = parse_unary();
            base = std::pow(base, exp_val);
        }
        return base;
    }

    std::complex<double> parse_primary() {
        skip_spaces();

        if (*p == '(') {
            ++p;
            std::complex<double> val = parse_expr();
            skip_spaces();
            if (*p != ')') {
                err = true;
                return std::complex<double>(NAN, NAN);
            }
            ++p;
            return val;
        }

        if (std::strncmp(p, "pi", 2) == 0) {
            p += 2;
            return std::complex<double>(PI, 0.0);
        }

        // Variable complexe z
        if (*p == 'z' && !std::isalpha(static_cast<unsigned char>(p[1]))) {
            ++p;
            return z;
        }

        // Unité imaginaire i
        if (*p == 'i' && !std::isalpha(static_cast<unsigned char>(p[1]))) {
            ++p;
            return std::complex<double>(0.0, 1.0);
        }

        const char *funcs[] = { "sin", "cos", "tan", "ln", "exp", "sqrt", "log", "abs", "conj" };
        for (int k = 0; k < 9; ++k) {
            size_t len = std::strlen(funcs[k]);
            if (std::strncmp(p, funcs[k], len) == 0) {
                p += len;
                skip_spaces();
                if (*p != '(') {
                    err = true;
                    return std::complex<double>(NAN, NAN);
                }
                ++p;
                std::complex<double> arg = parse_expr();
                skip_spaces();
                if (*p != ')') {
                    err = true;
                    return std::complex<double>(NAN, NAN);
                }
                ++p;

                switch (k) {
                    case 0: return std::sin(arg);
                    case 1: return std::cos(arg);
                    case 2: return std::tan(arg);
                    case 3: return (std::abs(arg) > 0.0) ? std::log(arg) : (err = true, std::complex<double>(NAN, NAN));
                    case 4: return std::exp(arg);
                    case 5: return std::sqrt(arg);
                    case 6: return (std::abs(arg) > 0.0) ? std::log10(arg) : (err = true, std::complex<double>(NAN, NAN));
                    case 7: return std::complex<double>(std::abs(arg), 0.0);
                    case 8: return std::conj(arg);
                }
            }
        }

        char *end = nullptr;
        double val = std::strtod(p, &end);
        if (end == p) {
            err = true;
            return std::complex<double>(NAN, NAN);
        }
        p = end;
        return std::complex<double>(val, 0.0);
    }
};

namespace {

struct Parser2D {
    const char *p;
    double x;
    bool err = false;

    void skip_spaces() {
        while (*p && std::isspace(static_cast<unsigned char>(*p))) {
            ++p;
        }
    }

    double parse_expr() {
        double val = parse_term();
        while (!err) {
            skip_spaces();
            if (*p == '+') {
                ++p;
                val += parse_term();
            } else if (*p == '-') {
                ++p;
                val -= parse_term();
            } else {
                break;
            }
        }
        return val;
    }

    double parse_term() {
        double val = parse_unary();
        while (!err) {
            skip_spaces();
            if (*p == '*') {
                ++p;
                val *= parse_unary();
            } else if (*p == '/') {
                ++p;
                double denom = parse_unary();
                if (denom == 0.0) {
                    err = true;
                    return NAN;
                }
                val /= denom;
            } else {
                break;
            }
        }
        return val;
    }

    double parse_unary() {
        skip_spaces();
        if (*p == '-') {
            ++p;
            return -parse_unary();
        }
        if (*p == '+') {
            ++p;
            return parse_unary();
        }
        return parse_power();
    }

    double parse_power() {
        double base = parse_primary();
        skip_spaces();
        if (*p == '^') {
            ++p;
            double exp_val = parse_unary();
            base = std::pow(base, exp_val);
        }
        return base;
    }

    double parse_primary() {
        skip_spaces();

        if (*p == '(') {
            ++p;
            double val = parse_expr();
            skip_spaces();
            if (*p != ')') {
                err = true;
                return NAN;
            }
            ++p;
            return val;
        }

        if (std::strncmp(p, "pi", 2) == 0) {
            p += 2;
            return PI;
        }

        if (*p == 'x' && !std::isalpha(static_cast<unsigned char>(p[1]))) {
            ++p;
            return x;
        }

        const char *funcs[] = { "sin", "cos", "tan", "ln", "exp", "sqrt", "log", "abs" };
        for (int i = 0; i < 8; ++i) {
            size_t len = std::strlen(funcs[i]);
            if (std::strncmp(p, funcs[i], len) == 0) {
                p += len;
                skip_spaces();
                if (*p != '(') {
                    err = true;
                    return NAN;
                }
                ++p;
                double arg = parse_expr();
                skip_spaces();
                if (*p != ')') {
                    err = true;
                    return NAN;
                }
                ++p;

                switch (i) {
                    case 0: return std::sin(arg);
                    case 1: return std::cos(arg);
                    case 2: return std::tan(arg);
                    case 3: return (arg > 0.0) ? std::log(arg) : (err = true, NAN);
                    case 4: return std::exp(arg);
                    case 5: return (arg >= 0.0) ? std::sqrt(arg) : (err = true, NAN);
                    case 6: return (arg > 0.0) ? std::log10(arg) : (err = true, NAN);
                    case 7: return std::fabs(arg);
                }
            }
        }

        char *end = nullptr;
        double val = std::strtod(p, &end);
        if (end == p) {
            err = true;
            return NAN;
        }
        p = end;
        return val;
    }
};

} // namespace

extern "C" double eval_r(const char *expr, double x) {
    if (!expr || expr[0] == '\0') return NAN;
    Parser2D parser{expr, x, false};
    double res = parser.parse_expr();
    parser.skip_spaces();
    if (parser.err || *parser.p != '\0' || !std::isfinite(res)) {
        return NAN;
    }
    return res;
}

extern "C" double eval_r2(const char *expr, double x, double y) {
    (void)expr; (void)x; (void)y;
    return NAN; // TODO : étendre le parser pour lire y
}

extern "C" void eval_c(const char *expr, double re, double im, double *out_re, double *out_im) {
    if (!expr || expr[0] == '\0') {
        *out_re = NAN;
        *out_im = NAN;
        return;
    }

    ParserC parser{expr, std::complex<double>(re, im), false};
    std::complex<double> res = parser.parse_expr();
    parser.skip_spaces();

    if (parser.err || *parser.p != '\0' || !std::isfinite(res.real()) || !std::isfinite(res.imag())) {
        *out_re = NAN;
        *out_im = NAN;
        return;
    }

    *out_re = res.real();
    *out_im = res.imag();
}