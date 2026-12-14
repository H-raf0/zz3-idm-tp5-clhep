#!/bin/bash
# ---------------------------------------------------------------------------
# install_clhep.sh  Questions A.1 et A.2 : installation de CLHEP-Random
#   1) compilation sequentielle (make)       -> temps mesure
#   2) on efface tout et on recommence en parallele (make -jN) -> temps mesure
#   3) make install dans $PREFIX (include/ et lib/)
#
# Usage : ./scripts/install_clhep.sh CLHEP.tgz REPERTOIRE_DE_TRAVAIL [N_COEURS]
# ---------------------------------------------------------------------------
set -e
TGZ=$(realpath "$1")
WORK=${2:-$HOME/clhep}
NCORES=${3:-$(nproc)}
LOG=$WORK/install_log.txt

mkdir -p "$WORK"
cd "$WORK"
: > "$LOG"

echo "== Machine" | tee -a "$LOG"
lscpu | grep -E "Model name|^CPU\(s\)|Thread" | tee -a "$LOG"

# build OPTIONS
#   Decompresse l'archive a neuf, lance configure puis "time make OPTIONS".
#   Arg : $1 = options de make ("" = sequentiel, "-j8" = parallele).
#   Retour : rien ; le temps est ajoute au fichier de log.
build() {
    rm -rf ./Random
    tar zxf "$TGZ"
    cd Random
    ./configure --prefix="$WORK" > /dev/null
    echo "== time make $1" | tee -a "$LOG"
    { time make $1 > /dev/null 2>&1 ; } 2>> "$LOG"
    cd ..
}

echo "== Arborescence de l'archive (avant installation)" >> "$LOG"
tar ztvf "$TGZ" | head -20 >> "$LOG"

build ""                 # sequentiel
build "-j$NCORES"        # parallele

cd Random && make install > /dev/null && cd ..
echo "== Bibliotheques installees" | tee -a "$LOG"
ls -l "$WORK/lib" | tee -a "$LOG"
echo "== Contenu de la bibliotheque statique (ar -t), 10 premiers objets" >> "$LOG"
ar -t "$WORK"/lib/libCLHEP-Random-*.a | head -10 >> "$LOG"
cat "$LOG"
