#!/bin/bash
# ---------------------------------------------------------------------------
# test_compile.sh : Question A.3, les 4 lignes de compilation du sujet,
# ar -t, ldd, LD_LIBRARY_PATH, et le test complet testRandom.cc
# ---------------------------------------------------------------------------
CL=${CLHEP:-$HOME/clhep}
SRC=$(pwd)/src/testRand.cpp
W=/tmp/tp5compile; rm -rf $W; mkdir -p $W; cd $W
ln -s $CL/include include; ln -s $CL/lib lib
# try COMMANDE...
#   Affiche la commande, l'execute, montre les 5 premieres lignes de sortie.
#   Args : la commande et ses arguments.  Retour : affiche son code retour.
try() { echo; echo "\$ $*"; "$@" 2>&1 | head -5; echo "  -> code retour ${PIPESTATUS[0]}"; }

try g++ -c $SRC -I./include
try g++ -o myExe $SRC -I./include -L./lib              # oubli de -l : erreur d'edition de liens
try g++ -o myExe1 $SRC -I./include -L./lib -lCLHEP-Random-2.1.0.0
try g++ -o myExe2 $SRC -I./include -L./lib -lCLHEP-Random-2.1.0.0 -static
try g++ -o myExe3 $SRC -I./include -L./lib ./lib/libCLHEP-Random-2.1.0.a     # nom du sujet (faux)
try g++ -o myExe3 $SRC -I./include -L./lib ./lib/libCLHEP-Random-2.1.0.0.a
try g++ -o myExe4 $SRC -I./include ./lib/libCLHEP-Random-2.1.0.0.a

echo; echo "== tailles"; ls -l myExe*
echo; echo "== ldd myExe1 (dynamique) SANS LD_LIBRARY_PATH"; ldd myExe1 | grep -E "CLHEP|not found"
try ./myExe1
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CL/lib
echo; echo "== ldd myExe1 AVEC LD_LIBRARY_PATH"; ldd myExe1 | grep CLHEP
try ./myExe1
echo; echo "== ldd myExe2 (-static)"; ldd myExe2
echo; echo "== ldd myExe4 (.a mais libstdc++ dynamique)"; ldd myExe4
echo; echo "== ar -t : nombre d'objets dans la bibliotheque statique"; ar -t lib/libCLHEP-Random-2.1.0.0.a | wc -l

echo; echo "== test/testRandom.cc du paquet"
cp $CL/Random/test/testRandom.cc .
try g++ -O2 -o testRandom testRandom.cc -I./include ./lib/libCLHEP-Random-2.1.0.0.a
grep -q cstdlib testRandom.cc || sed -i '1i #include <cstdlib>' testRandom.cc
try g++ -O2 -o testRandom testRandom.cc -I./include ./lib/libCLHEP-Random-2.1.0.0.a
echo; echo "\$ ./testRandom (extrait)"; ./testRandom < /dev/null 2>&1 | head -60
