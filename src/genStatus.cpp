// ---------------------------------------------------------------------------
// genStatus.cpp  Question A.5 : precalcul de 10 statuts MT espaces de 3e9 tirages
//
//   genStatus [NB_STATUS=10] [SPACING=3000000000] [DIR=.]
//
// Status01 = etat initial (graine par defaut de CLHEP),
// Status02 = etat apres 3e9 tirages, ..., Status10 = apres 27e9 tirages.
// Chaque simulation qui demarre sur StatusXX dispose donc d'un flux propre
// de 3e9 nombres qui ne recouvre pas celui des autres.
// Ce programme est sequentiel par nature : il faut derouler tout le flux.
// ---------------------------------------------------------------------------
#include <cstdio>
#include <cstdlib>
#include <string>
#include <chrono>
#include "CLHEP/Random/MTwistEngine.h"

/**
 * @brief Sauve NB statuts MT (Status01..), espaces de SPACING tirages.
 * @param argc,argv  [NB=10] [SPACING=3000000000] [DIR=.]
 * @return 0.
 */
int main(int argc, char **argv)
{
    const int   nb      = argc > 1 ? atoi(argv[1]) : 10;
    const unsigned long long spacing = argc > 2 ? strtoull(argv[2], 0, 10) : 3000000000ULL;
    const std::string dir = argc > 3 ? argv[3] : ".";

    CLHEP::MTwistEngine mt;
    char name[64];
    auto t0 = std::chrono::steady_clock::now();

    for (int s = 1; s <= nb; s++) {
        snprintf(name, sizeof name, "/Status%02d", s);
        mt.saveStatus((dir + name).c_str());
        double check = 0.0;                      // empeche le compilateur d'eliminer la boucle
        if (s < nb)
            for (unsigned long long i = 0; i < spacing; i++) check += mt.flat();
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        printf("Status%02d sauve  (t = %7.1f s, somme du bloc = %.6e)\n", s, t, check);
        fflush(stdout);
    }
    return 0;
}
