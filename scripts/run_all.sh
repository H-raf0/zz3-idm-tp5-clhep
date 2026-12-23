#!/bin/bash
# ---------------------------------------------------------------------------
# run_all.sh : toutes les experiences du TP5 (partie A.5 et partie C)
# Lancer depuis la racine du TP5 (sous Linux/WSL) apres "make".
# ---------------------------------------------------------------------------
set -e
ROOT=$(pwd); B=$ROOT/bin; S=$ROOT/scripts; R=$ROOT/results; ST=$ROOT/statuses
NSPHERE=${NSPHERE:-1000000000}       # 1e9 points par replication
NNEUTRON=${NNEUTRON:-100000000}      # 1e8 neutrons par replication
mkdir -p "$R" "$ST"
# T COMMANDE...  : execute la commande et affiche le temps reel et user.
T() { /usr/bin/time -f "%e s reel, %U s user" "$@"; }

echo "== Machine"; lscpu | grep -E "Model name|^CPU\(s\)|Thread|Core\(s\)"

echo "== A.5 : precalcul de Status01..Status10 (espacement 3e9)"
T $B/genStatus 10 3000000000 "$ST" | tee "$R/genStatus.txt"

echo "== C.1 : 10 replications SEQUENTIELLES (un seul flux MT)"
T $B/sim3DSphere --stream 10 $NSPHERE | tee "$R/sphere_seq.txt"
$S/reduce.sh 2 volume  "$R/sphere_seq.txt"
$S/reduce.sh 3 surface "$R/sphere_seq.txt"

echo "== C.2 : 10 replications PARALLELES a partir des statuts, speedup"
: > "$R/speedup_sphere.txt"            # vide le fichier : sinon une relance ajoute des doublons
for N in 1 2 4 8 10; do
  t0=$(date +%s.%N)
  $S/map.sh $B/sim3DSphere $N "$ST" "$R/sphere_par_$N" $NSPHERE
  t1=$(date +%s.%N)
  echo "$N $(echo "$t1 - $t0" | bc)" | tee -a "$R/speedup_sphere.txt"
done
$S/reduce.sh 2 volume  "$R"/sphere_par_8/out*
$S/reduce.sh 3 surface "$R"/sphere_par_8/out*
echo "-- comparaison sequentiel / parallele (colonnes volume, surface)"
paste <(cut -d' ' -f2,3 "$R/sphere_seq.txt") <(cat "$R"/sphere_par_8/out* | cut -d' ' -f2,3)
diff <(cut -d' ' -f2,3 "$R/sphere_seq.txt") <(cat "$R"/sphere_par_8/out* | cut -d' ' -f2,3) \
  && echo "=> resultats sequentiels et paralleles BIT A BIT IDENTIQUES"

echo "== C.3 : neutrons 3D, sequentiel puis parallele"
T $B/sim3DNeutron --seq 10 $NNEUTRON "$ST" | tee "$R/neutron_seq.txt"
t0=$(date +%s.%N)
$S/map.sh $B/sim3DNeutron 8 "$ST" "$R/neutron_par" $NNEUTRON
t1=$(date +%s.%N); echo "neutron parallele 8 coeurs : $(echo "$t1 - $t0" | bc) s"
cat "$R"/neutron_par/out* > "$R/neutron_par.txt"
cut -d' ' -f1-7 "$R/neutron_seq.txt" > /tmp/a; cut -d' ' -f1-7 "$R/neutron_par.txt" > /tmp/b
diff /tmp/a /tmp/b && echo "=> neutrons : sequentiel et parallele BIT A BIT IDENTIQUES"
$S/reduce.sh 2 transmis   "$R/neutron_par.txt"
$S/reduce.sh 3 reflechis  "$R/neutron_par.txt"
$S/reduce.sh 4 absorbes   "$R/neutron_par.txt"
$S/reduce.sh 5 collisions "$R/neutron_par.txt"
$S/reduce.sh 6 parcours   "$R/neutron_par.txt"
