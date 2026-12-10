#include "k_csdk.h"
#include "eval_base.h"
#include "etude_r.h"
#include "etude_c.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "graphe.hpp"
#include <vector>

static char expression[256] = "";
static char saisie[64] = "0";

static int erreur = 0;
static int resultat_affiche = 0;
double mem = 0;

static const char *copy_line(void);
static void draw_screen(void);
static void afficher_resultat(void);

/* =====================================================
   MODE GRAPHE : DONNEES
   ===================================================== */
typedef enum {
    MODE_CALC,
    MODE_GRAPH_EDIT,
    MODE_GRAPH_MENU,    // Choix (dérivée, intégrale, max, min)
    MODE_GRAPH_INPUT,   // Saisie de x0 ou [a, b]
    MODE_GRAPH_VIEW,
    MODE_COMPLEX_MENU,  // Menu étude complexe (intégrale contour, module, arg, graphe)
    MODE_COMPLEX_INPUT, // Saisie de Re(z0), Im(z0), R
    MODE_COMPLEX_VIEW,  // Tracé du plan complexe et du contour C(z0, R)
    MODE_MATRIX_SIZE,   // Saisie du nombre de sommets
    MODE_MATRIX_EDIT,   // Edition de la matrice d'adjacence
    MODE_MATRIX_MENU,   // Menu des algorithmes de graphes
    MODE_MST_VIEW,      // Affichage du graphe avant calcul du MST
    MODE_TSP_VIEW,      // Affichage du graphe avant calcul du TSP
    MODE_ALGO_PLACEHOLDER
} AppMode;

static AppMode mode_actuel = MODE_CALC;

static char champ_expr[128] = "";
static GraphType champ_type = TYPE_2D;
static char champ_xmin[32]  = "-10";
static char champ_xmax[32]  = "10";
static char champ_ymin[32]  = "-10";
static char champ_ymax[32]  = "10";

// 0=Fonction, 1=Type, 2=xmin, 3=xmax, 4=ymin, 5=ymax
static int champ_sel = 0;
static FonctionEtude etude_courante;
static int menu_sel = 0;               // 0=Derivee, 1=Integrale, 2=Max, 3=Min
static char resultat_etude[128] = "";  // Résultat affiché en bas du menu
static int input_mode = 0;             // 0=saisie x0, 1=saisie a et b
static int input_sel = 0;              // 0=premier champ, 1=deuxieme champ
static char champ_x0[32] = "0";
static char champ_a[32]  = "0";
static char champ_b[32]  = "1";

// Données étude complexe (calquées sur l'étude réelle)
static int complex_menu_sel = 0;          // 0=Integrale, 1=Module, 2=Argument, 3=Graphe
static char resultat_complexe[128] = "";
static int complex_input_sel = 0;         // 0=Re(z0), 1=Im(z0), 2=R
static char champ_z0_re[32] = "0";
static char champ_z0_im[32] = "0";
static char champ_R[32]     = "1";
static double dernier_res_re = NAN;
static double dernier_res_im = NAN;

/* =====================================================
   MODE MATRICE D'ADJACENCE
   ===================================================== */
#define MATRIX_MAX_VERTICES 8

double adjacency_matrix[MATRIX_MAX_VERTICES][MATRIX_MAX_VERTICES] = {{0.0}};
int adjacency_vertex_count = 0;

static char matrix_size_text[4] = "3";
static int matrix_cursor_row = 0;
static int matrix_cursor_col = 0;
static int matrix_saved = 0;
static char matrix_cell_text[32] = "";
static int matrix_cell_editing = 0;
static int matrix_menu_sel = 0;
static const char *algo_placeholder_title = "";

static void draw_matrix_size(void);
static void draw_matrix_edit(void);
static void draw_matrix_menu(void);
static void draw_graph(void);
static void draw_mst_graph(void);
static void draw_tsp_graph(void);
static void draw_algo_placeholder(void);
static void traiter_touche_matrix_menu(int key);

std::vector<std::vector<double>> adjacency_matrix_to_vector() {
    int n = adjacency_vertex_count;
    std::vector<std::vector<double>> mat(
        n, std::vector<double>(n, 0.0)
    );

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            mat[i][j] = adjacency_matrix[i][j];
        }
    }

    return mat;
}

/* =====================================================
   AFFICHAGE
   ===================================================== */
static void draw_screen(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, COLOR_RED);
    afficher_resultat();
}

static const char *nom_type(GraphType t) {
    if (t == TYPE_2D) return "R : f(x)";
    if (t == TYPE_3D) return "R2: f(x,y)";
    return "Complexe : f(z)";
}

static void draw_graph_edit(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);
    os_draw_string_medium(6, 3, SDK_WHITE, 0x39E7, "PARAMETRES DU GRAPHE", false);

    const char *labels[6] = { "f =", "Type :", "x_min :", "x_max :", "y_min :", "y_max :" };
    const char *valeurs[6] = {
        champ_expr, nom_type(champ_type),
        champ_xmin, champ_xmax, champ_ymin, champ_ymax
    };

    for (int i = 0; i < 6; i++) {
        int y = 24 + i * 26;
        int sel = (i == champ_sel);
        int bg = sel ? 0x02D9 : SDK_WHITE;
        int fg = sel ? SDK_WHITE : SDK_BLACK;

        os_fill_rect(6, y, LCD_WIDTH_PX - 12, 22, bg);
        os_draw_string_small(10, y + 5, sel ? 0xFFE0 : 0x39E7, bg, labels[i], false);
        os_draw_string_medium(65, y + 4, fg, bg, valeurs[i], false);
    }

    int y_aide = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, y_aide, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, y_aide + 3, SDK_WHITE, 0x39E7,
        "Haut/Bas:champ | G/D:type | EXE:Valider | ESC:Calc", false);

    sync_screen();
}

static void draw_graph_view(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, SDK_WHITE);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 18, 0x39E7);

    char titre[160];
    snprintf(titre, sizeof(titre), "%s : %s",
             nom_type(etude_courante.type), etude_courante.expr);
    os_draw_string_small(4, 3, SDK_WHITE, 0x39E7, titre, false);

    os_draw_string_medium(20, 90, SDK_BLACK, SDK_WHITE, "Etude envoyee au module maths !", false);
    os_draw_string_small(20, 115, 0x39E7, SDK_WHITE, "ESC : retour parametres", false);
    sync_screen();
}

