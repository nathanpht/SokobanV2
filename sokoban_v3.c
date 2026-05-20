#include <stdlib.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

/* ================= PARAMETRES GENERAUX ================= */

#define FICHIER_RETOUR "fichier_opti.dep"

#define TAILLE 12
#define TAILLE_CHEMIN 25
#define NB_DIR 4
#define NB_ACTIONS 5
#define MAX_MOUV 300
#define MAX_CAISSES 144

#define IDX_X 0
#define IDX_Y 1

#define FIN_LIGNE_FICHIER '\n'

/* ================= TYPES ================= */

typedef char t_plateau[TAILLE][TAILLE];
typedef char t_historique[MAX_MOUV];
typedef char t_chemin[TAILLE_CHEMIN];

/* ================= CARACTERES DU JEU ================= */

const char CASE_VIDE        = ' ';
const char MUR              = '#';
const char CAISSE           = '$';
const char CIBLE            = '.';
const char JOUEUR            = '@';
const char CAISSE_SUR_CIBLE = '*';
const char JOUEUR_SUR_CIBLE = '+';

/* ================= DEPLACEMENTS ================= */

const int DEPLS[NB_DIR][2] = {
    {0, -1}, {-1, 0}, {0, 1}, {1, 0}
};

const char TOUCHES_ACTION[NB_ACTIONS] = {'z','q','s','d','u'};
const char TOUCHES_RETOUR[NB_DIR]     = {'h','g','b','d'};

typedef struct {
    int x_joueur;
    int y_joueur;

    int caisse_x[MAX_CAISSES];
    int caisse_y[MAX_CAISSES];

    int nb_caisses;
} t_etat;

typedef struct {
    t_etat etats[MAX_MOUV];
    int nb_etats;
} t_liste_etats;

typedef struct {
    t_plateau plateau;
    t_chemin  fichier;
    t_historique historique;

    int nb_mouv;

    int joueur_x;
    int joueur_y;
} t_jeu;

t_jeu creer_partie(void);

void deplacer_joueur(t_jeu *jeu, int dir);
void annuler_deplacement(t_jeu *jeu);

void remplacer_case(char *pos, char car_defaut, char car_cible);

bool victoire(t_jeu jeu);

void localiser_joueur(t_jeu *jeu);

bool est_cible(char c);
bool est_caisse(char c);
bool est_vide(char c);
bool est_joueur(char c);

int indice_deplacement(char c);

void charger_plateau(t_plateau plateau, char fichier[]);
void sauvegarder_mouvements(t_historique h, int n, char fichier[]);
void charger_mouvements(t_historique h, char fichier[], int *n);

/* ===== Lecture automatique ===== */

t_liste_etats execution_auto(t_jeu *jeu, t_historique mouvs, int n);
int action_possible(char touche, t_jeu *jeu);

t_etat encoder_positions(t_jeu *jeu);

int optimiser(t_liste_etats snaps, t_historique histo);

bool comparer_etats(t_etat e1, t_etat e2);
bool deplacer_etat(t_etat *etat, int dir);

void copier_historique(t_historique dest, t_historique src, int n);

int main(void) {

    t_jeu jeu;
    t_chemin fichier_mouvs;
    t_historique mouvements;

    int nb_mouv = 0;
    int nb_mouv_opti = 0;

    t_liste_etats snapshots;

    jeu = creer_partie();

    scanf("%s", fichier_mouvs);
    charger_mouvements(mouvements, fichier_mouvs, &nb_mouv);

    snapshots = execution_auto(&jeu, mouvements, nb_mouv);

    if (victoire(jeu)) {
        nb_mouv_opti = optimiser(snapshots, jeu.historique);
        printf("%d\n", nb_mouv_opti);
        sauvegarder_mouvements(jeu.historique, nb_mouv_opti, FICHIER_RETOUR);
    } else {
        printf("D\n");
    }

    return EXIT_SUCCESS;
}

