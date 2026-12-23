# TP5 IDM : nombres aléatoires parallèles et reproductibilité (CLHEP)

Achraf EL ALLALI, ZZ3 F2, ISIMA. Cours d'Ingénierie des Modèles et Simulation.

Dans ce TP, j'installe la bibliothèque CLHEP-Random et je découpe un flux de Mersenne Twister en 10 blocs (*sequence splitting*). Ces blocs me servent à lancer deux simulations en parallèle : le volume d'une sphère par Monte Carlo et le trajet de neutrons en 3D dans l'eau. Dans les deux cas, je retrouve exactement les résultats de la version séquentielle.

Les explications et les résultats sont dans le rapport : [`rapport/rapport_TP5.pdf`](rapport/rapport_TP5.pdf).

## Contenu du dépôt

| Chemin | Rôle |
|---|---|
| `CLHEP.tgz` | A.1 : archive de la bibliothèque CLHEP-Random 2.1.0.0 (CERN), non modifiée |
| `src/testRand.cpp` | A.3 : exemple du sujet corrigé (`saveStatus` / `restoreStatus`) |
| `src/splitting.cpp` | A.4 : sauvegarde de N statuts espacés de K tirages, puis vérification |
| `src/genStatus.cpp` | A.5 : précalcul de `Status01` à `Status10`, espacés de 3·10⁹ tirages |
| `src/sim3DSphere.cpp` | C.1 et C.2 : volume et surface de la sphère unité par Monte Carlo |
| `src/sim3DNeutron.cpp` | C.3 : transport de neutrons en 3D dans 30 cm d'eau |
| `scripts/install_clhep.sh` | A.1 et A.2 : installation de CLHEP, `make` puis `make -j` chronométrés |
| `scripts/listing_clhep.sh` | A.1 : arborescence de CLHEP avec dates, avant et après installation |
| `scripts/test_compile.sh` | A.3 : les 4 lignes de compilation, `ar -t`, `ldd`, `LD_LIBRARY_PATH`, `testRandom.cc` |
| `scripts/map.sh` | MAP : lance les 10 réplications sur N cœurs |
| `scripts/reduce.sh` | REDUCE : moyenne et intervalle de confiance à 95 % (Student) |
| `scripts/run_all.sh` | Lance le précalcul des statuts (A.5) et toutes les expériences de la partie C |
| `scripts/quicktest.sh` | Vérifie en quelques secondes que les programmes fonctionnent, avec de petites tailles |
| `scripts/plots.py` | Génère les figures du rapport |
| `rapport/` | Rapport en PDF, sa source Markdown et le template Eisvogel |
| `statuses/` | Les 10 statuts MT précalculés, que le sujet demande de conserver |
| `results/` | Sorties brutes de toutes les expériences |

## Reproduire les résultats

Il faut Linux ou WSL. L'archive `CLHEP.tgz` (bibliothèque du CERN, fournie avec le cours) est à la racine du dépôt. Lancez :

```bash
./scripts/install_clhep.sh CLHEP.tgz $HOME/clhep 8   # installe dans ~/clhep
make                                                  # compile tout dans bin/
./scripts/test_compile.sh                             # question A.3
./scripts/run_all.sh > results/run_all.log            # parties A.5 et C (~10 min)
python scripts/plots.py                               # figures du rapport (matplotlib)
cd rapport && pandoc rapport_TP5.md -o rapport_TP5.pdf \
    --template eisvogel/eisvogel.latex --syntax-highlighting=idiomatic
```

Pour lancer une seule réplication à la main, comme dans le sujet :

```bash
bin/sim3DSphere statuses/Status01 > approxS3D01 &
```