static void draw_graph_menu(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);

    char titre[160];
    snprintf(titre, sizeof(titre), "ETUDE (R) : %s", etude_courante.expr);
    os_draw_string_small(6, 4, SDK_WHITE, 0x39E7, titre, false);

    const char *options[4] = {
        "1. Deriver en un point x0",
        "2. Integrer entre a et b",
        "3. Trouver le Maximum",
        "4. Trouver le Minimum"
    };

    for (int i = 0; i < 4; i++) {
        int y = 26 + i * 25;
        int sel = (i == menu_sel);
        int bg = sel ? 0x02D9 : SDK_WHITE;
        int fg = sel ? SDK_WHITE : SDK_BLACK;

        os_fill_rect(6, y, LCD_WIDTH_PX - 12, 22, bg);
        os_draw_string_medium(12, y + 4, fg, bg, options[i], false);
    }

    os_fill_rect(6, 130, LCD_WIDTH_PX - 12, 36, SDK_WHITE);
    os_draw_string_small(10, 134, 0x39E7, SDK_WHITE, "Resultat :", false);
    os_draw_string_medium(10, 148, SDK_BLACK, SDK_WHITE, resultat_etude, false);

    int y_aide = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, y_aide, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, y_aide + 3, SDK_WHITE, 0x39E7,
        "Haut/Bas:choix | EXE:Lancer | ESC:Retour", false);

    sync_screen();
}

static void draw_graph_input(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);
    os_draw_string_medium(6, 3, SDK_WHITE, 0x39E7,
        input_mode == 0 ? "DERIVEE EN UN POINT" : "BORNES DE L'INTEGRALE", false);

    if (input_mode == 0) {
        os_fill_rect(6, 35, LCD_WIDTH_PX - 12, 24, 0x02D9);
        os_draw_string_small(12, 41, 0xFFE0, 0x02D9, "x0 =", false);
        os_draw_string_medium(55, 40, SDK_WHITE, 0x02D9, champ_x0, false);
    } else {
        const char *labels[2] = { "a =", "b =" };
        const char *vals[2]   = { champ_a, champ_b };
        for (int i = 0; i < 2; i++) {
            int y = 35 + i * 32;
            int sel = (i == input_sel);
            int bg = sel ? 0x02D9 : SDK_WHITE;
            int fg = sel ? SDK_WHITE : SDK_BLACK;
            os_fill_rect(6, y, LCD_WIDTH_PX - 12, 24, bg);
            os_draw_string_small(12, y + 6, sel ? 0xFFE0 : 0x39E7, bg, labels[i], false);
            os_draw_string_medium(55, y + 5, fg, bg, vals[i], false);
        }
    }

    int y_aide = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, y_aide, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, y_aide + 3, SDK_WHITE, 0x39E7,
        "EXE:Calculer | ESC:Annuler", false);

    sync_screen();
}

/* =====================================================
   ETUDE COMPLEXE : MENU, SAISIE ET GRAPHE C(z0, R)
   ===================================================== */
static void executer_calcul_complexe(void) {
    double z0_re = strtod(champ_z0_re, NULL);
    double z0_im = strtod(champ_z0_im, NULL);
    double R     = strtod(champ_R, NULL);

    int_contour_cercle(&etude_courante, z0_re, z0_im, R, &dernier_res_re, &dernier_res_im);

    if (!isfinite(dernier_res_re) || !isfinite(dernier_res_im)) {
        snprintf(resultat_complexe, sizeof(resultat_complexe), "Erreur (Pole sur C ou R<=0)");
    } else {
        snprintf(resultat_complexe, sizeof(resultat_complexe),
                 "I = %.5g %+.5gi", dernier_res_re, dernier_res_im);
    }
}

static void draw_complex_menu(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);

    char titre[160];
    snprintf(titre, sizeof(titre), "ETUDE (C) : %s", etude_courante.expr);
    os_draw_string_small(6, 4, SDK_WHITE, 0x39E7, titre, false);

    const char *options[4] = {
        "1. Integrale contour C(z0,R)",
        "2. Module |I| de l'integrale",
        "3. Argument arg(I) (rad)",
        "4. Graphe plan complexe C"
    };

    for (int i = 0; i < 4; i++) {
        int y = 26 + i * 25;
        int sel = (i == complex_menu_sel);
        int bg = sel ? 0x02D9 : SDK_WHITE;
        int fg = sel ? SDK_WHITE : SDK_BLACK;

        os_fill_rect(6, y, LCD_WIDTH_PX - 12, 22, bg);
        os_draw_string_medium(12, y + 4, fg, bg, options[i], false);
    }

    os_fill_rect(6, 130, LCD_WIDTH_PX - 12, 36, SDK_WHITE);
    os_draw_string_small(10, 134, 0x39E7, SDK_WHITE, "Resultat :", false);
    os_draw_string_medium(10, 148, SDK_BLACK, SDK_WHITE, resultat_complexe, false);

    int y_aide = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, y_aide, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, y_aide + 3, SDK_WHITE, 0x39E7,
        "Haut/Bas:choix | EXE:Lancer | ESC:Retour", false);

    sync_screen();
}

static void draw_complex_input(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);
    os_draw_string_medium(6, 3, SDK_WHITE, 0x39E7, "CONTOUR CERCLE C(z0, R)", false);

    const char *labels[3] = { "Re(z0) =", "Im(z0) =", "R      =" };
    const char *vals[3]   = { champ_z0_re, champ_z0_im, champ_R };

    for (int i = 0; i < 3; i++) {
        int y = 30 + i * 30;
        int sel = (i == complex_input_sel);
        int bg = sel ? 0x02D9 : SDK_WHITE;
        int fg = sel ? SDK_WHITE : SDK_BLACK;

        os_fill_rect(6, y, LCD_WIDTH_PX - 12, 24, bg);
        os_draw_string_small(12, y + 6, sel ? 0xFFE0 : 0x39E7, bg, labels[i], false);
        os_draw_string_medium(72, y + 5, fg, bg, vals[i], false);
    }

    int y_aide = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, y_aide, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, y_aide + 3, SDK_WHITE, 0x39E7,
        "Haut/Bas:champ | EXE:Calculer | ESC:Annuler", false);

    sync_screen();
}

