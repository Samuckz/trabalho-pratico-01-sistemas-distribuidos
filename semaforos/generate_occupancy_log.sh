#!/usr/bin/env bash
#
# generate_occupancy_logs.sh — Gera 1 log de ocupação por combinação
#

EXEC="./semaphores"

echo "[*] Compilando..."
gcc -O2 -o semaphores semaphores.c -pthread -lm

COMBOS="1,1 1,2 1,4 1,8 2,1 4,1 8,1"
N_VALUES="1 10 100 1000"

mkdir -p occupancy_logs

for N in $N_VALUES; do
   for COMBO in $COMBOS; do
       NP=$(echo "$COMBO" | cut -d',' -f1)
       NC=$(echo "$COMBO" | cut -d',' -f2)
       echo "[*] Gerando log: N=$N, Np=$NP, Nc=$NC ..."
       $EXEC "$N" "$NP" "$NC" -q -log 2>/dev/null
       mv -f occupancy_N${N}_Np${NP}_Nc${NC}.csv occupancy_logs/ 2>/dev/null
   done
done

echo "[*] Logs salvos em: occupancy_logs/"