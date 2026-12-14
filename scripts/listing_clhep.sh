#!/bin/bash
# ---------------------------------------------------------------------------
# listing_clhep.sh : Question A.1, arborescence de CLHEP AVANT et APRES installation
#   listing_clhep.sh CLHEP.tgz [REPERTOIRE_TEMPORAIRE]
# Decompresse l'archive dans un dossier neuf, liste les dossiers avec leurs dates,
# compile et installe, puis liste a nouveau pour voir ce qui a ete cree.
# ---------------------------------------------------------------------------
set -e
TGZ=$(realpath "$1")
W=${2:-/tmp/clhep_listing}
TS="--time-style=+%d/%m/%Y %H:%M"
rm -rf "$W"; mkdir -p "$W"; cd "$W"

# lst DOSSIER : affiche le contenu de DOSSIER (droits, taille, date, nom)
lst() { echo "\$ ls -l $1"; ls -l "$TS" "$1" | tail -n +2 | awk '{print "  "$6" "$7"  "$5"\t"$8}'; echo; }

echo "===================== AVANT INSTALLATION ====================="
tar zxf "$TGZ"
lst .
lst Random
echo "\$ ls Random/Random | head (en-tetes .h)"; ls Random/Random | head -5; echo "  ... ($(ls Random/Random/*.h | wc -l) fichiers .h)"; echo
echo "\$ ls Random/src | head (sources .cc)"; ls Random/src | grep '\.cc$' | head -5; echo "  ... ($(ls Random/src/*.cc | wc -l) fichiers .cc)"; echo

cd Random
./configure --prefix="$W" > /dev/null
make -j"$(nproc)" > /dev/null 2>&1
make install > /dev/null 2>&1
cd ..

echo "===================== APRES INSTALLATION ====================="
lst .
lst lib
lst include/CLHEP
echo "\$ ls include/CLHEP/Random | head"; ls include/CLHEP/Random | head -5; echo "  ... ($(ls include/CLHEP/Random | wc -l) fichiers)"; echo
lst bin
echo "\$ ls Random/src/*.o | wc -l  (objets compiles dans les sources)"; ls Random/src/*.o | wc -l
