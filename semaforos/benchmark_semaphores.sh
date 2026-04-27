#!/usr/bin/env bash
#
# benchmark_semaphores.sh — Roda todas as combinações pedidas no enunciado
# M = 10^5, N ∈ {1,10,100,1000}, 7 combinações (Np,Nc), 10 runs cada
#

EXEC="./semaphores"
RUNS=10
OUTPUT_CSV="results_semaphores.csv"

echo "[*] Compilando..."
gcc -O2 -o semaphores semaphores.c -pthread -lm
if [ $? -ne 0 ]; then
   echo "[ERRO] Falha na compilacao."
   exit 1
fi

# Cabeçalho CSV
echo "N,Np,Nc,run,time,throughput" > "$OUTPUT_CSV"

# Combinações (Np, Nc)
COMBOS="1,1 1,2 1,4 1,8 2,1 4,1 8,1"

# Valores de N
N_VALUES="1 10 100 1000"

TOTAL=$(echo "$N_VALUES" | wc -w)
TOTAL_COMBOS=$(echo "$COMBOS" | wc -w)
TOTAL_RUNS=$((TOTAL * TOTAL_COMBOS * RUNS))
CURRENT=0

for N in $N_VALUES; do
   for COMBO in $COMBOS; do
       NP=$(echo "$COMBO" | cut -d',' -f1)
       NC=$(echo "$COMBO" | cut -d',' -f2)

       echo "[*] N=$N, Np=$NP, Nc=$NC ($RUNS runs)..."

       for RUN in $(seq 1 $RUNS); do
           CURRENT=$((CURRENT + 1))

           # Executa em modo silencioso
           STDERR=$($EXEC "$N" "$NP" "$NC" -q 2>&1 >/dev/null)

           # Extrai CSV
           CSV_LINE=$(echo "$STDERR" | grep "^CSV:" | sed 's/CSV: //')
           TIME=$(echo "$CSV_LINE" | cut -d',' -f4)
           THRU=$(echo "$CSV_LINE" | cut -d',' -f5)

           echo "$N,$NP,$NC,$RUN,$TIME,$THRU" >> "$OUTPUT_CSV"

           # Progresso
           PCT=$((CURRENT * 100 / TOTAL_RUNS))
           echo -ne "  Run $RUN/$RUNS  [$PCT%]\r"
       done
       echo ""
   done
done

echo ""
echo "[*] Resultados salvos em: $OUTPUT_CSV"
echo ""

# Resumo
echo "========== RESUMO (tempos medios) =========="
printf "%-6s %-6s %-6s | %12s | %14s\n" "N" "Np" "Nc" "Tempo(s)" "Vazao(n/s)"
echo "---------------------------------------------------"

for N in $N_VALUES; do
   for COMBO in $COMBOS; do
       NP=$(echo "$COMBO" | cut -d',' -f1)
       NC=$(echo "$COMBO" | cut -d',' -f2)

       STATS=$(awk -F',' -v n="$N" -v np="$NP" -v nc="$NC" '
           $1==n && $2==np && $3==nc {
               sum_t += $5; sum_th += $6; count++
           }
           END {
               if (count>0) printf "%.4f,%.0f", sum_t/count, sum_th/count
               else print "N/A,N/A"
           }
       ' "$OUTPUT_CSV")

       AVG_T=$(echo "$STATS" | cut -d',' -f1)
       AVG_TH=$(echo "$STATS" | cut -d',' -f2)

       printf "%-6s %-6s %-6s | %12s | %14s\n" "$N" "$NP" "$NC" "$AVG_T" "$AVG_TH"
   done
done
echo "================================================"