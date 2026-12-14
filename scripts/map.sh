#!/bin/bash
# ---------------------------------------------------------------------------
# map.sh : lance les 10 replications independantes en parallele (MAP)
#   map.sh PROG NB_COEURS DIR_STATUS DIR_SORTIE [ARGS...]
# Chaque replication XX execute "PROG DIR_STATUS/StatusXX ARGS > DIR_SORTIE/outXX".
# xargs -P limite le nombre de processus simultanes a NB_COEURS :
# c'est l'equivalent des "sim3DSphere Status01 > approxS3D01 &" du sujet,
# mais avec au plus N processus en meme temps (pour mesurer le speedup).
# ---------------------------------------------------------------------------
PROG=$1; NCORES=$2; SDIR=$3; OUT=$4; shift 4
mkdir -p "$OUT"
export PROG SDIR OUT ARGS="$*"
seq -w 1 10 | xargs -P "$NCORES" -I{} sh -c '$PROG $SDIR/Status{} $ARGS > $OUT/out{}'