/* =====================================================
   AFFICHAGE ET SAISIE DE LA MATRICE D'ADJACENCE
   ===================================================== */
static void draw_matrix_size(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);
    os_draw_string_medium(6, 3, SDK_WHITE, 0x39E7, "NOUVEAU GRAPHE", false);

    os_draw_string_medium(12, 55, SDK_BLACK, 0xEF7D,
        "Nombre de sommets :", false);
    os_fill_rect(12, 82, 110, 30, 0x02D9);
    os_draw_string_medium(22, 88, SDK_WHITE, 0x02D9,
        matrix_size_text, false);

    os_draw_string_small(12, 132, SDK_BLACK, 0xEF7D,
        "Choisir une taille entre 1 et 8.", false);
    os_draw_string_small(12, 151, SDK_BLACK, 0xEF7D,
        "EXE : creer la matrice", false);
    os_draw_string_small(12, 169, SDK_BLACK, 0xEF7D,
        "ESC : annuler", false);
    sync_screen();
}

static void draw_matrix_edit(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);

    char titre[64];
    snprintf(titre, sizeof(titre), "MATRICE D'ADJACENCE (%d x %d)",
             adjacency_vertex_count, adjacency_vertex_count);
    os_draw_string_small(5, 4, SDK_WHITE, 0x39E7, titre, false);

    const int cell_w = 34;
    const int cell_h = 16;
    const int x0 = (LCD_WIDTH_PX - adjacency_vertex_count * cell_w) / 2;
    const int y0 = 48;

    for (int j = 0; j < adjacency_vertex_count; ++j) {
        char label[4];
        snprintf(label, sizeof(label), "%d", j + 1);
        os_draw_string_small(x0 + j * cell_w + 12, 29,
                             SDK_BLACK, 0xEF7D, label, false);
    }

    for (int i = 0; i < adjacency_vertex_count; ++i) {
        char label[4];
        snprintf(label, sizeof(label), "%d", i + 1);
        os_draw_string_small(x0 - 16, y0 + i * cell_h + 5,
                             SDK_BLACK, 0xEF7D, label, false);

        for (int j = 0; j < adjacency_vertex_count; ++j) {
            int selected = (i == matrix_cursor_row && j == matrix_cursor_col);
            int bg = selected ? 0x02D9 : SDK_WHITE;
            int fg = selected ? SDK_WHITE : SDK_BLACK;
            int x = x0 + j * cell_w;
            int y = y0 + i * cell_h;

            os_fill_rect(x, y, cell_w - 2, cell_h - 2, bg);
            char value[32];
            if (selected && matrix_cell_editing) {
                snprintf(value, sizeof(value), "%s_", matrix_cell_text);
            } else {
                snprintf(value, sizeof(value), "%.2g", adjacency_matrix[i][j]);
            }
            os_draw_string_small(x + 3, y + 4, fg, bg, value, false);
        }
    }

    int help_y = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, help_y, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, help_y + 3, SDK_WHITE, 0x39E7,
        "Nombre reel: saisir  Fleches:valider  EXE:fin", false);
    sync_screen();
}

/* =====================================================
   MENU DES ALGORITHMES ET AFFICHAGE DU GRAPHE
   ===================================================== */
static void draw_matrix_menu(void) {
    const char *options[2] = {
        "Minimum spanning tree",
        "Optimal Tour",
    };
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 22, 0x39E7);
    os_draw_string_medium(7, 4, SDK_WHITE, 0x39E7, "GRAPH ALGORITHMS", false);

    for (int i = 0; i < 2; ++i) {
        int y = 42 + i * 42;
        int bg = (i == matrix_menu_sel) ? 0x02D9 : SDK_WHITE;
        int fg = (i == matrix_menu_sel) ? SDK_WHITE : SDK_BLACK;
        os_fill_rect(8, y, LCD_WIDTH_PX - 16, 30, bg);
        os_draw_string_medium(15, y + 7, fg, bg, options[i], false);
    }

    int help_y = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    os_fill_rect(0, help_y, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, help_y + 3, SDK_WHITE, 0x39E7,
                         "Haut/Bas: choix | EXE: ouvrir | ESC: calculatrice", false);
    sync_screen();
}

static void graph_draw_line(int x0, int y0, int x1, int y1, int color) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (x0 >= 0 && x0 < LCD_WIDTH_PX && y0 >= 0 && y0 < LCD_HEIGHT_PX)
            os_set_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void graph_draw_circle(int cx, int cy, int radius, int color) {
    int x = radius, y = 0, err = 1 - radius;
    while (x >= y) {
        int px[8] = {cx+x, cx+y, cx-y, cx-x, cx-x, cx-y, cx+y, cx+x};
        int py[8] = {cy+y, cy+x, cy+x, cy+y, cy-y, cy-x, cy-x, cy-y};
        for (int i = 0; i < 8; ++i)
            if (px[i] >= 0 && px[i] < LCD_WIDTH_PX && py[i] >= 0 && py[i] < LCD_HEIGHT_PX)
                os_set_pixel(px[i], py[i], color);
        ++y;
        if (err < 0) err += 2 * y + 1;
        else { --x; err += 2 * (y - x) + 1; }
    }
}

