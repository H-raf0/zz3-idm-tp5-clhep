// ---------------------------------------------------------------------------
// sim3DSphere.cpp  Questions C.1 et C.2 : Monte Carlo sur la sphere de rayon 1
//
// On tire des points uniformes dans le cube [0,1]^3 (1/8 de [-1,1]^3).
// La proportion p de points avec x^2+y^2+z^2 <= 1 estime (4/3 pi)/8, donc
//      volume  V = 8 p           (valeur exacte 4/3 pi = 4.18879...)
//      surface S = dV/dr = 3 V   (pour r = 1, valeur exacte 4 pi = 12.56637...)
// Le sujet parle de "surface" : on donne les deux, S se deduit de V.
// Chaque point consomme exactement 3 tirages : 1e9 points = 3e9 tirages,
// ce qui correspond exactement a l'espacement des statuts StatusXX.
//
// Modes :
//   sim3DSphere StatusXX [NPOINTS]        une replication a partir d'un statut (C.2)
//   sim3DSphere --stream R [NPOINTS]      R replications a la suite sur UN SEUL
//                                         flux MT (graine par defaut) (C.1)
// Sortie : une ligne par replication  "rep volume surface temps"
// ---------------------------------------------------------------------------
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include "CLHEP/Random/MTwistEngine.h"

/**
 * @brief Estime le volume de la sphere unite avec n points uniformes dans [0,1]^3.
 * @param mt  Generateur MT (consomme exactement 3n tirages).
 * @param n   Nombre de points.
 * @return    Estimation du volume : 8 * (points dans la sphere) / n.
 */
static double replicate(CLHEP::MTwistEngine &mt, long long n)
{
    long long inside = 0;
    for (long long i = 0; i < n; i++) {
        double x = mt.flat(), y = mt.flat(), z = mt.flat();
        if (x * x + y * y + z * z <= 1.0) inside++;
    }
    return 8.0 * (double)inside / (double)n;           // estimation du volume
}

/**
 * @brief Lance une replication, la chronometre et affiche "label volume surface temps".
 * @param mt     Generateur positionne au debut du flux voulu.
 * @param label  Nom de la replication affiche en debut de ligne.
 * @param n      Nombre de points.
 * @return       Rien (resultat sur la sortie standard).
 */
static void run(CLHEP::MTwistEngine &mt, const char *label, long long n)
{
    auto t0 = std::chrono::steady_clock::now();
    double v = replicate(mt, n);
    double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("%s %.10f %.10f %.2f\n", label, v, 3.0 * v, t);
    fflush(stdout);
}

/**
 * @brief Point d'entree.
 * @param argc,argv  "StatusXX [N]" : une replication depuis un statut (C.2) ;
 *                   "--stream R [N]" : R replications a la suite sur un seul flux (C.1).
 * @return 0 si OK, 1 en cas d'erreur d'usage.
 */
int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s StatusXX [N] | --stream R [N]\n", argv[0]);
        return 1;
    }
    CLHEP::MTwistEngine mt;

    if (!strcmp(argv[1], "--stream")) {
        int R       = argc > 2 ? atoi(argv[2]) : 10;
        long long n = argc > 3 ? atoll(argv[3]) : 1000000000LL;
        char label[32];
        for (int r = 1; r <= R; r++) {
            snprintf(label, sizeof label, "%02d", r);
            run(mt, label, n);
        }
    } else {
        long long n = argc > 2 ? atoll(argv[2]) : 1000000000LL;
        mt.restoreStatus(argv[1]);
        const char *base = strrchr(argv[1], '/');
        run(mt, base ? base + 1 : argv[1], n);
    }
    return 0;
}