t_jeu creer_partie(void) {

    t_jeu jeu;
    t_chemin nom_niveau;

    scanf("%s", nom_niveau);

    strcpy(jeu.fichier, nom_niveau);

    charger_plateau(jeu.plateau, jeu.fichier);

    localiser_joueur(&jeu);

    jeu.nb_mouv = 0;

    return jeu;
}

void charger_plateau(t_plateau plateau, char fichier[]) {

    FILE *f;
    char dernier;
    int y, x;

    f = fopen(fichier, "r");
    if (f == NULL) {
        fprintf(stderr, "ERREUR SUR FICHIER\n");
        exit(EXIT_FAILURE);
    }

    y = 0;
    while (y < TAILLE && !feof(f)) {

        x = 0;
        fread(&dernier, sizeof(char), 1, f);

        while (x < TAILLE) {

            if (dernier == FIN_LIGNE_FICHIER) {
                plateau[y][x] = CASE_VIDE;
            } else {
                plateau[y][x] = dernier;
                fread(&dernier, sizeof(char), 1, f);
            }

            x++;
        }

        while (dernier != FIN_LIGNE_FICHIER && !feof(f)) {
            fread(&dernier, sizeof(char), 1, f);
        }

        y++;
    }

    fclose(f);

    while (y < TAILLE) {
        for (x = 0; x < TAILLE; x++) {
            plateau[y][x] = CASE_VIDE;
        }
        y++;
    }
}

void localiser_joueur(t_jeu *jeu) {

    int x = 0, y = 0;
    char c = jeu->plateau[y][x];

    while (!est_joueur(c)) {
        x++;
        if (x >= TAILLE) {
            x = 0;
            y++;
        }
        c = jeu->plateau[y][x];
    }

    jeu->joueur_x = x;
    jeu->joueur_y = y;
}

bool victoire(t_jeu jeu) {

    int x, y;

    for (y = 0; y < TAILLE; y++) {
        for (x = 0; x < TAILLE; x++) {
            if (jeu.plateau[y][x] == CAISSE) {
                return false;
            }
        }
    }
    return true;
}

bool est_cible(char c) {
    return (c == CIBLE || c == CAISSE_SUR_CIBLE || c == JOUEUR_SUR_CIBLE);
}

bool est_caisse(char c) {
    return (c == CAISSE || c == CAISSE_SUR_CIBLE);
}

bool est_vide(char c) {
    return (c == CASE_VIDE || c == CIBLE);
}

bool est_joueur(char c) {
    return (c == JOUEUR || c == JOUEUR_SUR_CIBLE);
}

void deplacer_joueur(t_jeu *jeu, int dir) {

    int xj = jeu->joueur_x;
    int yj = jeu->joueur_y;

    int dx = DEPLS[dir][IDX_X];
    int dy = DEPLS[dir][IDX_Y];

    int x1 = xj + dx;
    int y1 = yj + dy;

    int x2 = x1 + dx;
    int y2 = y1 + dy;

    char *case_joueur = &jeu->plateau[yj][xj];
    char *case_suiv = &jeu->plateau[y1][x1];
    char *case_apres = &jeu->plateau[y2][x2];

    char code = TOUCHES_RETOUR[dir];

    if (est_caisse(*case_suiv)) {
        remplacer_case(case_apres, CAISSE, CAISSE_SUR_CIBLE);
        code -= 32;
    }

    remplacer_case(case_suiv, JOUEUR, JOUEUR_SUR_CIBLE);
    remplacer_case(case_joueur, CASE_VIDE, CIBLE);

    jeu->joueur_x = x1;
    jeu->joueur_y = y1;

    jeu->historique[jeu->nb_mouv++] = code;
}