static void draw_complex_view(void) {
    double z0_re = strtod(champ_z0_re, NULL);
    double z0_im = strtod(champ_z0_im, NULL);
    double R     = strtod(champ_R, NULL);

    double xmin = etude_courante.xmin;
    double xmax = etude_courante.xmax;
    double ymin = etude_courante.ymin;
    double ymax = etude_courante.ymax;
    if (xmin >= xmax) { xmin = -5.0; xmax = 5.0; }
    if (ymin >= ymax) { ymin = -5.0; ymax = 5.0; }

    int help_y = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    int info_y = help_y - 16;
    int plot_top = 20;
    int plot_bottom = info_y - 2;
    int plot_h = plot_bottom - plot_top;
    if (plot_h < 20) plot_h = 20;

    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, SDK_WHITE);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);

    char titre[96];
    snprintf(titre, sizeof(titre), "C(%.2g%+.2gi, R=%.2g) | f(z)=%.16s",
             z0_re, z0_im, R, etude_courante.expr);
    os_draw_string_small(4, 4, SDK_WHITE, 0x39E7, titre, false);

    // Conversion affixe (x + i*y) -> pixels
    auto to_px = [&](double x) -> int {
        return (int)round(((x - xmin) / (xmax - xmin)) * (LCD_WIDTH_PX - 1));
    };
    auto to_py = [&](double y) -> int {
        return plot_bottom - (int)round(((y - ymin) / (ymax - ymin)) * (plot_h - 1));
    };

    // Axes Re(z) et Im(z)
    int ox = to_px(0.0);
    int oy = to_py(0.0);
    if (oy >= plot_top && oy <= plot_bottom) {
        graph_draw_line(0, oy, LCD_WIDTH_PX - 1, oy, 0x8410);
        os_draw_string_small(LCD_WIDTH_PX - 18, (oy - 12 >= plot_top) ? oy - 12 : oy + 2,
                             SDK_BLACK, SDK_WHITE, "Re", false);
    }
    if (ox >= 0 && ox < LCD_WIDTH_PX) {
        graph_draw_line(ox, plot_top, ox, plot_bottom, 0x8410);
        os_draw_string_small((ox + 3 < LCD_WIDTH_PX - 18) ? ox + 3 : ox - 18, plot_top + 2,
                             SDK_BLACK, SDK_WHITE, "Im", false);
    }

    // Centre z0 (croix rouge)
    int cx = to_px(z0_re);
    int cy = to_py(z0_im);
    if (cy >= plot_top && cy <= plot_bottom) {
        graph_draw_line(cx - 3, cy, cx + 3, cy, COLOR_RED);
        graph_draw_line(cx, cy - 3, cx, cy + 3, COLOR_RED);
    }

    // Contour circulaire C(z0, R) en bleu (sens direct)
    if (R > 0.0) {
        const int nb_seg = 100;
        int prev_x = to_px(z0_re + R);
        int prev_y = to_py(z0_im);
        for (int i = 1; i <= nb_seg; ++i) {
            double t = (2.0 * PI * i) / nb_seg;
            int px = to_px(z0_re + R * cos(t));
            int py = to_py(z0_im + R * sin(t));
            if (prev_y >= plot_top && prev_y <= plot_bottom &&
                py >= plot_top && py <= plot_bottom) {
                graph_draw_line(prev_x, prev_y, px, py, COLOR_BLUE);
            }
            prev_x = px;
            prev_y = py;
        }
    }

    // Bandeau résultat de l'intégrale de contour
    os_fill_rect(0, info_y, LCD_WIDTH_PX, 16, 0xEF7D);
    os_draw_string_small(4, info_y + 2, SDK_BLACK, 0xEF7D, resultat_complexe, false);

    os_fill_rect(0, help_y, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, help_y + 3, SDK_WHITE, 0x39E7,
        "Fleches:z0 | +/-:R | ESC:Menu", false);
    sync_screen();
}

void draw_red(const std::vector<std::vector<int>>& mat) {
    int n = (int)mat.size();

    if (n <= 0 || n > MATRIX_MAX_VERTICES)
        return;

    for (int i = 0; i < n; i++) {
        if ((int)mat[i].size() != n)
            return;
    }

    int cx = LCD_WIDTH_PX / 2;

    int help_y = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    int graph_top = 22;
    int graph_bottom = help_y - 4;

    int cy = (graph_top + graph_bottom) / 2;

    int radius_y = (graph_bottom - graph_top) / 2 - 15;
    int radius_x = LCD_WIDTH_PX / 2 - 28;

    int radius = radius_y < radius_x ? radius_y : radius_x;

    if (radius < 18)
        radius = 18;

    int vx[MATRIX_MAX_VERTICES];
    int vy[MATRIX_MAX_VERTICES];

    for (int i = 0; i < n; i++) {
        double angle = -M_PI / 2.0 + 2.0 * M_PI * i / n;

        vx[i] = cx + (int)(radius * cos(angle));
        vy[i] = cy + (int)(radius * sin(angle));
    }

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {

            if (mat[i][j] == 1 || mat[j][i] == 1) {
                graph_draw_line(
                    vx[i], vy[i],
                    vx[j], vy[j],
                    COLOR_RED
                );
            }
        }
    }

    sync_screen();
}

static void draw_graph(void){
    int cx = LCD_WIDTH_PX / 2;
    int help_y = LCD_HEIGHT_PX - 2 * prime_statusarea - 16;
    int graph_top = 22;
    int graph_bottom = help_y - 4;
    int cy = (graph_top + graph_bottom) / 2;
    int radius_y = (graph_bottom - graph_top) / 2 - 15;
    int radius_x = LCD_WIDTH_PX / 2 - 28;
    int radius = radius_y < radius_x ? radius_y : radius_x;
    if (radius < 18) radius = 18;
    const int vertex_radius = 10;
    int vx[MATRIX_MAX_VERTICES], vy[MATRIX_MAX_VERTICES];
    int n = adjacency_vertex_count;

    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, SDK_WHITE);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);
    os_draw_string_small(5, 4, SDK_WHITE, 0x39E7, "MINIMUM SPANNING TREE - GRAPHE", false);

    if (n <= 0) {
        os_draw_string_medium(10, 70, SDK_BLACK, SDK_WHITE, "Aucun graphe defini", false);
        sync_screen();
        return;
    }

    for (int i = 0; i < n; ++i) {
        double angle = -1.57079632679489661923 + 6.28318530717958647692 * i / n;
        vx[i] = cx + (int)(radius * cos(angle));
        vy[i] = cy + (int)(radius * sin(angle));
    }

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            double wij = adjacency_matrix[i][j];
            double wji = adjacency_matrix[j][i];
            if (wij != 0.0 || wji != 0.0) {
                graph_draw_line(vx[i], vy[i], vx[j], vy[j], 0x4208);
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        graph_draw_circle(vx[i], vy[i], vertex_radius, 0x001F);
        os_fill_rect(vx[i] - 7, vy[i] - 5, 14, 10, SDK_WHITE);
        char label[4];
        snprintf(label, sizeof(label), "%d", i + 1);
        os_draw_string_small(vx[i] - (i + 1 < 10 ? 3 : 6), vy[i] - 4,
                             SDK_BLACK, SDK_WHITE, label, false);
    }

    os_fill_rect(0, help_y, LCD_WIDTH_PX, 18, 0x39E7);
    os_draw_string_small(4, help_y + 3, SDK_WHITE, 0x39E7,
                         "Aretes = poids non nul | ESC: retour au menu", false);
    sync_screen();
}

