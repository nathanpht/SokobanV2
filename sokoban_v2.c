#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>   

#define TAILLE 12
#define TAILLE_DEPLACEMENTS 1000
#define ZOOM_MIN 1
#define ZOOM_MAX 3

typedef char t_plateau[TAILLE][TAILLE];
typedef char t_tabDeplacement[TAILLE_DEPLACEMENTS];

/* ------------ Prototypes ------------ */
void chargerpartie(t_plateau plateau, const char fichier[]);
bool gagne(const t_plateau plateau);

void afficher_entete(const char fichier[], int nb_deplacements, int zoom);
void afficher_plateau(const t_plateau plateau, int zoom);
void trouver_joueur(const t_plateau plateau, int *x, int *y);
void deplacer(t_plateau plateau, char direction, int *nb_deplacements, char *codeDep);

int chargerDeplacements(t_tabDeplacement dep, const char fichier_dep[]);

/* NOUVEAUX PROTOTYPES MINIMAUX */
int optimiser_deplacements(t_tabDeplacement src, int n, t_tabDeplacement dest);
void sauver_deplacements(const char *nom, t_tabDeplacement dep, int n);

/* ------------ MAIN ------------ */
int main(void) {
    t_plateau plateau;
    t_tabDeplacement dep;

    /* NOUVEAUX TABLEAUX */
    t_tabDeplacement dep_joues;
    t_tabDeplacement dep_opt;

    char fichier_sok[128];
    char fichier_dep[128];

    int nb_deplacements = 0;
    int zoom = 1;

    int nb_dep_joues = 0;

    printf("Nom du fichier .sok a charger : ");
    if (scanf("%127s", fichier_sok) != 1) {
        fprintf(stderr, "Saisie invalide.\n");
        return EXIT_FAILURE;
    }

    printf("Nom du fichier .dep a charger : ");
    if (scanf("%127s", fichier_dep) != 1) {
        fprintf(stderr, "Saisie invalide.\n");
        return EXIT_FAILURE;
    }

    chargerpartie(plateau, fichier_sok);

    int nb_dep = chargerDeplacements(dep, fichier_dep);
    if (nb_dep < 0) {
        return EXIT_FAILURE;
    }

    for (int i = 0; i < nb_dep; i++) {
        if (gagne(plateau)) {
            break;
        }

        char in = dep[i]; /* maintenant les fichiers sont en zqsd */

        char codeDep = '\0';
        deplacer(plateau, in, &nb_deplacements, &codeDep);

        if (codeDep != '\0') {
            dep_joues[nb_dep_joues++] = codeDep;
        }
    }

    if (!gagne(plateau)) {
        printf("défaite\n");
        return 0;
    }

    int nb_opt = optimiser_deplacements(dep_joues, nb_dep_joues, dep_opt);

    if (nb_opt == nb_dep_joues) {
        printf("victoire sans opti\n");
    } else {
        printf("victoire avec opti\n");
        sauver_deplacements("save_prenom.dep", dep_opt, nb_opt);
    }

    return 0;
}

/* ------------ NOUVELLES FONCTIONS SIMPLES ------------ */

int optimiser_deplacements(t_tabDeplacement src, int n, t_tabDeplacement dest) {
    int k = 0;

    for (int i = 0; i < n; i++) {
        if (k > 0) {
            char a = dest[k - 1];
            char b = src[i];

            if ((a == 'z' && b == 's') || (a == 's' && b == 'z') ||
                (a == 'q' && b == 'd') || (a == 'd' && b == 'q')) {
                k--; /* on annule le coup précédent */
                continue;
            }
        }
        dest[k++] = src[i];
    }

    return k;
}

void sauver_deplacements(const char *nom, t_tabDeplacement dep, int n) {
    FILE *f = fopen(nom, "wb");
    if (!f) {
        printf("Erreur sauvegarde\n");
        return;
    }
    fwrite(dep, sizeof(char), n, f);
    fclose(f);
}

/* ------------ TES FONCTIONS D'ORIGINE (quasiment inchangées) ------------ */

int chargerDeplacements(t_tabDeplacement dep, const char fichier_dep[]) {
    FILE *f = fopen(fichier_dep, "rb");
    if (!f) {
        fprintf(stderr, "Erreur : impossible d'ouvrir %s\n", fichier_dep);
        return -1;
    }

    int nb = (int)fread(dep, sizeof(char), TAILLE_DEPLACEMENTS, f);
    fclose(f);

    return nb;
}

