// ---------------------------------------------------------------------------
// splitting.cpp  Question A.4 : "sequence splitting" (fixed spacing)
//
//   splitting save    N K  : sauve N statuts status1..statusN espaces de K tirages
//                            et affiche les N*K nombres tires (sequence de reference)
//   splitting restore N K  : pour chaque statusI, restoreStatus puis K tirages
//
// Si la decoupe est correcte, la concatenation des N blocs "restore" est
// exactement la sequence de reference produite par "save".
// ---------------------------------------------------------------------------
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "CLHEP/Random/MTwistEngine.h"

/**
 * @brief Sauve (save) ou recharge (restore) N statuts espaces de K tirages
 *        et affiche les K nombres de chaque bloc.
 * @param argc,argv  "save N K" ou "restore N K".
 * @return 0 si OK, 1 en cas d'erreur d'usage.
 */
int main(int argc, char **argv)
{
    if (argc != 4 || (strcmp(argv[1], "save") && strcmp(argv[1], "restore"))) {
        fprintf(stderr, "usage: %s save|restore N K\n", argv[0]);
        return 1;
    }
    const bool save = !strcmp(argv[1], "save");
    const int  N = atoi(argv[2]);
    const long K = atol(argv[3]);

    CLHEP::MTwistEngine mt;                     // graine par defaut : reproductible

    for (int s = 1; s <= N; s++) {
        std::string name = "status" + std::to_string(s);
        if (save) mt.saveStatus(name.c_str());  // statut AVANT les K tirages du bloc s
        else      mt.restoreStatus(name.c_str());

        printf("%-9s:", name.c_str());
        for (long i = 0; i < K; i++) printf(" %.10f", mt.flat());
        printf("\n");
    }
    return 0;
}