static void draw_mst_graph(void) {
    draw_graph();
    Graphe<double> graphe(adjacency_matrix_to_vector());
    vector<vector<int>> mat_mst= graphe.MST().get_mat();
    draw_red(mat_mst);
}

void draw_tsp_graph(void){
    draw_graph();
    Graphe<double> graphe(adjacency_matrix_to_vector());
    vector<vector<int>> mat_tsp= vect_to_mat(graphe.TSP(),adjacency_vertex_count);
    draw_red(mat_tsp);
}

static void draw_algo_placeholder(void) {
    os_fill_rect(0, 0, LCD_WIDTH_PX, LCD_HEIGHT_PX, 0xEF7D);
    os_fill_rect(0, 0, LCD_WIDTH_PX, 20, 0x39E7);
    os_draw_string_small(5, 4, SDK_WHITE, 0x39E7, algo_placeholder_title, false);
    os_draw_string_medium(12, 75, SDK_BLACK, 0xEF7D, "Fonctionnalite a venir", false);
    os_draw_string_small(12, 105, SDK_BLACK, 0xEF7D, "La matrice reste en memoire.", false);
    os_draw_string_small(12, 135, SDK_BLACK, 0xEF7D, "ESC : retour au menu", false);
    sync_screen();
}

static void traiter_touche_matrix_menu(int key) {
    if (key == KEY_CTRL_UP) {
        matrix_menu_sel = (matrix_menu_sel + 1) % 2;
    } else if (key == KEY_CTRL_DOWN) {
        matrix_menu_sel = (matrix_menu_sel + 1) % 2;
    } else if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_CALC;
    } else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        if (matrix_menu_sel == 0) {
            mode_actuel = MODE_MST_VIEW;
        }
        if (matrix_menu_sel == 1) {
            mode_actuel = MODE_TSP_VIEW;
        }
    }
}

/* =====================================================
   EVALUATION (DELEGUEE A maths/base/eval_base.cc)
   ===================================================== */
static int calculer_expression(double *resultat) {
    *resultat = eval_r(expression, 0.0);
    return isfinite(*resultat);
}

/* =====================================================
   GESTION DE L'EXPRESSION (CALCULATRICE)
   ===================================================== */
static const char *copy_line(void) {
    return expression;
}

static void ajouter_texte(const char *texte) {
    if (resultat_affiche) {
        strcpy(expression, "");
        resultat_affiche = 0;
    }
    if (strlen(expression) + strlen(texte) < sizeof(expression)) {
        strcat(expression, texte);
    }
}

static int parentheses_ouvertes(void) {
    int compteur = 0;
    for (int i = 0; expression[i]; i++) {
        if (expression[i] == '(') compteur++;
        else if (expression[i] == ')') compteur--;
    }
    return compteur;
}

static void nouvelle_expression(void) {
    strcpy(expression, "");
    strcpy(saisie, "0");
    erreur = 0;
    resultat_affiche = 0;
}

static void afficher_resultat(void) {
    const char *debut = expression;
    int longueur = strlen(expression);
    if (longueur > 39) debut = expression + longueur - 39;

    os_fill_rect(0, 75, LCD_WIDTH_PX, 65, SDK_WHITE);
    os_draw_string(5, 80, SDK_BLACK, SDK_WHITE, debut, false);

    if (erreur) strcpy(saisie, "Erreur");
    os_draw_string(5, 110, SDK_BLACK, SDK_WHITE, resultat_affiche || erreur ? saisie : "", false);
    sync_screen();
}

/* =====================================================
   TRAITEMENT DES TOUCHES (CALCULATRICE)
   ===================================================== */
static void traiter_touche(int key) {
    printf("Valeur : %d\n", key);
    if (erreur && key != KEY_CTRL_AC) return;

    if (key >= '0' && key <= '9') {
        char texte[2] = {(char)key, '\0'};
        ajouter_texte(texte);
    }
    else if (key == KEY_CHAR_DP)    ajouter_texte(".");
    else if (key == KEY_CHAR_PLUS)  ajouter_texte("+");
    else if (key == KEY_CHAR_MINUS) ajouter_texte("-");
    else if (key == KEY_CHAR_MULT)  ajouter_texte("*");
    else if (key == KEY_CHAR_DIV)   ajouter_texte("/");
    else if (key == KEY_CHAR_LPAR)  ajouter_texte("(");
    else if (key == KEY_CHAR_RPAR) {
        if (parentheses_ouvertes() > 0) ajouter_texte(")");
    }
    else if (key == 129) ajouter_texte("sin(");
    else if (key == 130) ajouter_texte("cos(");
    else if (key == 131) ajouter_texte("tan(");
    else if (key == 133) ajouter_texte("ln(");
    else if (key == 149) ajouter_texte("log(");
    else if (key == 165) ajouter_texte("exp(");
    else if (key == 134) ajouter_texte("sqrt(");
    else if (key == 139) ajouter_texte("^2");
    else if (key == 168) ajouter_texte("^");
    else if (key == 208) ajouter_texte("pi");
    else if (key == KEY_CHAR_EQUAL || key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        if (strlen(expression) == 0) return;
        double resultat;
        if (calculer_expression(&resultat)) {
            mem = resultat;
            snprintf(saisie, sizeof(saisie), "%.10g", resultat);
            erreur = 0;
            resultat_affiche = 1;
        } else {
            erreur = 1;
            strcpy(saisie, "Erreur");
        }
    }
    else if (key == KEY_CTRL_AC) {
        nouvelle_expression();
    }
    else if (key == KEY_CTRL_DEL) {
        if (resultat_affiche || erreur) {
            nouvelle_expression();
        } else {
            int longueur = strlen(expression);
            if (longueur > 0) expression[longueur - 1] = '\0';
        }
    }
    else if (key == 192) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.10g", mem);
        ajouter_texte(buf);
    }
}

/* =====================================================
   TRAITEMENT DES TOUCHES (EDITEUR DE GRAPHE)
   ===================================================== */
static void ajouter_au_champ(const char *txt) {
    char *cible = NULL;
    size_t max_len = 31;

    if (champ_sel == 0)      { cible = champ_expr; max_len = 127; }
    else if (champ_sel == 2) { cible = champ_xmin; }
    else if (champ_sel == 3) { cible = champ_xmax; }
    else if (champ_sel == 4) { cible = champ_ymin; }
    else if (champ_sel == 5) { cible = champ_ymax; }

    if (cible && strlen(cible) + strlen(txt) < max_len) {
        strcat(cible, txt);
    }
}