void annuler_deplacement(t_jeu *jeu) {

    int xj, yj, xr, yr, xc, yc;
    char *case_joueur, *case_retour, *case_caisse;

    jeu->nb_mouv--;
    char dernier = jeu->historique[jeu->nb_mouv];

    int dir = indice_deplacement(dernier);

    int dx = DEPLS[dir][IDX_X];
    int dy = DEPLS[dir][IDX_Y];

    xj = jeu->joueur_x;
    yj = jeu->joueur_y;

    xr = xj - dx;
    yr = yj - dy;

    xc = xj + dx;
    yc = yj + dy;

    case_joueur = &jeu->plateau[yj][xj];
    case_retour = &jeu->plateau[yr][xr];
    case_caisse = &jeu->plateau[yc][xc];

    if (dernier < 95) {
        remplacer_case(case_caisse, CASE_VIDE, CIBLE);
        remplacer_case(case_joueur, CAISSE, CAISSE_SUR_CIBLE);
    } else {
        remplacer_case(case_joueur, CASE_VIDE, CIBLE);
    }

    remplacer_case(case_retour, JOUEUR, JOUEUR_SUR_CIBLE);

    jeu->joueur_x = xr;
    jeu->joueur_y = yr;
}

void remplacer_case(char *pos, char car_defaut, char car_cible) {

    if (est_cible(*pos)) {
        *pos = car_cible;
    } else {
        *pos = car_defaut;
    }
}

int indice_deplacement(char touche) {

    int i = 0;
    char t = touche;

    if (t < 95)
        t += 32;

    while (i < NB_ACTIONS && TOUCHES_RETOUR[i] != t) {
        i++;
    }

    if (i == NB_ACTIONS)
        return -1;

    return i;
}

int action_possible(char touche, t_jeu *jeu) {

    int idx = 0;
    int retour = -1;
    int dir;

    int x_test, y_test;
    char c_test;

    char touche_min = tolower(touche);

    while (idx < NB_ACTIONS && retour == -1) {
        if (touche_min == TOUCHES_ACTION[idx]) {
            retour = idx;
        }
        idx++;
    }

    if (retour >= 0 && retour < NB_DIR) {

        dir = retour;

        x_test = jeu->joueur_x + DEPLS[dir][IDX_X];
        y_test = jeu->joueur_y + DEPLS[dir][IDX_Y];
        c_test = jeu->plateau[y_test][x_test];

        if (c_test == MUR) {
            retour = -1;
        }
        else if (est_vide(c_test) && touche == touche_min) {
            retour = dir;
        }
        else if (est_caisse(c_test) && touche != touche_min) {

            x_test += DEPLS[dir][IDX_X];
            y_test += DEPLS[dir][IDX_Y];
            c_test = jeu->plateau[y_test][x_test];

            if (est_vide(c_test)) {
                retour = dir;
            } else {
                retour = -1;
            }
        }
        else {
            retour = -1;
        }
    }

    return retour;
}

void charger_mouvements(t_historique h, char fichier[], int *n) {

    FILE *f;
    char c;

    *n = 0;

    f = fopen(fichier, "r");
    if (f == NULL) {
        fprintf(stderr, "FICHIER NON TROUVE\n");
        exit(EXIT_FAILURE);
    }

    fread(&c, sizeof(char), 1, f);
    if (feof(f)) {
        fprintf(stderr, "FICHIER VIDE\n");
        exit(EXIT_FAILURE);
    }

    while (!feof(f)) {
        h[*n] = c;
        (*n)++;
        fread(&c, sizeof(char), 1, f);
    }

    fclose(f);
}

void sauvegarder_mouvements(t_historique h, int n, char fichier[]) {

    FILE *f = fopen(fichier, "w");
    fwrite(h, sizeof(char), n, f);
    fclose(f);
}

t_etat encoder_positions(t_jeu *jeu) {

    t_etat etat;
    int x = 0, y = 0;
    int nb = 0;

    etat.x_joueur = jeu->joueur_x;
    etat.y_joueur = jeu->joueur_y;

    while (y < TAILLE) {

        if (est_caisse(jeu->plateau[y][x])) {
            etat.caisse_x[nb] = x;
            etat.caisse_y[nb] = y;
            nb++;
        }

        x++;
        if (x == TAILLE) {
            x = 0;
            y++;
        }
    }

    etat.nb_caisses = nb;
    return etat;
}

