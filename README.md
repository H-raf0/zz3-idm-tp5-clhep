# TP5 IDM : nombres aléatoires parallèles et reproductibilité (CLHEP)

**Auteur : Achraf EL ALLALI** — ZZ3 F2, ISIMA, Ingénierie des Modèles et Simulation.

Ce dépôt contient l'installation de la bibliothèque CLHEP-Random, le *sequence splitting* du Mersenne Twister, une simulation Monte Carlo de la sphère (séquentielle et parallèle) et une simulation 3D de neutrons dans l'eau. Le rapport complet est dans [`rapport/rapport_TP5.pdf`](rapport/rapport_TP5.pdf).

## Arborescence

| Chemin | Rôle |
|---|---|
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
| `scripts/run_all.sh` | Lance toutes les expériences de la partie C |
| `scripts/plots.py` | Génère les figures du rapport depuis `results/` |
| `rapport/` | Rapport en Markdown, template Eisvogel, PDF final |
| `statuses/` | Les 10 statuts MT précalculés (à conserver, comme demandé) |
| `results/` | Sorties brutes de toutes les expériences |

## Reproduire

Sous Linux ou WSL, avec l'archive `CLHEP.tgz` du cours (non versionnée) :

```bash
./scripts/install_clhep.sh CLHEP.tgz $HOME/clhep 8   # installe dans ~/clhep
make                                                  # compile tout dans bin/
./scripts/test_compile.sh                             # question A.3
./scripts/run_all.sh > results/run_all.log            # parties A.5 et C (~10 min)
python scripts/plots.py                               # figures du rapport (matplotlib)
cd rapport && pandoc rapport_TP5.md -o rapport_TP5.pdf \
    --template eisvogel/eisvogel.latex --syntax-highlighting=idiomatic
```

Lancement manuel d'une réplication, comme dans le sujet :

```bash
bin/sim3DSphere statuses/Status01 > approxS3D01 &
```