static void traiter_touche_graph_edit(int key) {
    if (key == KEY_CTRL_UP) {
        champ_sel = (champ_sel + 5) % 6;
    }
    else if (key == KEY_CTRL_DOWN) {
        champ_sel = (champ_sel + 1) % 6;
    }
    else if (champ_sel == 1 && key == KEY_CTRL_LEFT) {
        champ_type = static_cast<GraphType>(
            (static_cast<int>(champ_type) + 2) % 3
        );
    }
    else if (champ_sel == 1 && key == KEY_CTRL_RIGHT) {
        champ_type = static_cast<GraphType>(
            (static_cast<int>(champ_type) + 1) % 3
        );
    }
    else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        strncpy(etude_courante.expr, champ_expr, sizeof(etude_courante.expr) - 1);
        etude_courante.expr[sizeof(etude_courante.expr) - 1] = '\0';
        etude_courante.type = champ_type;
        etude_courante.xmin = strtod(champ_xmin, NULL);
        etude_courante.xmax = strtod(champ_xmax, NULL);
        etude_courante.ymin = strtod(champ_ymin, NULL);
        etude_courante.ymax = strtod(champ_ymax, NULL);

        etudier_fonction(&etude_courante);
        resultat_etude[0] = '\0';
        if (etude_courante.type == TYPE_2D) {
            mode_actuel = MODE_GRAPH_MENU;
        } else if (etude_courante.type == TYPE_3D) {
            mode_actuel = MODE_GRAPH_VIEW;
        } else {
            resultat_complexe[0] = '\0';
            dernier_res_re = NAN;
            dernier_res_im = NAN;
            complex_menu_sel = 0;
            mode_actuel = MODE_COMPLEX_MENU;
        }
    }
    else if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_CALC;
    }
    else if (key == KEY_CTRL_AC) {
        if (champ_sel == 0) champ_expr[0] = '\0';
        else if (champ_sel == 2) champ_xmin[0] = '\0';
        else if (champ_sel == 3) champ_xmax[0] = '\0';
        else if (champ_sel == 4) champ_ymin[0] = '\0';
        else if (champ_sel == 5) champ_ymax[0] = '\0';
    }
    else if (key == KEY_CTRL_DEL) {
        char *cible = (champ_sel == 0) ? champ_expr :
                      (champ_sel == 2) ? champ_xmin :
                      (champ_sel == 3) ? champ_xmax :
                      (champ_sel == 4) ? champ_ymin :
                      (champ_sel == 5) ? champ_ymax : NULL;
        if (cible && strlen(cible) > 0) cible[strlen(cible) - 1] = '\0';
    }
    else if (key == KEY_CTRL_XTT) {
        ajouter_au_champ((champ_type != TYPE_2D && champ_type != TYPE_3D) ? "z" : "x");
    }
    else if (key >= 32 && key < 127) {
        char buf[2] = { (char)key, '\0' };
        ajouter_au_champ(buf);
    }
    else if (key == 129) ajouter_au_champ("sin(");
    else if (key == 130) ajouter_au_champ("cos(");
    else if (key == 131) ajouter_au_champ("tan(");
    else if (key == 133) ajouter_au_champ("ln(");
    else if (key == 149) ajouter_au_champ("log(");
    else if (key == 165) ajouter_au_champ("exp(");
    else if (key == 134) ajouter_au_champ("sqrt(");
    else if (key == 139) ajouter_au_champ("^2");
    else if (key == 168) ajouter_au_champ("^");
    else if (key == 208) ajouter_au_champ("pi");
}

static void traiter_touche_graph_menu(int key) {
    if (key == KEY_CTRL_UP) {
        menu_sel = (menu_sel + 3) % 4;
    }
    else if (key == KEY_CTRL_DOWN) {
        menu_sel = (menu_sel + 1) % 4;
    }
    else if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_GRAPH_EDIT;
    }
    else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        if (menu_sel == 0) {
            input_mode = 0;
            input_sel = 0;
            mode_actuel = MODE_GRAPH_INPUT;
        }
        else if (menu_sel == 1) {
            input_mode = 1;
            input_sel = 0;
            mode_actuel = MODE_GRAPH_INPUT;
        }
        else if (menu_sel == 2) {
            double xm = 0, ym = 0;
            calculer_maximum(&etude_courante, &xm, &ym);
            snprintf(resultat_etude, sizeof(resultat_etude), "Max: y=%.4g (x=%.4g)", ym, xm);
        }
        else if (menu_sel == 3) {
            double xm = 0, ym = 0;
            calculer_minimum(&etude_courante, &xm, &ym);
            snprintf(resultat_etude, sizeof(resultat_etude), "Min: y=%.4g (x=%.4g)", ym, xm);
        }
    }
}

static void traiter_touche_graph_input(int key) {
    char *cible = (input_mode == 0) ? champ_x0 : (input_sel == 0 ? champ_a : champ_b);

    if (input_mode == 1 && (key == KEY_CTRL_UP || key == KEY_CTRL_DOWN)) {
        input_sel = 1 - input_sel;
    }
    else if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_GRAPH_MENU;
    }
    else if (key == KEY_CTRL_AC) {
        cible[0] = '\0';
    }
    else if (key == KEY_CTRL_DEL) {
        int l = strlen(cible);
        if (l > 0) cible[l - 1] = '\0';
    }
    else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        if (input_mode == 0) {
            double x0 = strtod(champ_x0, NULL);
            double res = calculer_derivee(&etude_courante, x0);
            snprintf(resultat_etude, sizeof(resultat_etude), "f'(%.4g) = %.6g", x0, res);
        } else {
            double a = strtod(champ_a, NULL);
            double b = strtod(champ_b, NULL);
            double res = calculer_integrale(&etude_courante, a, b);
            snprintf(resultat_etude, sizeof(resultat_etude), "Int[%.3g,%.3g] = %.6g", a, b, res);
        }
        mode_actuel = MODE_GRAPH_MENU;
    }
    else if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
        int l = strlen(cible);
        if (l < 31) {
            cible[l] = (char)key;
            cible[l + 1] = '\0';
        }
    }
}

