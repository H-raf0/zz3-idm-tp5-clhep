---
title: "TP5 — Nombres aléatoires parallèles et reproductibilité"
subtitle: "Bibliothèque CLHEP, sequence splitting, Monte Carlo parallèle"
author: "Achraf EL ALLALI — ZZ3 F2, ISIMA"
date: "Décembre 2026"
lang: fr
titlepage: true
titlepage-color: "1E3A5F"
titlepage-text-color: "FFFFFF"
titlepage-rule-color: "F47230"
titlepage-rule-height: 3
toc: true
toc-own-page: true
numbersections: true
table-use-row-colors: true
listings: true
listings-no-page-break: true
code-block-font-size: \small
header-left: "TP5 IDM"
header-right: "Reproductibilité"
footer-left: "Achraf EL ALLALI — ZZ3 F2"
colorlinks: true
geometry: "margin=2.3cm"
header-includes:
  - \usepackage[most]{tcolorbox}
  - \newtcolorbox{bref}{colback=blue!4,colframe=blue!55!black,boxrule=0.6pt,arc=2pt,left=6pt,right=6pt,top=4pt,bottom=4pt,fonttitle=\bfseries,title=En bref}
  - \newcommand{\enbref}[1]{\begin{bref}#1\end{bref}}
---

# Contexte

**But du TP.** Lancer plusieurs simulations stochastiques **en parallèle** tout en gardant :

- des flux de nombres aléatoires **indépendants** (aucun nombre partagé entre deux simulations) ;
- des résultats **reproductibles** (même résultat à chaque exécution, en séquentiel comme en parallèle).

**Outil.** La bibliothèque C++ **CLHEP** (physique des hautes énergies, CERN), et son générateur **Mersenne Twister** (`MTwistEngine`).

**Machine utilisée.**

| Élément | Valeur |
|---|---|
| Processeur | Intel Core i7-11370H |
| Cœurs | 4 physiques, 8 logiques (hyperthreading) |
| Système | Ubuntu sous WSL2 (Windows 11) |
| Compilateur | g++ 15.2, option `-O2` |

**Où trouver quoi dans le dépôt.**

| Dossier | Contenu |
|---|---|
| `src/` | les 5 programmes C++ (chaque fonction est documentée) |
| `scripts/` | installation, map/reduce, lancement des expériences, graphes |
| `statuses/` | les 10 statuts du générateur (`Status01` … `Status10`) |
| `results/` | toutes les sorties brutes |

# Partie A — Installer et utiliser CLHEP

## Installation : séquentielle puis parallèle (Q1, Q2)

**Ce qu'on fait.** Décompresser, configurer, compiler, installer :

```bash
tar zxvf CLHEP.tgz
cd Random && ./configure --prefix=$PWD
time make          # 1er essai : sequentiel
time make -j8      # 2e essai (apres avoir tout efface) : 8 compilations en parallele
make install
```

Le script `scripts/install_clhep.sh` fait tout cela et note les temps.

### Arborescence avant et après installation (Q1)

Listings produits par `scripts/listing_clhep.sh` (sortie complète : `results/listing_clhep.txt`). Ce script décompresse l'archive dans un dossier neuf, liste, compile, installe, puis liste à nouveau.

**Avant : juste après `tar zxvf`.** L'archive crée un seul dossier, `Random/`. Tous les fichiers gardent leur date d'origine : **septembre-octobre 2005**.

```text
$ ls -l Random                    (extrait)
  26/09/2005 16:45   ChangeLog, INSTALL, Makefile.am, configure.in ...
  03/10/2005 14:52   configure          <- script a lancer
  03/10/2005 15:56   Random/            <- 47 en-tetes .h
  03/10/2005 15:56   src/               <- 45 sources .cc
  03/10/2005 15:46   test/              <- programmes de test
  03/10/2005 15:44   include/           <- deja installe en 2005 !
  03/10/2005 15:53   lib/               <- deja installe en 2005 !
  03/10/2005 15:53   bin/               <- deja installe en 2005 !
```

| Dossier | Contenu | Date |
|---|---|---|
| `Random/src/` | 45 sources `.cc` | 2005 |
| `Random/Random/` | 47 en-têtes `.h` | 2005 |
| `Random/test/` | `testRandom.cc` et autres tests | 2005 |
| `Random/lib/` | `libCLHEP-Random-2.1.0.0.a` (5,0 Mo) et `.so` (2,6 Mo) | **2005** |
| `Random/include/CLHEP/Random/` | 67 en-têtes déjà installés | **2005** |

**La « petite confusion » annoncée par le sujet.** Il y en a deux :

1. **Deux dossiers d'en-têtes.** `Random/Random/` (les sources des `.h`) et `Random/include/CLHEP/Random/` (les `.h` installés). Les programmes utilisent le second, via `-I./include`, car ils écrivent `#include "CLHEP/Random/MTwistEngine.h"`.
2. **L'archive contient déjà une ancienne installation.** `lib/`, `include/` et `bin/` existent avant toute compilation : ce sont les restes de la compilation faite par l'auteur de l'archive en 2005. Il ne faut **pas** utiliser ces anciennes bibliothèques. On reconnaît les bonnes à leur **date** : celle de notre compilation.

**Après : `./configure`, `make`, `make install`.**

```text
$ ls -l lib
  14/12/2026 21:15  14638814  libCLHEP-Random-2.1.0.0.a   <- statique
  14/12/2026 21:15   5609520  libCLHEP-Random-2.1.0.0.so  <- dynamique
$ ls -l include/CLHEP
  14/12/2026 21:15              Random/   (66 fichiers)
$ ls -l bin
  14/12/2026 21:15              Random-config
```

| Ce qui change | Avant (2005) | Après (notre compilation) |
|---|---|---|
| Date de `lib/`, `include/`, `bin/` | 03/10/2005 | **14/12/2026** |
| Taille de la `.a` | 5,0 Mo | 14,6 Mo |
| Taille de la `.so` | 2,6 Mo | 5,6 Mo |
| Fichiers objets `.o` dans `src/` | 0 | 43 |

La taille change car la bibliothèque est recompilée par un compilateur récent (g++ 15 contre gcc 3/4 en 2005).

**Remarque sur `--prefix`.** Avec `--prefix=$PWD` lancé dans `Random/` (comme dans le sujet), `make install` **écrase** les dossiers de 2005 : seule la date permet de vérifier que c'est bien la nouvelle version. Dans mes scripts, le préfixe est le dossier parent : l'installation est dans un dossier séparé, sans mélange.

### Temps de compilation (Q2)

**Résultat.**

![Compilation de CLHEP : temps réel et temps CPU](figures/fig_make.pdf){ width=80% }

| Compilation | Temps réel (attente) | Temps CPU (user) | Temps système |
|---|--:|--:|--:|
| `make` | 73,5 s | 65,6 s | 7,5 s |
| `make -j8` | **15,9 s** | 98,3 s | 9,9 s |

**Lecture.**

- Le temps d'attente est divisé par **4,6**.
- Le temps CPU total **ne baisse pas** : il monte même (66 $\to$ 98 s). Avec l'hyperthreading, deux compilations partagent un même cœur physique, donc chacune va moins vite.

\enbref{Le parallélisme ne réduit pas le travail. Il le répartit sur plusieurs cœurs : seul le temps d'attente baisse.}

## Compiler un programme avec CLHEP (Q3)

### L'exemple du sujet contient 3 bugs

| Bug | Conséquence | Correction (`src/testRand.cpp`) |
|---|---|---|
| `double sum;` non initialisé | moyenne fausse (valeur de départ aléatoire) | `double sum = 0.0;` |
| `retsoreStatus` | ne compile pas | `restoreStatus` |
| boucle de 1 à 999 999 | 999 999 tirages divisés par 1 000 000 | boucle de 0 à `N` |

Le programme corrigé :

1. sauve l'état du générateur (`saveStatus`) ;
2. tire 10^6^ nombres et calcule leur moyenne ;
3. recharge l'état sauvé (`restoreStatus`) ;
4. retire 10^6^ nombres.

Les deux moyennes sont **identiques** (0,49954063600344922). `restoreStatus` rejoue donc exactement la même suite.

### Bibliothèque statique ou dynamique

`make install` produit deux fichiers :

| Fichier | Type | Taille | Principe |
|---|---|--:|---|
| `libCLHEP-Random-2.1.0.0.a` | statique | 14,6 Mo | le code est **copié** dans l'exécutable (43 fichiers `.o`, visibles avec `ar -t`) |
| `libCLHEP-Random-2.1.0.0.so` | dynamique | 5,6 Mo | le code est **chargé au lancement**, partagé entre programmes (équivalent d'une DLL) |

### Les lignes de compilation du sujet

Testées par `scripts/test_compile.sh` (sortie complète : `results/test_compile.txt`).

| Ligne | Résultat | Explication |
|---|---|---|
| `g++ -c testRand.cpp -I./include` | OK | compilation seule, pas d'édition de liens |
| `g++ ... -I./include -L./lib` | **échec** | *undefined reference* : on donne le dossier `lib/` mais pas la bibliothèque (`-l`) |
| (1) `... -lCLHEP-Random-2.1.0.0` | OK, 17 Ko | exécutable dynamique : ne démarre qu'après avoir réglé `LD_LIBRARY_PATH` |
| (2) `... -static` | OK, 6 Mo | tout est inclus, même la libc ; `ldd` : *not a dynamic executable* |
| (3), (4) `./lib/libCLHEP-Random-2.1.0.a` | **échec** | nom faux dans le sujet : il manque un `.0` |
| (3), (4) avec `2.1.0.0.a` | OK, 3,6 Mo | CLHEP copiée ; libstdc++ et libc restent dynamiques |

**Le piège de la ligne (1).** Sans configuration, le programme refuse de démarrer :

```text
$ ldd myExe1
    libCLHEP-Random-2.1.0.0.so => not found
$ export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$HOME/clhep/lib
$ ldd myExe1
    libCLHEP-Random-2.1.0.0.so => /home/hraf/clhep/lib/libCLHEP-Random-2.1.0.0.so
```

**Choix pour la suite.** Le `Makefile` lie avec la `.a`. Les exécutables sont autonomes : pas besoin de `LD_LIBRARY_PATH` quand on les lance en parallèle.

**Le test du paquet** (`test/testRandom.cc`) compile avec g++ 15. On ajoute `#include <cstdlib>` par précaution, pour `exit`. Il liste les 12 générateurs de CLHEP (HepJamesRandom, Ranlux, MTwist…) et tire des nombres selon de nombreuses lois : uniforme, gaussienne, Poisson, exponentielle…

## Sequence splitting (Q4, Q5)

### Le principe

On prend **un seul** flux de Mersenne Twister et on le **coupe en blocs consécutifs** de même taille :

```text
flux MT :  |---- bloc 1 ----|---- bloc 2 ----|---- bloc 3 ----| ...
           ^                ^                ^
        Status01         Status02         Status03
```

- Au début de chaque bloc, on sauve l'état du générateur dans un fichier (`saveStatus`).
- La simulation n° *k* recharge le statut *k* (`restoreStatus`) et n'utilise que le bloc *k*.
- **Condition :** chaque simulation doit consommer **moins** de nombres que la taille d'un bloc. Sinon elle déborde sur le bloc suivant, et deux simulations partagent des nombres.

### Q4 : petit test avec des blocs de 10 nombres

`src/splitting.cpp` :

- `splitting save 5 10` : sauve `status1` … `status5`, espacés de 10 tirages, et affiche les 50 nombres ;
- `splitting restore 5 10` : recharge chaque statut et retire 10 nombres.

```text
status1  : 0.1761168668 0.0202835491 0.8632578716 ... 0.7775189245
status2  : 0.5410295433 0.4261604330 0.0279914525 ... 0.6550512088
```

Les deux sorties sont **identiques** (`diff` vide ; fichiers dans `results/A4/`).

### Q5 : 10 statuts espacés de 3 milliards

`src/genStatus.cpp` sauve `Status01` (état initial), tire 3·10^9^ nombres, sauve `Status02`, et ainsi de suite jusqu'à `Status10`.

| Mesure | Valeur |
|---|--:|
| Nombres à dérouler | 9 × 3·10^9^ = 2,7·10^10^ |
| Durée | **109 s** |
| Coût d'un tirage | $\approx$ 4 ns |
| Taille d'un statut | 624 entiers de 32 bits ($\approx$ 7 Ko en texte) |

**Pourquoi c'est long.** Pour connaître l'état après 3·10^9^ tirages, il faut faire les 3·10^9^ tirages. Ce calcul est séquentiel, mais on ne le fait **qu'une fois** : les 10 fichiers sont gardés dans `statuses/`.

**Détail vérifié dans le code source de CLHEP** (`MTwistEngine.cc`) : un appel à `flat()` consomme exactement un mot de 32 bits de l'état. Donc « 1 tirage » = « 1 appel à `flat()` ».

\enbref{On paie une fois 109 s de précalcul. Ensuite, chaque simulation démarre directement au début de son propre bloc de 3 milliards de nombres, sans recouvrement avec les autres.}

# Partie C — Simulation Monte Carlo parallèle

## C1 : la sphère, en séquentiel

### La méthode

1. Tirer un point $(x, y, z)$ uniforme dans le cube $[0,1]^3$ (3 tirages).
2. Compter les points dans la sphère : $x^2 + y^2 + z^2 \le 1$.
3. Le cube $[0,1]^3$ est $1/8$ du cube $[-1,1]^3$, donc :

$$V \approx 8 \times \frac{\text{points dans la sphère}}{\text{points tirés}} \qquad \text{(exact : } 4\pi/3 = 4{,}1887902\text{)}$$

**Volume ou surface ?** Le sujet dit « surface ». Pour un rayon $r = 1$, la surface se déduit du volume : $S = \frac{dV}{dr} = 4\pi r^2 = 3V$ (exact : $4\pi = 12{,}5663706$). On donne les deux.

**Pourquoi 10^9^ points tombe juste.** 10^9^ points × 3 tirages = 3·10^9^ tirages = **exactement un bloc**.

### L'intervalle de confiance à 95 %

Avec $n = 10$ réplications, on utilise la loi de Student à 9 degrés de liberté :

$$\bar{x} \pm t_{0{,}975;\,9} \cdot \frac{s}{\sqrt{n}} \qquad t_{0{,}975;\,9} = 2{,}262$$

où $\bar{x}$ est la moyenne des 10 estimations et $s$ leur écart-type.

### Résultat

`sim3DSphere --stream 10 1000000000` lance les 10 réplications à la suite, sur un seul flux : **126 s** (12,6 s par réplication).

![Les 10 estimations du volume, leur moyenne et l'IC 95 %](figures/fig_sphere.pdf){ width=85% }

| Grandeur | Moyenne (10 rép.) | IC 95 % | Valeur exacte |
|---|--:|--:|--:|
| Volume | 4,18878269 | [4,18866203 ; 4,18890336] | 4,18879020 |
| Surface | 12,56634808 | [12,56598608 ; 12,56671008] | 12,56637061 |

- La valeur exacte est **dans** l'intervalle.
- Précision : ± 1,2·10^-4^ sur le volume, cohérent avec une erreur en $1/\sqrt{N}$ pour 10^10^ points au total.

## C2 : la sphère, en parallèle

### MAP et REDUCE

Chaque réplication est un **processus indépendant** qui démarre sur son statut, comme dans le sujet :

```bash
bin/sim3DSphere statuses/Status01 > out01 &
...
bin/sim3DSphere statuses/Status10 > out10 &
```

| Script | Rôle |
|---|---|
| `scripts/map.sh` | lance les 10 réplications avec **au plus N en même temps** (`xargs -P N`), pour mesurer le speedup |
| `scripts/reduce.sh` | regroupe les 10 sorties, calcule moyenne, écart-type et IC 95 % (`awk`) |

### Résultat 1 : reproductibilité exacte

Les 10 estimations parallèles sont **identiques bit à bit** aux 10 estimations séquentielles de C1 (vérifié par `diff`). La moyenne et l'IC sont donc les mêmes.

**Pourquoi.** Chaque réplication séquentielle consomme exactement 3·10^9^ tirages. La réplication *k* commence donc exactement à `Status`*k*. Le parallélisme change l'ordre des calculs, **pas les nombres utilisés**.

### Résultat 2 : le speedup

Speedup $S_N = T_1 / T_N$ : combien de fois plus vite qu'avec un seul processus.

![Speedup mesuré contre speedup idéal (10 réplications de 10^9^ points)](figures/fig_speedup.pdf){ width=85% }

| Processus simultanés N | Temps total | Speedup | Efficacité $S_N / N$ |
|--:|--:|--:|--:|
| 1 | 128,1 s | 1,00 | 100 % |
| 2 | 71,3 s | 1,80 | 90 % |
| 4 | 47,2 s | 2,71 | 68 % |
| 8 | 38,0 s | 3,37 | 42 % |
| 10 | 35,9 s | 3,57 | 36 % |

**Pourquoi on est loin de l'idéal.** Deux causes, toutes deux liées à la machine et pas à l'algorithme :

1. **Seulement 4 vrais cœurs.** Au-delà de 4, l'hyperthreading fait tourner 2 processus sur un même cœur physique. Ils se partagent les unités de calcul : on ne gagne presque rien. La fréquence turbo d'un portable baisse aussi quand tous les cœurs travaillent.
2. **Déséquilibre de charge.** 10 tâches ne se répartissent pas bien :

| N | Vagues d'exécution | Problème |
|--:|---|---|
| 4 | 4 + 4 + 2 | la dernière vague n'occupe que 2 cœurs |
| 8 | 8 + 2 | la 2^e^ vague n'occupe que 2 cœurs |
| 10 | 10 en même temps | le système partage 8 cœurs entre 10 processus : un peu mieux |

**Sur un serveur de l'ISIMA** (12 à 512 cœurs), on serait proche de l'idéal : les réplications ne communiquent jamais entre elles (problème « embarrassingly parallel »).

\enbref{Parallèle = séquentiel, au bit près. Speedup de 3,6 limité par les 4 cœurs physiques du portable.}

## C3 : neutrons en 3D dans l'eau

### Ce qui ne va pas dans les codes fournis

| Code | Défaut | Conséquence |
|---|---|---|
| 1D et 2D | `rand() / RAND_MAX` | générateur de mauvaise qualité, période courte |
| 1D et 2D | `rand()` peut renvoyer 0 | $\ln 0 = -\infty$ : distance infinie |
| 1D | tableau de 10^6^ `double` sur la pile (8 Mo) | risque de *stack overflow* |
| 2D | `srand(time(NULL))` | résultat différent à chaque lancement : **non reproductible** |
| 2D | un `printf` à chaque collision | très lent |
| 2D | variables globales, $P_{abs} = 0{,}2$ | style moyen, incohérent avec le 1D ($0{,}3$) |

### Le modèle 3D (`src/sim3DNeutron.cpp`)

On garde les constantes du code 1D.

| Paramètre | Valeur |
|---|---|
| Milieu | plaque d'eau de **30 cm**, infinie en $y$ et $z$ |
| Départ | $x = 0$, direction $(1, 0, 0)$ (perpendiculaire à la plaque) |
| Distance avant collision | $d = -\lambda \ln U$, avec $\lambda = 2{,}86$ cm (libre parcours moyen) |
| À chaque collision | absorbé avec $P_{abs} = 0{,}3$, sinon diffusé |
| Nouvelle direction | **isotrope en 3D** : $\cos\theta = 2U - 1$, $\varphi = 2\pi U$ |

Le neutron s'arrête quand il est :

- **transmis** : il sort par l'arrière ($x \ge 30$) ;
- **réfléchi** : il ressort par l'avant ($x < 0$) ;
- **absorbé**.

**Piège classique : tirer $\theta$ uniforme.** Cela concentre les directions vers les pôles. Pour une direction uniforme sur la sphère, il faut tirer $\cos\theta$ uniforme dans $[-1, 1]$.

**Simplification.** La plaque est infinie en $y$ et $z$ : seul $\cos\theta$ décide de la suite. On tire quand même $\varphi$, pour garder la consommation de nombres d'un vrai code 3D.

### Les flux aléatoires

- Même générateur (MT de CLHEP) et mêmes statuts `Status01` … `Status10`.
- Ici, le nombre de tirages par neutron est **aléatoire**. Le programme **compte ses tirages** et s'arrête en erreur si une réplication dépasse 3·10^9^ (débordement sur le bloc suivant).
- Mesuré : $\approx$ 9,2 tirages par neutron, donc $\approx$ 9,2·10^8^ par réplication de 10^8^ neutrons. **Bien sous la limite.**

### Résultats (10 réplications × 10^8^ neutrons)

![Devenir des neutrons après 30 cm d'eau](figures/fig_neutron.pdf){ width=80% }

| Grandeur | Moyenne | IC 95 % (±) |
|---|--:|--:|
| Transmis | 0,027326 % | 0,000083 % |
| Réfléchis | 20,8681 % | 0,0024 % |
| Absorbés | 79,1046 % | 0,0023 % |
| Collisions par neutron | 2,63689 | 0,00014 |
| Parcours moyen | 7,54152 cm | 0,00048 cm |

**Lecture.**

- 30 cm $\approx$ 10,5 libres parcours moyens : presque aucun neutron ne traverse (**0,027 %**).
- 21 % ressortent par l'avant, 79 % sont absorbés.
- La transmission est un **événement rare** : environ 27 000 neutrons sur 10^8^ par réplication. Il faut beaucoup de neutrons pour l'estimer précisément.

![Transmission par réplication : la dispersion reste dans ± 0,3 %](figures/fig_neutron_transmis.pdf){ width=80% }

### Reproductibilité : séquentiel contre parallèle

| Version | Commande | Temps |
|---|---|--:|
| Séquentielle | `sim3DNeutron --seq 10` (1 processus, recharge chaque statut) | 87,7 s |
| Parallèle | `map.sh` sur 8 cœurs logiques | **23,2 s** (speedup 3,8) |

Les 10 lignes de résultats sont **identiques bit à bit** (seule la colonne « temps » diffère).

**Différence avec la sphère.** Ici, faire les 10 réplications à la suite sur un seul flux **ne donnerait pas** les mêmes résultats, car le nombre de tirages varie d'une réplication à l'autre. C'est le **statut rechargé** qui garantit que la réplication *k* utilise toujours les mêmes nombres, quel que soit l'ordre d'exécution.

\enbref{Un bon générateur et des statuts précalculés donnent des simulations parallèles indépendantes, rapides, et rejouables à l'identique.}

# Conclusion

| Notion | À retenir |
|---|---|
| `saveStatus` / `restoreStatus` | on peut **rejouer** exactement une simulation : base de la reproductibilité et du débogage |
| Sequence splitting | flux parallèles **sans recouvrement**, pour un coût de précalcul unique (109 s) |
| Limite du splitting | il faut **connaître à l'avance** la consommation maximale (d'où le compteur de tirages) ; des corrélations à longue portée restent possibles entre blocs d'un même flux |
| Autres méthodes | **Dynamic Creator** (Matsumoto) : un générateur MT différent par processus ; **jump-ahead** : calcul direct de l'état après *k* tirages, sans les dérouler |
| Speedup mesuré | 3,6 sur 10 tâches, limité par les **4 cœurs physiques** et le **déséquilibre de charge**, pas par l'algorithme |

# Annexe — reproduire les résultats

Sous Linux ou WSL, depuis la racine du dépôt :

```bash
./scripts/install_clhep.sh CLHEP.tgz $HOME/clhep 8   # Q1-Q2 : installe CLHEP
make                                                  # compile tout dans bin/
./scripts/test_compile.sh                             # Q3 : lignes de compilation
./scripts/run_all.sh > results/run_all.log            # Q5 + partie C (~10 min)
python scripts/plots.py                               # figures du rapport
cd rapport && pandoc rapport_TP5.md -o rapport_TP5.pdf \
       --template eisvogel/eisvogel.latex --syntax-highlighting=idiomatic
```

Rapport mis en page avec le template **Eisvogel** (P. Wagler, licence BSD-3).
