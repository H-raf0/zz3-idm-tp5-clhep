// ---------------------------------------------------------------------------
// testRand.cpp  Question A.3 : exemple du sujet, CORRIGE
//
// Bugs de l'exemple de l'enonce :
//   - "double sum;"       -> sum n'est pas initialise (valeur indeterminee)
//   - "retsoreStatus"     -> faute de frappe, ne compile pas
//   - boucle de 1 a 999999 (999 999 tirages) mais division par 1 000 000
//   - pas de "using std::cout" fiable sans <iostream>
// On verifie en plus que restoreStatus remet bien le generateur au meme point :
// la deuxieme moyenne doit etre IDENTIQUE a la premiere.
// ---------------------------------------------------------------------------
#include <iostream>
#include <iomanip>
#include "CLHEP/Random/MTwistEngine.h"

/**
 * @brief Tire 1e6 nombres, revient au statut sauve, retire 1e6 nombres
 *        et compare les deux moyennes.
 * @return 0 si les deux moyennes sont identiques (restoreStatus fonctionne), 1 sinon.
 */
int main()
{
    const int N = 1000000;
    CLHEP::MTwistEngine *rs = new CLHEP::MTwistEngine();

    rs->saveStatus("MT-Status0");             // sauvegarde de l'etat initial

    double sum = 0.0;
    for (int i = 0; i < N; i++) sum += rs->flat();
    double m1 = sum / N;

    rs->restoreStatus("MT-Status0");          // retour a l'etat d'avant la boucle

    sum = 0.0;
    for (int i = 0; i < N; i++) sum += rs->flat();
    double m2 = sum / N;

    std::cout << std::setprecision(17)
              << "moyenne 1 = " << m1 << "\n"
              << "moyenne 2 = " << m2 << "  (apres restoreStatus)\n"
              << (m1 == m2 ? "OK : meme sequence rejouee" : "ERREUR") << std::endl;

    delete rs;
    return m1 == m2 ? 0 : 1;
}