t_liste_etats execution_auto(t_jeu *jeu, t_historique mouvs, int n) {

    t_liste_etats liste;
    int idx = 0;
    int action;

    liste.nb_etats = 0;

    while (!victoire(*jeu) && idx < n) {

        action = -1;

        while (action == -1 && idx < n) {
            action = action_possible(mouvs[idx], jeu);
            if (action == -1)
                idx++;
        }

        if (action < NB_DIR) {
            liste.etats[liste.nb_etats] = encoder_positions(jeu);
            liste.nb_etats++;
            deplacer_joueur(jeu, action);
            idx++;
        }
        else if (action >= NB_DIR) {
            annuler_deplacement(jeu);
            idx++;
        }
    }

    liste.etats[liste.nb_etats] = encoder_positions(jeu);
    liste.nb_etats++;

    return liste;
}

bool comparer_etats(t_etat e1, t_etat e2) {

    int i = 0;

    if (e1.x_joueur != e2.x_joueur)
        return false;

    if (e1.y_joueur != e2.y_joueur)
        return false;

    while (i < e1.nb_caisses) {

        if (e1.caisse_x[i] != e2.caisse_x[i])
            return false;

        if (e1.caisse_y[i] != e2.caisse_y[i])
            return false;

        i++;
    }

    return true;
}

bool deplacer_etat(t_etat *etat, int dir) {

    bool pousse = false;
    bool trie = false;

    int i;
    int x1, y1, x2, y2;

    etat->x_joueur += DEPLS[dir][IDX_X];
    etat->y_joueur += DEPLS[dir][IDX_Y];

    for (i = 0; i < etat->nb_caisses; i++) {
        if (etat->x_joueur == etat->caisse_x[i] &&
            etat->y_joueur == etat->caisse_y[i]) {

            pousse = true;
            etat->caisse_x[i] += DEPLS[dir][IDX_X];
            etat->caisse_y[i] += DEPLS[dir][IDX_Y];
        }
    }

    while (!trie && pousse) {
        trie = true;

        for (i = 0; i < etat->nb_caisses - 1; i++) {

            x1 = etat->caisse_x[i];
            y1 = etat->caisse_y[i];
            x2 = etat->caisse_x[i + 1];
            y2 = etat->caisse_y[i + 1];

            if (y1 > y2 || (y1 == y2 && x1 > x2)) {
                etat->caisse_x[i]     = x2;
                etat->caisse_y[i]     = y2;
                etat->caisse_x[i + 1] = x1;
                etat->caisse_y[i + 1] = y1;
                trie = false;
            }
        }
    }

    return pousse;
}

int optimiser(t_liste_etats snaps, t_historique histo) {

    int pos1 = 0, pos2;
    int dir;
    int nb = 0;

    bool pousse;
    t_etat e1, e2, e_test;
    t_historique opti;

    while (pos1 < snaps.nb_etats) {

        e1 = snaps.etats[pos1];
        pos2 = snaps.nb_etats - 1;

        if (pos1 == pos2) {
            pos1++;
        }

        while (pos2 > pos1) {

            e2 = snaps.etats[pos2];

            dir = 0;
            while (dir < NB_DIR) {

                e_test = e1;
                pousse = deplacer_etat(&e_test, dir);

                if (comparer_etats(e_test, e2)) {

                    opti[nb++] = pousse ?
                        toupper(TOUCHES_RETOUR[dir]) :
                        TOUCHES_RETOUR[dir];

                    pos1 = pos2;
                    dir = NB_DIR;
                }

                dir++;
            }

            pos2--;
        }
    }

    copier_historique(histo, opti, nb);
    return nb;
}

void copier_historique(t_historique dest, t_historique src, int n) {

    for (int i = 0; i < n; i++) {
        dest[i] = src[i];
    }
}
