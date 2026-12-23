// ---------------------------------------------------------------------------
// sim3DNeutron.cpp  Question C.3 : transport de neutrons en 3D dans l'eau
//
// Modele (generalisation 3D des codes 1D/2D fournis) :
//   - plaque d'eau d'epaisseur T = 30 cm, infinie en y et z
//   - le neutron entre en x = 0 avec la direction (1,0,0)
//   - distance jusqu'a la collision suivante : loi exponentielle
//         d = -lambda * ln(U),   lambda = 2.86 cm (libre parcours moyen)
//   - a chaque collision : absorbe avec P_ABS = 0.3, sinon diffuse
//     de facon ISOTROPE en 3D : cos(theta) = 2U-1, phi = 2 pi U
//     (en 1D le neutron ne pouvait que repartir devant/derriere,
//      en 2D l'angle etait uniforme dans le plan)
//   - le neutron sort par la face arriere (x >= T)  -> transmis
//                    par la face avant   (x <  0)  -> reflechi (retrodiffuse)
//
// Bon generateur : MTwistEngine de CLHEP, flux independants obtenus par
// sequence splitting (StatusXX precalcules, espaces de 3e9 tirages).
// On compte les tirages pour verifier qu'une replication ne deborde JAMAIS
// sur le flux de la suivante (sinon les replications ne sont plus independantes).
//
// Modes :
//   sim3DNeutron StatusXX [N]          une replication (lancement parallele)
//   sim3DNeutron --seq R [N] [DIR]     les R replications a la suite dans un seul
//                                      processus (version sequentielle de reference)
// Sortie par replication :
//   rep transmis reflechis absorbes collisions_moy parcours_moy tirages temps
// ---------------------------------------------------------------------------
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <chrono>
#include "CLHEP/Random/MTwistEngine.h"

static const double THICKNESS = 30.0;      // cm
static const double LAMBDA    = 2.86;      // libre parcours moyen dans l'eau (cm)
static const double P_ABS     = 0.3;       // probabilite d'absorption a une collision
static const double TWO_PI    = 6.283185307179586;
static const unsigned long long MAX_DRAWS = 3000000000ULL;   // espacement des statuts

/**
 * @brief Generateur MT de CLHEP + compteur de tirages.
 *
 * Sert a verifier qu'une replication ne consomme jamais plus de 3e9 nombres
 * (sinon elle deborde sur le flux de la replication suivante).
 */
struct Rng {
    CLHEP::MTwistEngine mt;
    unsigned long long draws = 0;
    /**
     * @brief  Tire un nombre uniforme et incremente le compteur.
     * @return Reel dans ]0,1[ (jamais 0 : log(u) reste fini).
     */
    double u() { ++draws; return mt.flat(); }   // flat() est dans ]0,1[ : log(u) est fini
};

/**
 * @brief Compteurs d'une replication : issues des neutrons, collisions,
 *        longueur totale parcourue (cm).
 */
struct Stats {
    long long transmitted = 0, reflected = 0, absorbed = 0, collisions = 0;
    double path = 0.0;
};

/**
 * @brief Simule la trajectoire d'UN neutron dans la plaque d'eau.
 *
 * Boucle : distance exponentielle -> sortie (transmis/reflechi) ou collision
 * -> absorption (P_ABS) ou nouvelle direction isotrope.
 *
 * @param g  Generateur (consomme 1 tirage par vol + 3 par diffusion + 1 par test d'absorption).
 * @param s  Statistiques de la replication, mises a jour (issue, collisions, parcours).
 * @return   Rien.
 */
static void oneNeutron(Rng &g, Stats &s)
{
    double x = 0.0;                         // seule la profondeur compte pour la plaque
    double mu = 1.0;                        // cosinus directeur selon x (entree normale)
    double len = 0.0;

    for (;;) {
        double d = -LAMBDA * std::log(g.u());
        double xn = x + d * mu;

        if (xn >= THICKNESS) { len += (THICKNESS - x) / mu; s.transmitted++; break; }
        if (xn < 0.0)        { len += x / -mu;              s.reflected++;   break; }

        x = xn; len += d;
        s.collisions++;
        if (g.u() < P_ABS) { s.absorbed++; break; }

        // diffusion isotrope : direction uniforme sur la sphere unite.
        // Pour une plaque infinie en y,z seul mu = cos(theta) influence la suite ;
        // on tire quand meme phi pour garder la consommation d'un vrai code 3D
        // (position y,z utile si on voulait la tache laterale du faisceau).
        mu = 2.0 * g.u() - 1.0;
        double phi = TWO_PI * g.u();
        (void)phi;
    }
    s.path += len;
}

/**
 * @brief Fait une replication complete (n neutrons) et affiche une ligne de resultats.
 *
 * Sortie : label transmis reflechis absorbes collisions_moy parcours_moy tirages temps
 *
 * @param g      Generateur deja positionne sur son statut (restoreStatus).
 * @param label  Nom affiche en debut de ligne (ex. "Status03").
 * @param n      Nombre de neutrons.
 * @return       0 si la replication a consomme <= 3e9 tirages, 1 sinon (flux chevauches).
 */
static int replicate(Rng &g, const char *label, long long n)
{
    Stats s;
    g.draws = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (long long i = 0; i < n; i++) oneNeutron(g, s);
    double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    printf("%s %.8f %.8f %.8f %.6f %.6f %llu %.2f\n", label,
           (double)s.transmitted / n, (double)s.reflected / n, (double)s.absorbed / n,
           (double)s.collisions / n, s.path / n, g.draws, t);
    fflush(stdout);
    if (g.draws > MAX_DRAWS) {
        fprintf(stderr, "ERREUR %s : %llu tirages > 3e9, chevauchement des flux !\n",
                label, g.draws);
        return 1;
    }
    return 0;
}

/**
 * @brief Point d'entree.
 *
 * @param argc,argv  "StatusXX [N]"  : une replication a partir du fichier StatusXX ;
 *                   "--seq R [N] [DIR]" : R replications a la suite, chacune
 *                   rechargee depuis DIR/StatusXX (version sequentielle de reference).
 * @return 0 si tout s'est bien passe, 1 en cas d'erreur d'usage ou de depassement.
 */
int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s StatusXX [N] | --seq R [N] [DIR]\n", argv[0]);
        return 1;
    }
    Rng g;
    int err = 0;

    if (!strcmp(argv[1], "--seq")) {
        int R       = argc > 2 ? atoi(argv[2]) : 10;
        long long n = argc > 3 ? atoll(argv[3]) : 100000000LL;
        std::string dir = argc > 4 ? argv[4] : ".";
        char label[32];
        for (int r = 1; r <= R; r++) {
            snprintf(label, sizeof label, "Status%02d", r);
            g.mt.restoreStatus((dir + "/" + label).c_str());
            err |= replicate(g, label, n);
        }
    } else {
        long long n = argc > 2 ? atoll(argv[2]) : 100000000LL;
        g.mt.restoreStatus(argv[1]);
        const char *base = strrchr(argv[1], '/');
        err = replicate(g, base ? base + 1 : argv[1], n);
    }
    return err;
}