/* =====================================================
   TRAITEMENT DES TOUCHES (ETUDE COMPLEXE)
   ===================================================== */
static void traiter_touche_complex_menu(int key) {
    if (key == KEY_CTRL_UP) {
        complex_menu_sel = (complex_menu_sel + 3) % 4;
    }
    else if (key == KEY_CTRL_DOWN) {
        complex_menu_sel = (complex_menu_sel + 1) % 4;
    }
    else if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_GRAPH_EDIT;
    }
    else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        if (complex_menu_sel == 0) {
            complex_input_sel = 0;
            mode_actuel = MODE_COMPLEX_INPUT;
        }
        else if (complex_menu_sel == 1) {
            if (!isfinite(dernier_res_re) || !isfinite(dernier_res_im)) {
                executer_calcul_complexe();
            }
            if (isfinite(dernier_res_re) && isfinite(dernier_res_im)) {
                double mod = complexe_module(dernier_res_re, dernier_res_im);
                snprintf(resultat_complexe, sizeof(resultat_complexe), "|I| = %.6g", mod);
            }
        }
        else if (complex_menu_sel == 2) {
            if (!isfinite(dernier_res_re) || !isfinite(dernier_res_im)) {
                executer_calcul_complexe();
            }
            if (isfinite(dernier_res_re) && isfinite(dernier_res_im)) {
                double arg = complexe_argument(dernier_res_re, dernier_res_im);
                snprintf(resultat_complexe, sizeof(resultat_complexe), "arg(I) = %.5f rad", arg);
            }
        }
        else if (complex_menu_sel == 3) {
            executer_calcul_complexe();
            mode_actuel = MODE_COMPLEX_VIEW;
        }
    }
}

static void traiter_touche_complex_input(int key) {
    char *cible = (complex_input_sel == 0) ? champ_z0_re :
                  (complex_input_sel == 1) ? champ_z0_im : champ_R;

    if (key == KEY_CTRL_UP) {
        complex_input_sel = (complex_input_sel + 2) % 3;
    }
    else if (key == KEY_CTRL_DOWN) {
        complex_input_sel = (complex_input_sel + 1) % 3;
    }
    else if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_COMPLEX_MENU;
    }
    else if (key == KEY_CTRL_AC) {
        cible[0] = '\0';
    }
    else if (key == KEY_CTRL_DEL) {
        int l = strlen(cible);
        if (l > 0) cible[l - 1] = '\0';
    }
    else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        executer_calcul_complexe();
        mode_actuel = MODE_COMPLEX_MENU;
    }
    else if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
        int l = strlen(cible);
        if (l < 31) {
            cible[l] = (char)key;
            cible[l + 1] = '\0';
        }
    }
}

static void traiter_touche_complex_view(int key) {
    if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_COMPLEX_MENU;
        return;
    }

    double z0_re = strtod(champ_z0_re, NULL);
    double z0_im = strtod(champ_z0_im, NULL);
    double R     = strtod(champ_R, NULL);

    double span = (etude_courante.xmax > etude_courante.xmin)
                ? (etude_courante.xmax - etude_courante.xmin) : 10.0;
    double pas = span / 40.0;
    int modifie = 0;

    if (key == KEY_CTRL_LEFT)  { z0_re -= pas; modifie = 1; }
    if (key == KEY_CTRL_RIGHT) { z0_re += pas; modifie = 1; }
    if (key == KEY_CTRL_UP)    { z0_im += pas; modifie = 1; }
    if (key == KEY_CTRL_DOWN)  { z0_im -= pas; modifie = 1; }
    if (key == KEY_CHAR_PLUS)  { R += pas;     modifie = 1; }
    if (key == KEY_CHAR_MINUS && R > pas * 1.1) { R -= pas; modifie = 1; }

    if (modifie) {
        snprintf(champ_z0_re, sizeof(champ_z0_re), "%.4g", z0_re);
        snprintf(champ_z0_im, sizeof(champ_z0_im), "%.4g", z0_im);
        snprintf(champ_R,     sizeof(champ_R),     "%.4g", R);
        executer_calcul_complexe();
    }
}

/* =====================================================
   TRAITEMENT DES TOUCHES : MATRICE D'ADJACENCE
   ===================================================== */
static void traiter_touche_matrix_size(int key) {
    if (key == KEY_CTRL_EXIT) {
        mode_actuel = MODE_CALC;
    }
    else if (key == KEY_CTRL_AC) {
        matrix_size_text[0] = '\0';
    }
    else if (key == KEY_CTRL_DEL) {
        int len = (int)strlen(matrix_size_text);
        if (len > 0) matrix_size_text[len - 1] = '\0';
    }
    else if (key >= '0' && key <= '9') {
        int len = (int)strlen(matrix_size_text);
        if (len < 2) {
            matrix_size_text[len] = (char)key;
            matrix_size_text[len + 1] = '\0';
        }
    }
    else if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        int n = atoi(matrix_size_text);
        if (n < 1 || n > MATRIX_MAX_VERTICES) {
            strcpy(matrix_size_text, "3");
            return;
        }

        adjacency_vertex_count = n;
        memset(adjacency_matrix, 0, sizeof(adjacency_matrix));
        matrix_cursor_row = 0;
        matrix_cursor_col = 0;
        matrix_saved = 0;
        matrix_cell_editing = 0;
        matrix_cell_text[0] = '\0';
        mode_actuel = MODE_MATRIX_EDIT;
    }
}

static void valider_cellule_matrice(void) {
    if (!matrix_cell_editing) return;
    if (matrix_cell_text[0] == '\0') {
        adjacency_matrix[matrix_cursor_row][matrix_cursor_col] = 0.0;
    } else {
        char *fin = NULL;
        double valeur = strtod(matrix_cell_text, &fin);
        if (fin != matrix_cell_text && *fin == '\0' && isfinite(valeur)) {
            adjacency_matrix[matrix_cursor_row][matrix_cursor_col] = valeur;
        }
    }
    matrix_cell_editing = 0;
    matrix_cell_text[0] = '\0';
}

