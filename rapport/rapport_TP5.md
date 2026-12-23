---
title: "TP5 : Nombres aléatoires parallèles et reproductibilité"
subtitle: "Bibliothèque CLHEP, sequence splitting, Monte Carlo parallèle"
author:
  - 'Achraf EL ALLALI, ZZ3 F2, ISIMA`\newline\href{https://github.com/H-raf0/zz3-idm-tp5-clhep}{\textcolor{white}{\normalsize github.com/H-raf0/zz3-idm-tp5-clhep}}`{=latex}'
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
footer-left: "Achraf EL ALLALI, ZZ3 F2"
colorlinks: true
geometry: "margin=2.3cm"
header-includes:
  - \usepackage[most]{tcolorbox}
  - \AtBeginDocument{\def\labelitemi{\textbullet}\def\labelitemii{\textbullet}}
  - \newtcolorbox{bref}{colback=blue!4,colframe=blue!55!black,boxrule=0.6pt,arc=2pt,left=6pt,right=6pt,top=4pt,bottom=4pt,fonttitle=\bfseries,title=En bref}
  - \newcommand{\enbref}[1]{\begin{bref}#1\end{bref}}
---

# Contexte

Le but du TP est de lancer plusieurs simulations stochastiques **en parallèle**, avec deux contraintes :

- les flux de nombres aléatoires sont **indépendants** : deux simulations ne partagent aucun nombre ;
- les résultats sont **reproductibles** : on retrouve les mêmes à chaque exécution, en séquentiel comme en parallèle.

J'utilise **CLHEP**, une bibliothèque C++ issue de la physique des hautes énergies (CERN), et son générateur **Mersenne Twister** (`MTwistEngine`).

Toutes les mesures ont été faites sur mon portable :

| Élément | Valeur |
|---|---|
| Processeur | Intel Core i7-11370H |
| Cœurs | 4 physiques, 8 logiques (hyperthreading) |
| Système | Ubuntu sous WSL2 (Windows 11) |
| Compilateur | g++ 15.2, option `-O2` |

Le code, les scripts et les résultats sont sur GitHub : <https://github.com/H-raf0/zz3-idm-tp5-clhep>. Le dépôt est organisé ainsi :

| Dossier | Contenu |
|---|---|
| `src/` | les 5 programmes C++ (chaque fonction est documentée) |
| `scripts/` | installation, map/reduce, lancement des expériences, graphes |
| `statuses/` | les 10 statuts du générateur (`Status01` … `Status10`) |
| `results/` | toutes les sorties brutes |

# Partie A : installer et utiliser CLHEP

## Installation : séquentielle puis parallèle (Q1, Q2)

Il faut décompresser l'archive, la configurer, la compiler, puis l'installer :

```bash
tar zxvf CLHEP.tgz
cd Random && ./configure --prefix=$PWD
time make          # 1er essai : sequentiel
time make -j8      # 2e essai (apres avoir tout efface) : 8 compilations en parallele
make install
```

Le script `scripts/install_clhep.sh` enchaîne ces étapes et note les temps.

### Arborescence avant et après installation (Q1)

Le script `scripts/listing_clhep.sh` décompresse l'archive dans un dossier neuf, liste son contenu, compile, installe, puis liste à nouveau. Sa sortie complète est dans `results/listing_clhep.txt`.

**Avant l'installation**, juste après `tar zxvf`, il n'y a qu'un dossier, `Random/`. Les fichiers gardent leur date d'origine, septembre-octobre 2005.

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
| `Random/include/CLHEP/Random/` | 66 fichiers d'en-tête déjà installés | **2005** |

Le sujet annonce une « petite confusion ». J'en ai trouvé deux.

1. **Il y a deux dossiers d'en-têtes.** `Random/Random/` contient les `.h` d'origine et `Random/include/CLHEP/Random/` les `.h` installés. Les programmes utilisent le second, avec `-I./include`, car ils écrivent `#include "CLHEP/Random/MTwistEngine.h"`.
2. **L'archive contient déjà une installation de 2005.** `lib/`, `include/` et `bin/` existent avant toute compilation. Il ne faut **pas** utiliser ces vieilles bibliothèques. Pour savoir si on a la bonne version, on regarde la date des fichiers.

**Après l'installation** (`./configure`, `make`, `make install`) :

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

La taille change parce que la bibliothèque est recompilée avec un compilateur bien plus récent (g++ 15).

### Temps de compilation (Q2)

![Compilation de CLHEP : temps réel et temps CPU](figures/fig_make.pdf){ width=80% }

| Compilation | Temps réel (attente) | Temps CPU (user) | Temps système |
|---|--:|--:|--:|
| `make` | 73,5 s | 65,6 s | 7,5 s |
| `make -j8` | **15,9 s** | 98,3 s | 9,9 s |

On attend **4,6 fois** moins longtemps avec `make -j8`. Le temps CPU total, lui, augmente (66 $\to$ 98 s) : avec l'hyperthreading, deux compilations partagent un même cœur physique et chacune va moins vite.

\enbref{Compiler en parallèle demande autant de travail, et même un peu plus. Ce travail est réparti sur plusieurs cœurs, donc on attend moins.}

## Compiler un programme avec CLHEP (Q3)

### L'exemple du sujet contient 3 bugs

| Bug | Conséquence | Correction (`src/testRand.cpp`) |
|---|---|---|
| `double sum;` non initialisé | moyenne fausse (valeur de départ indéterminée) | `double sum = 0.0;` |
| `retsoreStatus` | ne compile pas | `restoreStatus` |
| boucle de 1 à 999 999 | 999 999 tirages divisés par 1 000 000 | boucle de 0 à `N` |

Le programme corrigé :

1. sauve l'état du générateur (`saveStatus`) ;
2. tire 10^6^ nombres et calcule leur moyenne ;
3. recharge l'état sauvé (`restoreStatus`) ;
4. retire 10^6^ nombres.

Les deux moyennes sont **identiques** (0,49954063600344922) : `restoreStatus` rejoue exactement la même suite.

### Bibliothèque statique ou dynamique

`make install` produit deux fichiers :

| Fichier | Type | Taille | Principe |
|---|---|--:|---|
| `libCLHEP-Random-2.1.0.0.a` | statique | 14,6 Mo | le code est **copié** dans l'exécutable (43 fichiers `.o`, visibles avec `ar -t`) |
| `libCLHEP-Random-2.1.0.0.so` | dynamique | 5,6 Mo | le code est **chargé au lancement**, partagé entre programmes (équivalent d'une DLL) |

### Les lignes de compilation du sujet

Le script `scripts/test_compile.sh` les essaie toutes. Sa sortie complète est dans `results/test_compile.txt`.

| Ligne | Résultat | Explication |
|---|---|---|
| `g++ -c testRand.cpp -I./include` | OK | compilation seule, pas d'édition de liens |
| `g++ ... -I./include -L./lib` | **échec** | *undefined reference* : on donne le dossier `lib/` mais pas la bibliothèque (`-l`) |
| (1) `... -lCLHEP-Random-2.1.0.0` | OK, 17 Ko | exécutable dynamique : ne démarre qu'après avoir réglé `LD_LIBRARY_PATH` |
| (2) `... -static` | OK, 6 Mo | tout est inclus, même la libc ; `ldd` : *not a dynamic executable* |
| (3), (4) `./lib/libCLHEP-Random-2.1.0.a` | **échec** | nom faux dans le sujet : il manque un `.0` |
| (3), (4) avec `2.1.0.0.a` | OK, 3,6 Mo | CLHEP copiée ; libstdc++ et libc restent dynamiques |

Avec la ligne (1), la compilation passe mais le programme refuse de démarrer tant que `LD_LIBRARY_PATH` n'est pas réglé :

```text
$ ldd myExe1
    libCLHEP-Random-2.1.0.0.so => not found
$ export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$HOME/clhep/lib
$ ldd myExe1
    libCLHEP-Random-2.1.0.0.so => /home/hraf/clhep/lib/libCLHEP-Random-2.1.0.0.so
```

Pour la suite, mon `Makefile` utilise la `.a`. Les exécutables contiennent CLHEP, donc je peux les lancer en parallèle sans régler `LD_LIBRARY_PATH`.

Le programme de test du paquet, `test/testRandom.cc`, compile avec g++ 15. J'ai prévu l'ajout de `#include <cstdlib>` par précaution, pour `exit`. Il liste les 12 générateurs de CLHEP (HepJamesRandom, Ranlux, MTwist…) et tire des nombres selon plusieurs lois : uniforme, gaussienne, Poisson, exponentielle…

## Sequence splitting (Q4, Q5)

### Le principe

On prend **un seul** flux de Mersenne Twister et on le coupe en blocs consécutifs de même taille :

```text
flux MT :  |---- bloc 1 ----|---- bloc 2 ----|---- bloc 3 ----| ...
           ^                ^                ^
        Status01         Status02         Status03
```

Au début de chaque bloc, on sauve l'état du générateur dans un fichier avec `saveStatus`. La simulation n° *k* recharge ensuite le statut *k* avec `restoreStatus` et n'utilise que le bloc *k*.

**Condition à respecter :** une simulation ne doit pas consommer plus de nombres que la taille d'un bloc. Sinon elle déborde sur le bloc suivant, et deux simulations partagent des nombres.

### Q4 : petit test avec des blocs de 10 nombres

Le programme `src/splitting.cpp` a deux modes :

- `splitting save 5 10` sauve `status1` … `status5`, espacés de 10 tirages, et affiche les 50 nombres ;
- `splitting restore 5 10` recharge chaque statut et retire 10 nombres.

```text
status1  : 0.1761168668 0.0202835491 0.8632578716 ... 0.7775189245
status2  : 0.5410295433 0.4261604330 0.0279914525 ... 0.6550512088
```

Les deux sorties sont **identiques** : `diff` ne trouve aucune différence. Les fichiers sont dans `results/A4/`.

### Q5 : 10 statuts espacés de 3 milliards

Le programme `src/genStatus.cpp` sauve `Status01` (état initial), tire 3·10^9^ nombres, sauve `Status02`, et continue ainsi jusqu'à `Status10`.

| Mesure | Valeur |
|---|--:|
| Nombres à dérouler | 9 × 3·10^9^ = 2,7·10^10^ |
| Durée | **109 s** |
| Coût d'un tirage | $\approx$ 4 ns |
| Taille d'un statut | 624 entiers de 32 bits ($\approx$ 7 Ko en texte) |

C'est long parce que le programme fait réellement les 3·10^9^ tirages qui séparent deux statuts, les uns après les autres. On ne le fait qu'**une fois** : les 10 fichiers sont gardés dans `statuses/`.

J'ai aussi vérifié dans le code source de CLHEP (`MTwistEngine.cc`) qu'un appel à `flat()` consomme exactement un mot de 32 bits de l'état. Un tirage correspond donc à un appel à `flat()`.

\enbref{Le précalcul prend 109 s, une seule fois. Chaque simulation peut ensuite démarrer directement au début de son bloc de 3 milliards de nombres.}

# Partie C : simulation Monte Carlo parallèle

## C1 : la sphère, en séquentiel

### La méthode

1. Tirer un point $(x, y, z)$ uniforme dans le cube $[0,1]^3$ (3 tirages).
2. Compter les points dans la sphère : $x^2 + y^2 + z^2 \le 1$.
3. Le cube $[0,1]^3$ est $1/8$ du cube $[-1,1]^3$, donc :

$$V \approx 8 \times \frac{\text{points dans la sphère}}{\text{points tirés}} \qquad \text{(exact : } 4\pi/3 = 4{,}1887902\text{)}$$

Le sujet parle de « surface ». Pour un rayon $r = 1$, elle se déduit du volume : $S = \frac{dV}{dr} = 4\pi r^2 = 3V$ (exact : $4\pi = 12{,}5663706$). Je donne donc les deux.

Avec 10^9^ points et 3 tirages par point, une réplication consomme 3·10^9^ tirages, soit **exactement un bloc**.

### L'intervalle de confiance à 95 %

Avec $n = 10$ réplications, on utilise la loi de Student à 9 degrés de liberté :

$$\bar{x} \pm t_{0{,}975;\,9} \cdot \frac{s}{\sqrt{n}} \qquad t_{0{,}975;\,9} = 2{,}262$$

où $\bar{x}$ est la moyenne des 10 estimations et $s$ leur écart-type.

### Résultat

La commande `sim3DSphere --stream 10 1000000000` lance les 10 réplications à la suite, sur un seul flux. Elle prend **126 s**, soit 12,6 s par réplication.

![Les 10 estimations du volume, leur moyenne et l'IC 95 %](figures/fig_sphere.pdf){ width=85% }

| Grandeur | Moyenne (10 rép.) | IC 95 % | Valeur exacte |
|---|--:|--:|--:|
| Volume | 4,18878269 | [4,18866203 ; 4,18890336] | 4,18879020 |
| Surface | 12,56634808 | [12,56598608 ; 12,56671008] | 12,56637061 |

La valeur exacte est **dans** l'intervalle. La précision est de ± 1,2·10^-4^ sur le volume, ce qui est cohérent avec une erreur en $1/\sqrt{N}$ pour 10^10^ points au total.

## C2 : la sphère, en parallèle

### MAP et REDUCE

Chaque réplication est un **processus indépendant** qui démarre sur son propre statut, comme dans le sujet :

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

Les 10 estimations parallèles sont **identiques bit à bit** aux 10 estimations séquentielles de C1 (vérifié avec `diff`). La moyenne et l'IC sont donc les mêmes.

C'est normal : chaque réplication séquentielle consomme exactement 3·10^9^ tirages, donc la réplication *k* commence exactement à `Status`*k*. En parallèle, les calculs se font dans un autre ordre, mais avec les mêmes nombres.

### Résultat 2 : le speedup

Le speedup $S_N = T_1 / T_N$ indique combien de fois on va plus vite qu'avec un seul processus.

![Speedup mesuré contre speedup idéal (10 réplications de 10^9^ points)](figures/fig_speedup.pdf){ width=85% }

| Processus simultanés N | Temps total | Speedup | Efficacité $S_N / N$ |
|--:|--:|--:|--:|
| 1 | 128,1 s | 1,00 | 100 % |
| 2 | 71,3 s | 1,80 | 90 % |
| 4 | 47,2 s | 2,71 | 68 % |
| 8 | 38,0 s | 3,37 | 42 % |
| 10 | 35,9 s | 3,57 | 36 % |

On est loin de l'idéal, pour deux raisons qui ne viennent pas de l'algorithme.

1. **La machine n'a que 4 cœurs physiques.** Au-delà de 4 processus, l'hyperthreading en fait tourner 2 sur un même cœur. Ils se partagent les unités de calcul, donc on gagne peu. La fréquence turbo d'un portable baisse aussi quand tous les cœurs travaillent.
2. **Les 10 tâches se répartissent mal :**

| N | Vagues d'exécution | Problème |
|--:|---|---|
| 4 | 4 + 4 + 2 | la dernière vague n'occupe que 2 cœurs |
| 8 | 8 + 2 | la 2^e^ vague n'occupe que 2 cœurs |
| 10 | 10 en même temps | le système partage 8 cœurs entre 10 processus : un peu mieux |

Sur un serveur de l'ISIMA (12 à 512 cœurs), on serait proche de l'idéal, car les réplications ne communiquent jamais entre elles. C'est un problème dit « embarrassingly parallel ».

\enbref{On obtient les mêmes résultats qu'en séquentiel, au bit près, 3,6 fois plus vite. Les 4 cœurs physiques du portable limitent le gain.}

## C3 : neutrons en 3D dans l'eau

### Ce qui ne va pas dans les codes fournis

| Code | Défaut | Conséquence |
|---|---|---|
| 1D et 2D | `rand() / RAND_MAX` | générateur de mauvaise qualité, période courte |
| 1D | `rand()` peut renvoyer 0 | $\ln 0 = -\infty$ : distance infinie |
| 2D | `rand()` peut renvoyer `RAND_MAX`, et le code calcule $\ln(1 - U)$ | même problème : distance infinie |
| 1D | tableau de 10^6^ `double` sur la pile (8 Mo) | risque de *stack overflow* |
| 2D | `srand(time(NULL))` | résultat différent à chaque lancement : **non reproductible** |
| 2D | un `printf` à chaque collision | très lent |
| 2D | variables globales, $P_{abs} = 0{,}2$ | style moyen, incohérent avec le 1D ($0{,}3$) |

### Le modèle 3D (`src/sim3DNeutron.cpp`)

Je garde les constantes du code 1D.

| Paramètre | Valeur |
|---|---|
| Milieu | plaque d'eau de **30 cm**, infinie en $y$ et $z$ |
| Départ | $x = 0$, direction $(1, 0, 0)$ (perpendiculaire à la plaque) |
| Distance avant collision | $d = -\lambda \ln U$, avec $\lambda = 2{,}86$ cm (libre parcours moyen) |
| À chaque collision | absorbé avec $P_{abs} = 0{,}3$, sinon diffusé |
| Nouvelle direction | **isotrope en 3D** : $\cos\theta = 2U - 1$, $\varphi = 2\pi U$ |

La trajectoire se termine de trois façons :

- le neutron est **transmis** s'il sort par l'arrière ($x \ge 30$) ;
- il est **réfléchi** s'il ressort par l'avant ($x < 0$) ;
- il est **absorbé** lors d'une collision.

Pour la direction, il ne faut pas tirer $\theta$ uniforme : les directions se concentreraient vers les pôles. Pour une direction uniforme sur la sphère, on tire $\cos\theta$ uniforme dans $[-1, 1]$.

Comme la plaque est infinie en $y$ et $z$, seul $\cos\theta$ décide de la suite. Je tire quand même $\varphi$, pour consommer autant de nombres qu'un vrai code 3D.

### Les flux aléatoires

J'utilise le même générateur (MT de CLHEP) et les mêmes statuts `Status01` … `Status10` que pour la sphère.

Ici, le nombre de tirages par neutron est **aléatoire**, donc on ne connaît pas d'avance la consommation exacte. Le programme **compte ses tirages** et signale une erreur à la fin de la réplication si elle a dépassé 3·10^9^, c'est-à-dire débordé sur le bloc suivant.

J'ai mesuré environ 9,2 tirages par neutron, donc environ 9,2·10^8^ par réplication de 10^8^ neutrons. On reste **bien sous la limite**.

### Résultats (10 réplications × 10^8^ neutrons)

![Devenir des neutrons après 30 cm d'eau](figures/fig_neutron.pdf){ width=80% }

| Grandeur | Moyenne | IC 95 % (±) |
|---|--:|--:|
| Transmis | 0,027326 % | 0,000083 % |
| Réfléchis | 20,8681 % | 0,0024 % |
| Absorbés | 79,1046 % | 0,0023 % |
| Collisions par neutron | 2,63689 | 0,00014 |
| Parcours moyen | 7,54152 cm | 0,00048 cm |

Les 30 cm d'eau représentent environ 10,5 libres parcours moyens, donc presque aucun neutron ne traverse (**0,027 %**). 21 % ressortent par l'avant et 79 % sont absorbés.

La transmission est un **événement rare** : environ 27 000 neutrons sur 10^8^ par réplication. Il faut donc beaucoup de neutrons pour l'estimer précisément.

![Transmission par réplication, avec la moyenne et l'IC 95 % (± 0,3 %)](figures/fig_neutron_transmis.pdf){ width=80% }

### Reproductibilité : séquentiel contre parallèle

| Version | Commande | Temps |
|---|---|--:|
| Séquentielle | `sim3DNeutron --seq 10` (1 processus, recharge chaque statut) | 87,7 s |
| Parallèle | `map.sh` sur 8 cœurs logiques | **23,2 s** (speedup 3,8) |

Les 10 lignes de résultats sont **identiques bit à bit**. Seule la colonne « temps » diffère.

Il y a une différence avec la sphère. Ici, enchaîner les 10 réplications sur un seul flux **ne donnerait pas** les mêmes résultats, car le nombre de tirages varie d'une réplication à l'autre. Il faut recharger le statut *k* avant la réplication *k* : elle utilise alors toujours les mêmes nombres, quel que soit l'ordre d'exécution.

\enbref{La version parallèle donne les mêmes résultats que la version séquentielle, 3,8 fois plus vite, parce que chaque réplication recharge son propre statut.}

# Conclusion

| Notion | À retenir |
|---|---|
| `saveStatus` / `restoreStatus` | on peut **rejouer** exactement une simulation, ce qui sert à reproduire un résultat et à déboguer |
| Sequence splitting | les flux parallèles **ne se recouvrent pas**, et le précalcul se fait une seule fois (109 s) |
| Limite du splitting | il faut **connaître à l'avance** la consommation maximale (d'où le compteur de tirages) ; des corrélations à longue portée restent possibles entre blocs d'un même flux |
| Autres méthodes | **Dynamic Creator** (Matsumoto) : un générateur MT différent par processus ; **jump-ahead** : calcul direct de l'état après *k* tirages, sans les dérouler |
| Speedup mesuré | 3,6 sur 10 tâches, limité par les **4 cœurs physiques** et le **déséquilibre de charge**, pas par l'algorithme |

# Annexe : reproduire les résultats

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

Le rapport est mis en page avec le template **Eisvogel** (P. Wagler, licence BSD-3).
