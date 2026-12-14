#!/bin/bash
# ---------------------------------------------------------------------------
# reduce.sh : agrege les resultats des replications (REDUCE)
#   reduce.sh COLONNE NOM fichiers...
# Calcule la moyenne, l'ecart-type corrige et l'intervalle de confiance a 95 %
# avec la loi de Student : IC = moyenne +/- t(0.975, n-1) * s / sqrt(n)
# (t = 2.262 pour n = 10 replications, 9 degres de liberte)
# ---------------------------------------------------------------------------
COL=$1; NAME=$2; shift 2
cat "$@" | awk -v c="$COL" -v name="$NAME" '
BEGIN { split("12.706 4.303 3.182 2.776 2.571 2.447 2.365 2.306 2.262 2.228", t, " ") }
{ x[NR] = $c; s += $c }
END {
  n = NR; m = s / n
  for (i = 1; i <= n; i++) v += (x[i] - m)^2
  sd = sqrt(v / (n - 1)); h = t[n - 1] * sd / sqrt(n)
  printf "%-12s n=%d  moyenne=%.8f  ecart-type=%.3e  IC95=[%.8f ; %.8f]  (+/- %.2e)\n", name, n, m, sd, m - h, m + h, h
}'