void afficher_entete(const char fichier[], int nb_deplacements, int zoom) {
    printf("=== SOKOBAN AUTO ===\n");
    printf("Fichier : %s\n", fichier);
    printf("Deplacements : %d\n", nb_deplacements);
    printf("Zoom : x%d\n\n", zoom);
}

void afficher_plateau(const t_plateau plateau, int zoom) {
    for (int i = 0; i < TAILLE; i++) {
        for (int repL = 0; repL < zoom; repL++) {
            for (int j = 0; j < TAILLE; j++) {
                char c = plateau[i][j];
                if (c == '*' || c == '$') c = '$';
                else if (c == '+' || c == '@') c = '@';
                for (int repC = 0; repC < zoom; repC++) {
                    putchar(c);
                }
            }
            putchar('\n');
        }
    }
}

void trouver_joueur(const t_plateau plateau, int *x, int *y) {
    for (int i = 0; i < TAILLE; i++) {
        for (int j = 0; j < TAILLE; j++) {
            if (plateau[i][j] == '@' || plateau[i][j] == '+') {
                *x = i;
                *y = j;
                return;
            }
        }
    }
}

bool gagne(const t_plateau plateau) {
    for (int i = 0; i < TAILLE; i++) {
        for (int j = 0; j < TAILLE; j++) {
            if (plateau[i][j] == '$') return false;
        }
    }
    return true;
}

void deplacer(t_plateau plateau, char direction, int *nb_deplacements, char *codeDep) {
    int dx = 0, dy = 0;
    int x, y;
    int nx, ny, nnx, nny;
    char case_suivante, case_apres;
    char joueur;
    bool joueur_sur_cible;
    bool aBouge = false;

    *codeDep = '\0';

    if (direction == 'z') dx = -1;
    else if (direction == 's') dx = 1;
    else if (direction == 'q') dy = -1;
    else if (direction == 'd') dy = 1;
    else return;

    trouver_joueur(plateau, &x, &y);
    nx = x + dx;
    ny = y + dy;

    if (nx < 0 || nx >= TAILLE || ny < 0 || ny >= TAILLE) return;

    case_suivante = plateau[nx][ny];
    joueur = plateau[x][y];
    joueur_sur_cible = (joueur == '+');

    if (case_suivante == ' ' || case_suivante == '.') {
        plateau[x][y] = joueur_sur_cible ? '.' : ' ';
        plateau[nx][ny] = (case_suivante == '.') ? '+' : '@';

        (*nb_deplacements)++;
        aBouge = true;
        *codeDep = direction;

    } else if (case_suivante == '$' || case_suivante == '*') {
        nnx = x + 2 * dx;
        nny = y + 2 * dy;
        if (nnx < 0 || nnx >= TAILLE || nny < 0 || nny >= TAILLE) return;

        case_apres = plateau[nnx][nny];
        if (case_apres == ' ' || case_apres == '.') {
            plateau[nnx][nny] = (case_apres == '.') ? '*' : '$';
            plateau[nx][ny] = (case_suivante == '*') ? '+' : '@';
            plateau[x][y] = joueur_sur_cible ? '.' : ' ';

            (*nb_deplacements)++;
            aBouge = true;
            *codeDep = direction;
        }
    }

    if (!aBouge) *codeDep = '\0';
}

void chargerpartie(t_plateau plateau, const char fichier[]) {
    FILE *f = fopen(fichier, "rb");
    if (!f) {
        fprintf(stderr, "Erreur : impossible d'ouvrir le fichier %s\n", fichier);
        exit(EXIT_FAILURE);
    }

    for (int ligne = 0; ligne < TAILLE; ligne++) {
        for (int col = 0; col < TAILLE; col++) {
            int c = fgetc(f);
            if (c == EOF) {
                fprintf(stderr, "Erreur : fichier %s incomplet.\n", fichier);
                fclose(f);
                exit(EXIT_FAILURE);
            }
            plateau[ligne][col] = (char)c;
        }

        int eol = fgetc(f);
        if (eol == '\r') {
            int eol2 = fgetc(f);
            if (eol2 != '\n' && eol2 != EOF) ungetc(eol2, f);
        } else if (eol != '\n' && eol != EOF) {
            ungetc(eol, f);
        }
    }

    fclose(f);
}