static void traiter_touche_matrix_edit(int key) {
    if (key == KEY_CTRL_EXIT) {
        valider_cellule_matrice();
        mode_actuel = MODE_CALC;
        return;
    }

    if (key == KEY_CTRL_UP || key == KEY_CTRL_DOWN ||
        key == KEY_CTRL_LEFT || key == KEY_CTRL_RIGHT) {
        valider_cellule_matrice();
        if (key == KEY_CTRL_UP)
            matrix_cursor_row = (matrix_cursor_row + adjacency_vertex_count - 1) % adjacency_vertex_count;
        else if (key == KEY_CTRL_DOWN)
            matrix_cursor_row = (matrix_cursor_row + 1) % adjacency_vertex_count;
        else if (key == KEY_CTRL_LEFT)
            matrix_cursor_col = (matrix_cursor_col + adjacency_vertex_count - 1) % adjacency_vertex_count;
        else
            matrix_cursor_col = (matrix_cursor_col + 1) % adjacency_vertex_count;
        return;
    }

    if (key == KEY_CTRL_EXE || key == '\n' || key == KEY_CHAR_CR) {
        valider_cellule_matrice();
        matrix_saved = 1;
        matrix_menu_sel = 0;
        mode_actuel = MODE_MATRIX_MENU;
        return;
    }

    if (key == KEY_CTRL_AC) {
        matrix_cell_text[0] = '\0';
        matrix_cell_editing = 1;
        return;
    }

    if (key == KEY_CTRL_DEL) {
        if (!matrix_cell_editing) {
            matrix_cell_text[0] = '\0';
            matrix_cell_editing = 1;
        } else {
            int len = (int)strlen(matrix_cell_text);
            if (len > 0) matrix_cell_text[len - 1] = '\0';
        }
        return;
    }

    if ((key >= '0' && key <= '9') || key == '.' || key == '-') {
        if (!matrix_cell_editing) {
            matrix_cell_text[0] = '\0';
            matrix_cell_editing = 1;
        }
        int len = (int)strlen(matrix_cell_text);
        if (len < (int)sizeof(matrix_cell_text) - 1) {
            if (key == '-' && len != 0) return;
            if (key == '.' && strchr(matrix_cell_text, '.') != NULL) return;
            matrix_cell_text[len] = (char)key;
            matrix_cell_text[len + 1] = '\0';
        }
    }
}

/* =====================================================
   MAIN
   ===================================================== */
int main(int argc, char *argv[]) {
    sdk_args(argc, argv);
    sdk_init();
    sdk_copy_handler = copy_line;

    while (1) {
        if (mode_actuel == MODE_CALC)                  draw_screen();
        else if (mode_actuel == MODE_GRAPH_EDIT)       draw_graph_edit();
        else if (mode_actuel == MODE_GRAPH_MENU)       draw_graph_menu();
        else if (mode_actuel == MODE_GRAPH_INPUT)      draw_graph_input();
        else if (mode_actuel == MODE_GRAPH_VIEW)       draw_graph_view();
        else if (mode_actuel == MODE_COMPLEX_MENU)     draw_complex_menu();
        else if (mode_actuel == MODE_COMPLEX_INPUT)    draw_complex_input();
        else if (mode_actuel == MODE_COMPLEX_VIEW)     draw_complex_view();
        else if (mode_actuel == MODE_MATRIX_SIZE)      draw_matrix_size();
        else if (mode_actuel == MODE_MATRIX_EDIT)      draw_matrix_edit();
        else if (mode_actuel == MODE_MATRIX_MENU)      draw_matrix_menu();
        else if (mode_actuel == MODE_MST_VIEW)         draw_mst_graph();
        else if (mode_actuel == MODE_ALGO_PLACEHOLDER) draw_algo_placeholder();
        else if (mode_actuel == MODE_TSP_VIEW)         draw_tsp_graph();

        int key = getkey(1);
        if (key == KEY_SHUTDOWN) break;

        if (mode_actuel == MODE_CALC) {
            if (key == KEY_CTRL_EXIT) break;
            if (key == KEY_CTRL_F5) {
                matrix_size_text[0] = '\0';
                strcpy(matrix_size_text, "3");
                mode_actuel = MODE_MATRIX_SIZE;
            } else if (key == KEY_CTRL_F1 || key == KEY_CTRL_F2) {
                mode_actuel = MODE_GRAPH_EDIT;
            } else if (key != KEY_CTRL_NOP) {
                traiter_touche(key);
            }
        }
        else if (mode_actuel == MODE_GRAPH_EDIT) {
            if (key != KEY_CTRL_NOP) traiter_touche_graph_edit(key);
        }
        else if (mode_actuel == MODE_GRAPH_MENU) {
            if (key != KEY_CTRL_NOP) traiter_touche_graph_menu(key);
        }
        else if (mode_actuel == MODE_GRAPH_INPUT) {
            if (key != KEY_CTRL_NOP) traiter_touche_graph_input(key);
        }
        else if (mode_actuel == MODE_GRAPH_VIEW) {
            if (key == KEY_CTRL_EXIT) mode_actuel = MODE_GRAPH_EDIT;
        }
        else if (mode_actuel == MODE_COMPLEX_MENU) {
            if (key != KEY_CTRL_NOP) traiter_touche_complex_menu(key);
        }
        else if (mode_actuel == MODE_COMPLEX_INPUT) {
            if (key != KEY_CTRL_NOP) traiter_touche_complex_input(key);
        }
        else if (mode_actuel == MODE_COMPLEX_VIEW) {
            if (key != KEY_CTRL_NOP) traiter_touche_complex_view(key);
        }
        else if (mode_actuel == MODE_MATRIX_SIZE) {
            if (key != KEY_CTRL_NOP) traiter_touche_matrix_size(key);
        }
        else if (mode_actuel == MODE_MATRIX_EDIT) {
            if (key != KEY_CTRL_NOP) traiter_touche_matrix_edit(key);
        }
        else if (mode_actuel == MODE_MATRIX_MENU) {
            if (key != KEY_CTRL_NOP) traiter_touche_matrix_menu(key);
        }
        else if (mode_actuel == MODE_MST_VIEW) {
            if (key == KEY_CTRL_EXIT) mode_actuel = MODE_MATRIX_MENU;
        }
        else if (mode_actuel == MODE_TSP_VIEW) {
            if (key == KEY_CTRL_EXIT) mode_actuel = MODE_MATRIX_MENU;
        }
        else if (mode_actuel == MODE_ALGO_PLACEHOLDER) {
            if (key == KEY_CTRL_EXIT) mode_actuel = MODE_MATRIX_MENU;
        }
    }

    sdk_end();
    return 0;
}